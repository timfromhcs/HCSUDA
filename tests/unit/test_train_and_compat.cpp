#include "test_framework.h"

#include "hcsuda/hcsuda_cuda_compat.h"
#include "inference/runtime/inference_runtime.h"
#include "inference/train_adapter/train_adapter.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <vector>

HCS_TEST(cuda_compat_memory_stream_and_events_work)
{
    struct CompatGuard {
        ~CompatGuard() { hcsCudaShutdownCompat(); }
    } guard;

    int count = 0;
    CHECK_EQ(cudaGetDeviceCount(&count), cudaSuccess);
    CHECK(count >= 1);

    cudaDeviceProp prop{};
    CHECK_EQ(cudaGetDeviceProperties(&prop, 0), cudaSuccess);
    CHECK(prop.maxThreadsPerBlock > 0);
    CHECK(prop.name[0] != '\0');

    void* d_buf = nullptr;
    const size_t bytes = 1024 * sizeof(float);
    CHECK_EQ(cudaMalloc(&d_buf, bytes), cudaSuccess);
    CHECK(d_buf != nullptr);

    CHECK_EQ(cudaMemset(d_buf, 0, bytes), cudaSuccess);

    std::vector<float> host_in(1024, 3.25f);
    std::vector<float> host_out(1024, 0.0f);
    CHECK_EQ(cudaMemcpy(d_buf, host_in.data(), bytes, cudaMemcpyHostToDevice), cudaSuccess);

    cudaStream_t stream = nullptr;
    cudaEvent_t ev = nullptr;
    CHECK_EQ(cudaStreamCreate(&stream), cudaSuccess);
    CHECK_EQ(cudaEventCreate(&ev), cudaSuccess);
    CHECK_EQ(cudaEventRecord(ev, stream), cudaSuccess);
    CHECK_EQ(cudaEventSynchronize(ev), cudaSuccess);
    CHECK_EQ(cudaStreamSynchronize(stream), cudaSuccess);

    CHECK_EQ(cudaMemcpy(host_out.data(), d_buf, bytes, cudaMemcpyDeviceToHost), cudaSuccess);
    CHECK_NEAR(host_out[0], 3.25f, 1e-5f);
    CHECK_NEAR(host_out[1023], 3.25f, 1e-5f);

    CHECK_EQ(cudaEventDestroy(ev), cudaSuccess);
    CHECK_EQ(cudaStreamDestroy(stream), cudaSuccess);
    CHECK_EQ(cudaFree(d_buf), cudaSuccess);
    CHECK_EQ(cudaGetLastError(), cudaSuccess);

    /* Driver API subset */
    CHECK_EQ(cuInit(0), CUDA_SUCCESS);
    CUdevice cu_dev = -1;
    CHECK_EQ(cuDeviceGet(&cu_dev, 0), CUDA_SUCCESS);
    CUcontext cu_ctx = nullptr;
    CHECK_EQ(cuCtxCreate(&cu_ctx, 0, cu_dev), CUDA_SUCCESS);
    CHECK(cu_ctx != nullptr);
    CUdeviceptr cu_ptr = 0;
    CHECK_EQ(cuMemAlloc(&cu_ptr, 256), CUDA_SUCCESS);
    std::vector<float> drv_in(64, 7.5f), drv_out(64, 0.0f);
    CHECK_EQ(cuMemcpyHtoD(cu_ptr, drv_in.data(), 256), CUDA_SUCCESS);
    CHECK_EQ(cuMemcpyDtoH(drv_out.data(), cu_ptr, 256), CUDA_SUCCESS);
    CHECK_NEAR(drv_out[0], 7.5f, 1e-5f);
    CHECK_EQ(cuMemFree(cu_ptr), CUDA_SUCCESS);
    CHECK_EQ(cuCtxSynchronize(), CUDA_SUCCESS);
    hcsCudaShutdownCompat();
}

HCS_TEST(native_lora_trainer_reduces_loss_on_active_backend)
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto ckpt = std::filesystem::temp_directory_path() /
                      ("hcsuda-test-" + std::to_string(stamp) + ".hcslora");

    hcs::train::LoraTrainConfig cfg;
    cfg.batch_size = 16;
    cfg.in_dim = 16;
    cfg.out_dim = 16;
    cfg.rank = 4;
    cfg.steps = 30;
    cfg.alpha = 1.0f;
    cfg.learning_rate = 0.25f;
    cfg.prefer_vulkan = true;
    cfg.checkpoint_out = ckpt;

    hcs::train::LoraTrainResult res;
    HCS_REQUIRE_OK(hcs::train::trainNativeLoraSelfTest(cfg, &res));
    CHECK(res.ok);
    CHECK_EQ(res.steps_run, 30u);
    CHECK(res.final_loss < res.initial_loss);
    CHECK(std::filesystem::exists(ckpt));
    CHECK(std::filesystem::file_size(ckpt) > 24u);
    std::filesystem::remove(ckpt);
}

HCS_TEST(runtime_backend_probe_is_truthful)
{
    const auto b = hcs::inference::probeBackends();
    CHECK(!b.device_name.empty());
    CHECK(!b.active_compute_backend.empty());
    const std::string json = hcs::inference::backendsToJson(b);
    CHECK_MSG(json.find("\"compute_backend\"") != std::string::npos, json);
}

