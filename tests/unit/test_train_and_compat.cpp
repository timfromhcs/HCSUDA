#include "test_framework.h"

#include "hcsuda/hcsuda_cuda_compat.h"
#include "inference/runtime/inference_runtime.h"
#include "inference/train_adapter/train_adapter.h"

#include <chrono>
#include <filesystem>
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