HCS_TEST(train_from_scratch_random_init_converges)
{
    hcs::train::ScratchTrainConfig cfg;
    cfg.batch_size = 16;
    cfg.in_dim = 16;
    cfg.hidden_dim = 4;
    cfg.out_dim = 16;
    cfg.steps = 30;
    cfg.seed = 1337;
    cfg.learning_rate = 0.25f;
    cfg.prefer_vulkan = true;

    hcs::train::LoraTrainResult res;
    HCS_REQUIRE_OK(hcs::train::trainFromScratchRandomInit(cfg, &res));
    CHECK(res.ok);
    CHECK_EQ(res.steps_run, 30u);
    CHECK(res.final_loss < res.initial_loss);
}

HCS_TEST(image_request_validation_and_command_builder)
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = std::filesystem::temp_directory_path() /
                     ("hcsuda-image-" + std::to_string(stamp));
    std::filesystem::create_directories(dir);
    const auto model = dir / "model.gguf";
    const auto init = dir / "init.png";
    const auto lora = dir / "lora";
    {
        std::ofstream f(model, std::ios::binary);
        f << "gguf";
    }
    {
        std::ofstream f(init, std::ios::binary);
        f << "png";
    }
    std::filesystem::create_directories(lora);

    hcs::inference::ImageRequest req;
    req.diffusion_model = model;
    req.prompt = "a cat";
    req.init_image = init;
    req.lora_dir = lora;
    req.strength = 0.4f;
    req.vae_tiling = true;

    std::string error;
    CHECK(hcs::inference::validateImageRequest(req, error));

    hcs::inference::RuntimeBackends b;
    b.sd_cli = dir / "sd-cli.exe";
    const auto cmd = hcs::inference::buildImageCommand(b, req);
    CHECK(cmd.find("--init-img") != std::string::npos);
    CHECK(cmd.find("--strength 0.4") != std::string::npos);
    CHECK(cmd.find("--lora-model-dir") != std::string::npos);
    CHECK(cmd.find("--vae-tiling") != std::string::npos);
    CHECK(cmd.find("--diffusion-fa") != std::string::npos);

    auto plain = req;
    plain.init_image.clear();
    plain.lora_dir.clear();
    plain.strength = 0.75f;
    plain.vae_tiling = false;
    CHECK(hcs::inference::validateImageRequest(plain, error));
    const auto plain_cmd = hcs::inference::buildImageCommand(b, plain);
    CHECK(plain_cmd.find("--init-img") == std::string::npos);
    CHECK(plain_cmd.find("--strength") == std::string::npos);
    CHECK(plain_cmd.find("--lora-model-dir") == std::string::npos);
    CHECK(plain_cmd.find("--vae-tiling") == std::string::npos);

    auto no_init = plain;
    no_init.strength = 0.5f;
    CHECK(!hcs::inference::validateImageRequest(no_init, error));
    CHECK(error.find("--init-img") != std::string::npos);

    auto bad_strength = req;
    bad_strength.strength = -0.1f;
    CHECK(!hcs::inference::validateImageRequest(bad_strength, error));
    CHECK(error.find("strength") != std::string::npos);

    auto onnx_req = plain;
    onnx_req.upscale_model = dir / "real_esrgan_x4.onnx";
    const auto onnx_cmd = hcs::inference::buildImageCommand(b, onnx_req);
    CHECK(onnx_cmd.find("--upscale-model") == std::string::npos);

    const auto missing_up = hcs::inference::runOnnxUpscale(
        b, dir / "missing.onnx", dir / "missing.png", dir / "out.png",
        "scripts/hcs_upscale_onnx.py");
    CHECK(!missing_up.ok);

    std::filesystem::remove_all(dir);
}

HCS_TEST(agent_smoke_result_is_json_safe_and_fails_closed)
{
    hcs::inference::RuntimeBackends b;
    const auto model = std::filesystem::temp_directory_path() / "quote\"model.gguf";
    const auto out = hcs::inference::runAgentSmoke(b, model);
    CHECK_EQ(out.total, 3u);
    CHECK_EQ(out.passed, 0u);
    CHECK(out.json.find("\"kind\":\"3-prompt-local-smoke-not-swe-bench\"") != std::string::npos);
    CHECK(out.json.find("\\\"") != std::string::npos);
    CHECK(out.json.find("\"pass_rate\":0") != std::string::npos);
}

HCS_TEST(process_argument_quoting_escapes_trailing_backslashes_and_quotes)
{
    CHECK_EQ(hcs::inference::quoteProcessArgument("plain"), std::string("\"plain\""));
    CHECK_EQ(hcs::inference::quoteProcessArgument("a\"b"), std::string("\"a\\\"b\""));
    CHECK_EQ(hcs::inference::quoteProcessArgument("C:\\models\\"),
             std::string("\"C:\\models\\\\\""));
    CHECK_EQ(hcs::inference::quoteProcessArgument("C:\\"), std::string("\"C:\\\\\""));
}

HCS_TEST(scratch_moe_training_with_custom_jsonl_reduces_loss)
{
    const auto dir = std::filesystem::temp_directory_path() / "hcsuda_v8_moe_test";
    std::filesystem::create_directories(dir);
    const auto jsonl = dir / "train.jsonl";
    {
        std::ofstream out(jsonl, std::ios::binary);
        CHECK(out.is_open());
        const std::string sample = "{\"prompt\":\"probe device\",\"completion\":\"hcsdoctor --json\"}\n"
                                   "{\"prompt\":\"run bench\",\"completion\":\"hcsbench --iters 20\"}\n";
        out.write(sample.data(), static_cast<std::streamsize>(sample.size()));
        out.close();
        CHECK(!out.fail());
    }
    hcs::train::ScratchTrainConfig cfg;
    cfg.arch = "moe";
    cfg.num_experts = 4;
    cfg.top_k = 2;
    cfg.steps = 16;
    cfg.hidden_dim = 8;
    cfg.learning_rate = 0.25f;
    cfg.data_jsonl = jsonl;
    cfg.checkpoint_out = dir / "moe_ckpt.bin";
    cfg.prefer_vulkan = false;

    hcs::train::LoraTrainResult tr;
    CHECK_EQ(hcs::train::trainFromScratchRandomInit(cfg, &tr), HCS_SUCCESS);
    CHECK(tr.ok);
    CHECK(tr.final_loss < tr.initial_loss);
    CHECK(std::filesystem::exists(cfg.checkpoint_out));
    std::filesystem::remove_all(dir);
}

HCS_TEST(inference_adapters_fail_closed_on_missing_backends_and_digests)
{
    const auto dir = std::filesystem::temp_directory_path() / "hcsuda_v9_inf_failclosed";
    std::filesystem::create_directories(dir);
    const auto dummyFile = dir / "dummy.gguf";
    {
        std::ofstream f(dummyFile, std::ios::binary);
        f << "GGUF_DUMMY";
    }

    hcs::inference::RuntimeBackends emptyBackends;
    hcs::inference::LlmRequest lreq;
    lreq.model = dummyFile;
    lreq.prompt = "hi";
    auto lres = hcs::inference::runLlm(emptyBackends, lreq);
    CHECK(!lres.ok);
    CHECK(lres.error.find("llama-cli") != std::string::npos);

    hcs::inference::RuntimeBackends withLlama;
    withLlama.has_llama = true;
    withLlama.llama_cli = dir / "nonexistent-llama.exe";
    lreq.expected_sha256 = "not_hex";
    lres = hcs::inference::runLlm(withLlama, lreq);
    CHECK(!lres.ok);
    CHECK(lres.error.find("64 hex") != std::string::npos);

    lreq.expected_sha256 = std::string(64, '0');
    lres = hcs::inference::runLlm(withLlama, lreq);
    CHECK(!lres.ok);
    CHECK(lres.error.find("does not match") != std::string::npos);

    hcs::inference::SttRequest sreq;
    sreq.model = dummyFile;
    sreq.audio_wav = dummyFile;
    auto sres = hcs::inference::runStt(emptyBackends, sreq);
    CHECK(!sres.ok);
    CHECK(sres.error.find("whisper-cli") != std::string::npos);

    hcs::inference::RuntimeBackends withWhisper;
    withWhisper.has_whisper = true;
    withWhisper.whisper_cli = dir / "whisper-cli";
    sreq.model = dir / "missing-model.bin";
    sres = hcs::inference::runStt(withWhisper, sreq);
    CHECK(!sres.ok);
    CHECK(sres.error.find("whisper model not found") != std::string::npos);

    hcs::inference::TtsRequest treq;
    treq.model = dummyFile;
    treq.text = "hello";
    auto tres = hcs::inference::runTts(emptyBackends, treq, dir / "missing.py");
    CHECK(!tres.ok);
    CHECK(tres.error.find("python") != std::string::npos);

    std::filesystem::remove_all(dir);
}

HCS_TEST(inference_tts_timeout_kills_slow_child)
{
    const auto backends = hcs::inference::probeBackends();
    if (!backends.has_python_onnx || !std::filesystem::is_regular_file(backends.python_exe)) {
        hcstest::reportSkip("no Python interpreter available for timeout test");
        return;
    }
    const auto dir = std::filesystem::temp_directory_path() / "hcsuda_v9_inf_timeout";
    std::filesystem::create_directories(dir);
    const auto sleepScript = dir / "sleep_forever.py";
    {
        std::ofstream f(sleepScript, std::ios::binary);
        f << "import time\ntime.sleep(15)\n";
    }
    hcs::inference::TtsRequest treq;
    treq.model = dir / "dummy.onnx";
    treq.text = "timeout check";
    treq.output_wav = dir / "never.wav";
    treq.timeout_seconds = 1;
    const auto res = hcs::inference::runTts(backends, treq, sleepScript);
    std::filesystem::remove_all(dir);

    CHECK(!res.ok);
    CHECK(res.error.find("timed out") != std::string::npos);
    CHECK(res.elapsed_ms < 6000.0);
}
