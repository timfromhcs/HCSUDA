#include "inference/gguf_adapter/gguf_adapter.h"
#include "inference/image_studio/image_studio.h"
#include "inference/runtime/inference_runtime.h"
#include "inference/train_adapter/train_adapter.h"
#include "memory/hdd_ram_buffer.h"

#include <charconv>
#include <chrono>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>
#include <string_view>

namespace {

void printUsage()
{
    std::printf(
        "usage: hcsinfer <command> [options]\n"
        "commands:\n"
        "  probe [--json]                          probe Vulkan/CPU device and inference backends\n"
        "  llm --model <gguf> --prompt <text>      run LLM inference (llama.cpp Vulkan/CPU)\n"
        "      [--expect-sha256 <hex>]             verify a recorded model digest before launch\n"
        "      [--timeout-seconds N]              override the backend deadline (1-86400 seconds)\n"
        "  image --model <gguf> --prompt <text>    run image generation (stable-diffusion.cpp Vulkan)\n"
        "      [--init-img <path> --strength S]    edit image (preserves 1:1 input size by default)\n"
        "      [--upscale <path>]                  4x upscale (.onnx via ONNX Runtime or sd-cli upscaler)\n"
        "  upscale --model <onnx> --input <png|bmp> --output <png|bmp>\n"
        "                                          run standalone 4x ONNX super-resolution (Real-ESRGAN)\n"
        "  vlm --model <gguf> --mmproj <gguf> --image <path> [--prompt <text>]\n"
        "                                          run Vision-Language Model inference (llama-mtmd-cli)\n"
        "  video --model <gguf> --prompt <text>    run video generation (stable-diffusion.cpp Vulkan)\n"
        "  stt --model <bin|gguf> --audio <wav>    run speech-to-text (whisper.cpp Vulkan/CPU)\n"
        "  tts --model <onnx> --text <text>        run text-to-speech (ONNX Runtime Kokoro/Piper)\n"
        "  train [--steps N] [--rank R] [--cpu]    run native HCSUDA LoRA training on Vulkan/CPU\n"
        "  qlora-train [--steps N] [--rank R] [--bits 4|8] [--checkpoint <path>] [--cpu]\n"
        "                                          run 4-bit/8-bit QLoRA training on Vulkan/CPU\n"
        "  train-scratch [--steps N] [--seed S] [--arch dense|moe] [--experts E] [--top-k K] [--data <jsonl>]\n"
        "                                          train from random init + synthetic/JSONL data (Dense or MoE)\n"
        "  autoresearch [--trials T] [--steps N]   Karpathy-style synthetic ratchet loop (keeps best loss)\n"
        "  finetune --model <gguf> --file <txt> --lora-out <gguf> [--epochs N] [--ctx N]\n"
        "                                          run LoRA fine-tuning via llama-finetune\n"
        "  lora-merge --base <gguf> --lora <gguf> --out <gguf> [--scale S]\n"
        "                                          merge F32 LoRA/delta tensors atomically into a GGUF\n"
        "  quantize --in <gguf> --out <gguf> [--type Q4_0|Q8_0|Q4_K_M]\n"
        "                                          quantize a local GGUF model for UMA budgets\n"
        "  image-studio [--fit WxH] [--proof-dir D] auto-fit dimensions & 2x Lightroom upscale proof\n"
        "  agent --model <gguf> [--lora <gguf>] --prompt <task> [--max-turns N] [--cpu]\n"
        "                                          run local tool-calling agent loop\n"
        "  agent-bench --model <gguf>              local 3-prompt smoke eval (informational; NOT SWE-bench)\n"
        "  stream-quant --file <path> [--ram-mb M] [--chunk-kb K] [--fmt q4_0|q8_0|f16]\n"
        "                                          stream bounded HDD chunks to RAM + live quantize/dequantize\n");
}

const char* nextArg(int argc, char** argv, int& i, const char* flag)
{
    if (i + 1 >= argc) {
        std::fprintf(stderr, "missing value for %s\n", flag);
        std::exit(2);
    }
    return argv[++i];
}

int printExecResult(const hcs::inference::ExecResult& r)
{
    if (!r.stdout_text.empty()) {
        std::printf("%s\n", r.stdout_text.c_str());
    }
    if (!r.error.empty()) {
        std::fprintf(stderr, "error: %s\n", r.error.c_str());
    }
    std::fprintf(stderr, "[hcsinfer] exit=%d elapsed_ms=%.1f\n", r.exit_code, r.elapsed_ms);
    return r.ok ? 0 : 1;
}

int printTrainingResult(const hcs::train::LoraTrainResult& report, hcsResult result,
                        const char* mode = nullptr)
{
    using hcs::inference::escapeJsonString;
    std::printf("{\"ok\":%s", report.ok ? "true" : "false");
    if (mode) {
        std::printf(",\"mode\":\"%s\"", mode);
    }
    std::printf(",\"backend\":\"%s\",\"device\":\"%s\",\"steps\":%u,"
                "\"initial_loss\":%.6f,\"final_loss\":%.6f,\"elapsed_ms\":%.2f,"
                "\"checkpoint\":\"%s\"",
                escapeJsonString(report.backend).c_str(), escapeJsonString(report.device_name).c_str(),
                report.steps_run, report.initial_loss, report.final_loss, report.elapsed_ms,
                escapeJsonString(report.checkpoint_path).c_str());
    if (result != HCS_SUCCESS) {
        std::printf(",\"error\":{\"code\":\"%s\",\"message\":\"%s\"}", hcsResultString(result),
                    escapeJsonString(report.error).c_str());
    }
    std::puts("}");
    return result == HCS_SUCCESS && report.ok ? 0 : 1;
}

bool parsePositiveU32(std::string_view value, uint32_t& result)
{
    const auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
    return parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size() && result > 0;
}

} // namespace

int main(int argc, char** argv)
{
    if (argc < 2 || std::strcmp(argv[1], "--help") == 0 || std::strcmp(argv[1], "-h") == 0) {
        printUsage();
        return 0;
    }

    const std::filesystem::path exeDir = std::filesystem::path(argv[0]).parent_path();
    const auto backends = hcs::inference::probeBackends(exeDir);
    const std::string cmd = argv[1];

    if (cmd == "probe") {
        const bool json = (argc >= 3 && std::strcmp(argv[2], "--json") == 0);
        if (json) {
            std::printf("%s\n", hcs::inference::backendsToJson(backends).c_str());
        } else {
            std::printf("Device  : %s (%s)\n", backends.device_name.c_str(),
                        backends.active_compute_backend.c_str());
            std::printf("Budget  : %.1f MiB (cap %.1f MiB)\n",
                        static_cast<double>(backends.budget_bytes) / (1024.0 * 1024.0),
                        static_cast<double>(backends.default_cap_bytes) / (1024.0 * 1024.0));
            std::printf("llama   : %s\n", backends.has_llama ? backends.llama_cli.string().c_str() : "not found");
            std::printf("finetune: %s\n", backends.has_llama_finetune ? backends.llama_finetune.string().c_str() : "not found");
            std::printf("sd      : %s\n", backends.has_sd ? backends.sd_cli.string().c_str() : "not found");
            std::printf("whisper : %s\n", backends.has_whisper ? backends.whisper_cli.string().c_str() : "not found");
            std::printf("tts-onnx: %s\n", backends.has_python_onnx ? backends.python_exe.string().c_str() : "not found");
        }
        return 0;
    }

    if (cmd == "llm") {
        hcs::inference::LlmRequest req;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--model") == 0) req.model = nextArg(argc, argv, i, "--model");
            else if (std::strcmp(argv[i], "--lora") == 0) req.lora_path = nextArg(argc, argv, i, "--lora");
            else if (std::strcmp(argv[i], "--prompt") == 0) req.prompt = nextArg(argc, argv, i, "--prompt");
            else if (std::strcmp(argv[i], "--expect-sha256") == 0) req.expected_sha256 = nextArg(argc, argv, i, "--expect-sha256");
            else if (std::strcmp(argv[i], "--timeout-seconds") == 0) {
                const std::string_view value = nextArg(argc, argv, i, "--timeout-seconds");
                if (!parsePositiveU32(value, req.timeout_seconds) || req.timeout_seconds > 86400) {
                    std::fprintf(stderr, "--timeout-seconds must be an integer from 1 to 86400\n");
                    return 2;
                }
            }
            else if (std::strcmp(argv[i], "--max-tokens") == 0) req.max_tokens = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--max-tokens")));
            else if (std::strcmp(argv[i], "--ctx") == 0) req.ctx_size = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--ctx")));
            else if (std::strcmp(argv[i], "--ngl") == 0) req.gpu_layers = std::stoi(nextArg(argc, argv, i, "--ngl"));
            else if (std::strcmp(argv[i], "--cpu") == 0) req.use_vulkan = false;
        }
        return printExecResult(hcs::inference::runLlm(backends, req));
    }

    if (cmd == "image") {
        hcs::inference::ImageRequest req;
        req.output_path = "output.png";
        bool hasExplicitW = false;
        bool hasExplicitH = false;
        bool autoFitFlag = false;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--model") == 0) req.diffusion_model = nextArg(argc, argv, i, "--model");
            else if (std::strcmp(argv[i], "--llm") == 0) req.llm_encoder = nextArg(argc, argv, i, "--llm");
            else if (std::strcmp(argv[i], "--vae") == 0) req.vae = nextArg(argc, argv, i, "--vae");
            else if (std::strcmp(argv[i], "--init-img") == 0) req.init_image = nextArg(argc, argv, i, "--init-img");
            else if (std::strcmp(argv[i], "--lora-dir") == 0) req.lora_dir = nextArg(argc, argv, i, "--lora-dir");
            else if (std::strcmp(argv[i], "--lora-apply-mode") == 0) req.lora_apply_mode = nextArg(argc, argv, i, "--lora-apply-mode");
            else if (std::strcmp(argv[i], "--upscale") == 0) req.upscale_model = nextArg(argc, argv, i, "--upscale");
            else if (std::strcmp(argv[i], "--strength") == 0) req.strength = std::stof(nextArg(argc, argv, i, "--strength"));
            else if (std::strcmp(argv[i], "--prompt") == 0) req.prompt = nextArg(argc, argv, i, "--prompt");
            else if (std::strcmp(argv[i], "--output") == 0) req.output_path = nextArg(argc, argv, i, "--output");
            else if (std::strcmp(argv[i], "--width") == 0) { req.width = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--width"))); hasExplicitW = true; }
            else if (std::strcmp(argv[i], "--height") == 0) { req.height = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--height"))); hasExplicitH = true; }
            else if (std::strcmp(argv[i], "--steps") == 0) req.steps = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--steps")));
            else if (std::strcmp(argv[i], "--cfg") == 0) req.cfg_scale = std::stof(nextArg(argc, argv, i, "--cfg"));
            else if (std::strcmp(argv[i], "--auto-fit") == 0) autoFitFlag = true;
        }
        if (!req.init_image.empty() && !hasExplicitW && !hasExplicitH) {
            uint32_t iw = 0, ih = 0;
            if (hcs::image::readImageDimensions(req.init_image, &iw, &ih)) {
                req.width = iw;
                req.height = ih;
            }
        }
        if (autoFitFlag || req.init_image.empty()) {
            const auto fit = hcs::image::autoFitDimensions(req.width, req.height, 1024, 16);
            req.width = fit.fit_width;
            req.height = fit.fit_height;
        }
        std::filesystem::path upscaleHelper = exeDir / "hcs_upscale_onnx.py";
        if (std::filesystem::exists(upscaleHelper)) {
            req.upscale_helper_script = upscaleHelper;
        } else {
            req.upscale_helper_script = "scripts/hcs_upscale_onnx.py";
        }
        hcs::inference::applyDiffusionComponents(req);
        std::string image_error;
        if (!hcs::inference::validateImageRequest(req, image_error)) {
            std::fprintf(stderr, "error: %s\n", image_error.c_str());
            return 2;
        }
        const auto image_result = hcs::inference::runImage(backends, req);
        /* An explicitly requested upscale must actually enlarge the output. The external engine
         * can exit 0 while silently skipping the upscaler (V9.5-F-007), so fail closed here. */
        if (image_result.ok && !req.upscale_model.empty()) {
            uint32_t out_w = 0;
            uint32_t out_h = 0;
            if (hcs::image::readImageDimensions(req.output_path, &out_w, &out_h) &&
                (out_w <= req.width || out_h <= req.height)) {
                std::fprintf(stderr,
                             "error: --upscale was requested but the output is %ux%u, not larger than %ux%u\n",
                             out_w, out_h, req.width, req.height);
                return 1;
            }
        }
        return printExecResult(image_result);
    }

    if (cmd == "upscale") {
        std::filesystem::path model, input, output = "upscaled.png";
        std::filesystem::path helper = exeDir / "hcs_upscale_onnx.py";
        if (!std::filesystem::exists(helper)) {
            helper = "scripts/hcs_upscale_onnx.py";
        }
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--model") == 0) model = nextArg(argc, argv, i, "--model");
            else if (std::strcmp(argv[i], "--input") == 0) input = nextArg(argc, argv, i, "--input");
            else if (std::strcmp(argv[i], "--output") == 0) output = nextArg(argc, argv, i, "--output");
            else if (std::strcmp(argv[i], "--helper") == 0) helper = nextArg(argc, argv, i, "--helper");
        }
        return printExecResult(hcs::inference::runOnnxUpscale(backends, model, input, output, helper));
    }

    if (cmd == "vlm") {
        hcs::inference::VlmRequest req;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--model") == 0) req.model = nextArg(argc, argv, i, "--model");
            else if (std::strcmp(argv[i], "--mmproj") == 0) req.mmproj = nextArg(argc, argv, i, "--mmproj");
            else if (std::strcmp(argv[i], "--image") == 0) req.image = nextArg(argc, argv, i, "--image");
            else if (std::strcmp(argv[i], "--prompt") == 0) req.prompt = nextArg(argc, argv, i, "--prompt");
            else if (std::strcmp(argv[i], "--max-tokens") == 0) req.max_tokens = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--max-tokens")));
            else if (std::strcmp(argv[i], "--ctx") == 0) req.ctx_size = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--ctx")));
            else if (std::strcmp(argv[i], "--cpu") == 0) req.use_vulkan = false;
        }
        return printExecResult(hcs::inference::runVlm(backends, req));
    }

    if (cmd == "video") {
        hcs::inference::VideoRequest req;
        req.output_path = "output.avi";
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--model") == 0) req.diffusion_model = nextArg(argc, argv, i, "--model");
            else if (std::strcmp(argv[i], "--t5xxl") == 0) req.t5xxl = nextArg(argc, argv, i, "--t5xxl");
            else if (std::strcmp(argv[i], "--llm") == 0) req.llm_encoder = nextArg(argc, argv, i, "--llm");
            else if (std::strcmp(argv[i], "--vae") == 0) req.vae = nextArg(argc, argv, i, "--vae");
            else if (std::strcmp(argv[i], "--vae-format") == 0) req.vae_format = nextArg(argc, argv, i, "--vae-format");
            else if (std::strcmp(argv[i], "--lora-dir") == 0) req.lora_dir = nextArg(argc, argv, i, "--lora-dir");
            else if (std::strcmp(argv[i], "--prompt") == 0) req.prompt = nextArg(argc, argv, i, "--prompt");
            else if (std::strcmp(argv[i], "--output") == 0) req.output_path = nextArg(argc, argv, i, "--output");
            else if (std::strcmp(argv[i], "--width") == 0) req.width = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--width")));
            else if (std::strcmp(argv[i], "--height") == 0) req.height = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--height")));
            else if (std::strcmp(argv[i], "--frames") == 0) req.frames = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--frames")));
            else if (std::strcmp(argv[i], "--steps") == 0) req.steps = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--steps")));
            else if (std::strcmp(argv[i], "--cfg") == 0) req.cfg_scale = std::stof(nextArg(argc, argv, i, "--cfg"));
        }
        std::string video_error;
        if (!hcs::inference::validateVideoRequest(req, video_error)) {
            std::fprintf(stderr, "error: %s\n", video_error.c_str());
            return 2;
        }
        return printExecResult(hcs::inference::runVideo(backends, req));
    }

    if (cmd == "stt") {
        hcs::inference::SttRequest req;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--model") == 0) req.model = nextArg(argc, argv, i, "--model");
            else if (std::strcmp(argv[i], "--audio") == 0) req.audio_wav = nextArg(argc, argv, i, "--audio");
            else if (std::strcmp(argv[i], "--lang") == 0) req.language = nextArg(argc, argv, i, "--lang");
            else if (std::strcmp(argv[i], "--cpu") == 0) req.use_vulkan = false;
        }
        return printExecResult(hcs::inference::runStt(backends, req));
    }

    if (cmd == "tts") {
        hcs::inference::TtsRequest req;
        req.output_wav = "tts_out.wav";
        std::filesystem::path helper = exeDir / "hcs_tts_onnx.py";
        if (!std::filesystem::exists(helper)) {
            helper = "scripts/hcs_tts_onnx.py";
        }
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--model") == 0) req.model = nextArg(argc, argv, i, "--model");
            else if (std::strcmp(argv[i], "--extra") == 0) req.config_or_voices = nextArg(argc, argv, i, "--extra");
            else if (std::strcmp(argv[i], "--text") == 0) req.text = nextArg(argc, argv, i, "--text");
            else if (std::strcmp(argv[i], "--output") == 0) req.output_wav = nextArg(argc, argv, i, "--output");
            else if (std::strcmp(argv[i], "--engine") == 0) req.engine = nextArg(argc, argv, i, "--engine");
            else if (std::strcmp(argv[i], "--voice") == 0) req.voice = nextArg(argc, argv, i, "--voice");
            else if (std::strcmp(argv[i], "--helper") == 0) helper = nextArg(argc, argv, i, "--helper");
        }
        return printExecResult(hcs::inference::runTts(backends, req, helper));
    }

    if (cmd == "train") {
        hcs::train::LoraTrainConfig cfg;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--steps") == 0) cfg.steps = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--steps")));
            else if (std::strcmp(argv[i], "--rank") == 0) cfg.rank = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--rank")));
            else if (std::strcmp(argv[i], "--in-dim") == 0) cfg.in_dim = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--in-dim")));
            else if (std::strcmp(argv[i], "--out-dim") == 0) cfg.out_dim = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--out-dim")));
            else if (std::strcmp(argv[i], "--lr") == 0) cfg.learning_rate = std::stof(nextArg(argc, argv, i, "--lr"));
            else if (std::strcmp(argv[i], "--checkpoint") == 0) cfg.checkpoint_out = nextArg(argc, argv, i, "--checkpoint");
            else if (std::strcmp(argv[i], "--cpu") == 0) cfg.prefer_vulkan = false;
        }
        hcs::train::LoraTrainResult tr;
        const hcsResult r = hcs::train::trainNativeLoraSelfTest(cfg, &tr);
        return printTrainingResult(tr, r);
    }

    if (cmd == "train-scratch") {
        hcs::train::ScratchTrainConfig cfg;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--steps") == 0) cfg.steps = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--steps")));
            else if (std::strcmp(argv[i], "--seed") == 0) cfg.seed = std::stoull(nextArg(argc, argv, i, "--seed"));
            else if (std::strcmp(argv[i], "--arch") == 0) cfg.arch = nextArg(argc, argv, i, "--arch");
            else if (std::strcmp(argv[i], "--experts") == 0) cfg.num_experts = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--experts")));
            else if (std::strcmp(argv[i], "--top-k") == 0) cfg.top_k = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--top-k")));
            else if (std::strcmp(argv[i], "--data") == 0) cfg.data_jsonl = nextArg(argc, argv, i, "--data");
            else if (std::strcmp(argv[i], "--checkpoint") == 0) cfg.checkpoint_out = nextArg(argc, argv, i, "--checkpoint");
            else if (std::strcmp(argv[i], "--cpu") == 0) cfg.prefer_vulkan = false;
        }
        hcs::train::LoraTrainResult tr;
        const hcsResult r = hcs::train::trainFromScratchRandomInit(cfg, &tr);
        const char* mode = (cfg.arch == "moe") ? "from_scratch_moe" : "from_scratch_dense";
        return printTrainingResult(tr, r, mode);
    }

    if (cmd == "autoresearch") {
        uint32_t trials = 5;
        uint32_t steps = 25;
        bool prefer_vulkan = true;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--trials") == 0) trials = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--trials")));
            else if (std::strcmp(argv[i], "--steps") == 0) steps = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--steps")));
            else if (std::strcmp(argv[i], "--cpu") == 0) prefer_vulkan = false;
        }
        const float lrs[] = {0.10f, 0.20f, 0.35f, 0.50f, 0.25f};
        const uint32_t ranks[] = {4u, 8u, 6u, 12u, 8u};
        float best_loss = 1e9f;
        uint32_t best_trial = 0;
        uint32_t kept = 0;
        std::printf("{\"trials\":[");
        for (uint32_t t = 0; t < trials; ++t) {
            hcs::train::ScratchTrainConfig cfg;
            cfg.steps = steps;
            cfg.hidden_dim = ranks[t % 5];
            cfg.learning_rate = lrs[t % 5];
            cfg.seed = 42 + t;
            cfg.prefer_vulkan = prefer_vulkan;
            hcs::train::LoraTrainResult tr;
            const hcsResult r = hcs::train::trainFromScratchRandomInit(cfg, &tr);
            const bool keep = (r == HCS_SUCCESS && tr.ok && tr.final_loss < best_loss);
            if (keep) {
                best_loss = tr.final_loss;
                best_trial = t;
                ++kept;
            }
            if (t > 0) std::printf(",");
            std::printf("{\"trial\":%u,\"rank\":%u,\"lr\":%.2f,\"initial_loss\":%.6f,\"final_loss\":%.6f,\"decision\":\"%s\",\"elapsed_ms\":%.2f}",
                        t, cfg.hidden_dim, cfg.learning_rate, tr.initial_loss, tr.final_loss,
                        keep ? "KEEP" : "DISCARD", tr.elapsed_ms);
        }
        std::printf("],\"best_trial\":%u,\"best_loss\":%.6f,\"kept_count\":%u}\n",
                    best_trial, best_loss, kept);
        return 0;
    }

    if (cmd == "agent-bench") {
        std::filesystem::path model_path;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--model") == 0) model_path = nextArg(argc, argv, i, "--model");
        }
        if (model_path.empty()) {
            std::fprintf(stderr, "--model is required\n");
            return 2;
        }
        const auto smoke = hcs::inference::runAgentSmoke(backends, model_path);
        std::printf("%s\n", smoke.json.c_str());
        return (smoke.passed > 0) ? 0 : 1;
    }

    if (cmd == "image-studio") {
        uint32_t fit_w = 1920, fit_h = 1080;
        std::filesystem::path proof_dir;
        for (int i = 2; i < argc; ++i) {
            const std::string_view option = argv[i];
            if (option == "--fit") {
                const std::string_view pair = nextArg(argc, argv, i, "--fit");
                const size_t split = pair.find_first_of("xX");
                if (split == std::string_view::npos || !parsePositiveU32(pair.substr(0, split), fit_w) ||
                    !parsePositiveU32(pair.substr(split + 1), fit_h)) {
                    std::fprintf(stderr, "--fit requires positive dimensions in WxH format\n");
                    return 2;
                }
            } else if (option == "--fit-w" || option == "--fit-h") {
                uint32_t& dimension = option == "--fit-w" ? fit_w : fit_h;
                if (!parsePositiveU32(nextArg(argc, argv, i, option.data()), dimension)) {
                    std::fprintf(stderr, "%s requires a positive integer\n", option.data());
                    return 2;
                }
            } else if (option == "--proof-dir") {
                proof_dir = nextArg(argc, argv, i, "--proof-dir");
            } else {
                std::fprintf(stderr, "unknown image-studio option: %s\n", option.data());
                return 2;
            }
        }
        const auto fd = hcs::image::autoFitDimensions(fit_w, fit_h, 1024, 16);
        if (!proof_dir.empty()) {
            std::error_code error;
            std::filesystem::create_directories(proof_dir, error);
            if (error) {
                std::fprintf(stderr, "cannot create image-studio proof directory\n");
                return 1;
            }
            const auto b = proof_dir / "studio-before.bmp";
            const auto a = proof_dir / "studio-upscale-2x.bmp";
            if (hcs::image::generateStudioProofBmp(b, a) != HCS_SUCCESS) return 1;
        }
        std::printf("{\"ok\":true,\"src\":[%u,%u],\"fit\":[%u,%u],\"align\":16}\n",
                    fd.src_width, fd.src_height, fd.fit_width, fd.fit_height);
        return 0;
    }

    if (cmd == "quantize") {
        hcs::inference::QuantizeRequest req;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--in") == 0) req.input_gguf = nextArg(argc, argv, i, "--in");
            else if (std::strcmp(argv[i], "--out") == 0) req.output_gguf = nextArg(argc, argv, i, "--out");
            else if (std::strcmp(argv[i], "--type") == 0) req.quant_type = nextArg(argc, argv, i, "--type");
        }
        if (req.input_gguf.empty() || req.output_gguf.empty()) {
            std::fprintf(stderr, "--in and --out are required\n");
            return 2;
        }
        return printExecResult(hcs::inference::runQuantize(backends, req));
    }

    if (cmd == "qlora-train") {
        hcs::inference::QloraTrainRequest req;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--steps") == 0) req.steps = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--steps")));
            else if (std::strcmp(argv[i], "--rank") == 0) req.rank = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--rank")));
            else if (std::strcmp(argv[i], "--bits") == 0) req.bits = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--bits")));
            else if (std::strcmp(argv[i], "--checkpoint") == 0) req.checkpoint_out = nextArg(argc, argv, i, "--checkpoint");
            else if (std::strcmp(argv[i], "--cpu") == 0) req.use_vulkan = false;
        }
        const auto res = hcs::inference::runQloraTrain(req);
        std::printf("%s\n", res.json.c_str());
        return res.ok ? 0 : 1;
    }

    if (cmd == "finetune") {
        hcs::inference::FinetuneRequest req;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--model") == 0) req.base_model = nextArg(argc, argv, i, "--model");
            else if (std::strcmp(argv[i], "--file") == 0) req.train_file = nextArg(argc, argv, i, "--file");
            else if (std::strcmp(argv[i], "--lora-out") == 0) req.lora_out = nextArg(argc, argv, i, "--lora-out");
            else if (std::strcmp(argv[i], "--epochs") == 0) req.epochs = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--epochs")));
            else if (std::strcmp(argv[i], "--ctx") == 0) req.ctx_size = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--ctx")));
            else if (std::strcmp(argv[i], "--ngl") == 0) req.gpu_layers = std::stoi(nextArg(argc, argv, i, "--ngl"));
            else if (std::strcmp(argv[i], "--cpu") == 0) req.use_vulkan = false;
        }
        std::string ft_err;
        if (!hcs::inference::validateFinetuneRequest(req, ft_err)) {
            std::fprintf(stderr, "error: %s\n", ft_err.c_str());
            return 2;
        }
        return printExecResult(hcs::inference::runFinetune(backends, req));
    }

    if (cmd == "lora-merge") {
        hcs::inference::LoraMergeRequest req;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--base") == 0) req.base_gguf = nextArg(argc, argv, i, "--base");
            else if (std::strcmp(argv[i], "--lora") == 0) req.delta_gguf = nextArg(argc, argv, i, "--lora");
            else if (std::strcmp(argv[i], "--out") == 0) req.output_gguf = nextArg(argc, argv, i, "--out");
            else if (std::strcmp(argv[i], "--scale") == 0) req.scale = std::stof(nextArg(argc, argv, i, "--scale"));
        }
        const auto res = hcs::inference::mergeGgufLora(req);
        if (!res.ok) {
            std::fprintf(stderr, "error: %s\n", res.error.c_str());
            return 1;
        }
        std::printf("%s\n", res.json.c_str());
        return 0;
    }

    if (cmd == "agent") {
        hcs::inference::AgentLoopRequest req;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--model") == 0) req.model = nextArg(argc, argv, i, "--model");
            else if (std::strcmp(argv[i], "--lora") == 0) req.lora_path = nextArg(argc, argv, i, "--lora");
            else if (std::strcmp(argv[i], "--prompt") == 0) req.prompt = nextArg(argc, argv, i, "--prompt");
            else if (std::strcmp(argv[i], "--max-turns") == 0) req.max_turns = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--max-turns")));
            else if (std::strcmp(argv[i], "--max-tokens") == 0) req.max_tokens = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--max-tokens")));
            else if (std::strcmp(argv[i], "--ctx") == 0) req.ctx_size = static_cast<uint32_t>(std::stoul(nextArg(argc, argv, i, "--ctx")));
            else if (std::strcmp(argv[i], "--cpu") == 0) req.use_vulkan = false;
        }
        if (req.model.empty() || req.prompt.empty()) {
            std::fprintf(stderr, "--model and --prompt are required\n");
            return 2;
        }
        const auto res = hcs::inference::runAgentLoop(backends, req);
        std::printf("%s\n", res.json.c_str());
        return res.ok ? 0 : 1;
    }

    if (cmd == "stream-quant") {
        std::filesystem::path file_path;
        uint64_t ram_mb = 128;
        uint64_t chunk_kb = 256;
        hcs::memory::QuantFormat fmt = hcs::memory::QuantFormat::Q8_0;
        for (int i = 2; i < argc; ++i) {
            if (std::strcmp(argv[i], "--file") == 0) file_path = nextArg(argc, argv, i, "--file");
            else if (std::strcmp(argv[i], "--ram-mb") == 0) ram_mb = std::stoull(nextArg(argc, argv, i, "--ram-mb"));
            else if (std::strcmp(argv[i], "--chunk-kb") == 0) chunk_kb = std::stoull(nextArg(argc, argv, i, "--chunk-kb"));
            else if (std::strcmp(argv[i], "--fmt") == 0) {
                const std::string s = nextArg(argc, argv, i, "--fmt");
                if (!hcs::memory::parseQuantFormat(s, &fmt)) {
                    std::fprintf(stderr, "unsupported format: %s\n", s.c_str());
                    return 2;
                }
            }
        }
        if (file_path.empty()) {
            std::fprintf(stderr, "--file is required\n");
            return 2;
        }
        hcs::memory::HddRamConfig cfg;
        cfg.ram_budget_bytes = ram_mb << 20;
        hcs::memory::HddRamStreamBuffer stream(cfg);
        if (stream.open(file_path) != HCS_SUCCESS) {
            std::fprintf(stderr, "failed to open %s\n", file_path.string().c_str());
            return 1;
        }
        const auto t0 = std::chrono::steady_clock::now();
        const uint64_t fsize = stream.stats().file_size_bytes;
        const uint64_t chunk_bytes = std::min<uint64_t>(chunk_kb << 10, fsize);
        std::vector<uint8_t> raw;
        if (stream.readChunk(0, chunk_bytes, &raw) != HCS_SUCCESS) {
            std::fprintf(stderr, "readChunk failed (budget=%llu MiB)\n",
                         static_cast<unsigned long long>(ram_mb));
            return 1;
        }
        const size_t elem_count = (raw.size() / 4);
        std::vector<float> f32(elem_count);
        for (size_t i = 0; i < elem_count; ++i) {
            f32[i] = static_cast<float>(static_cast<int>(raw[i * 4]) - 128) * 0.01f;
        }
        std::vector<uint8_t> quant_out;
        if (stream.liveQuantizeAndStage(f32.data(), elem_count, fmt, &quant_out) != HCS_SUCCESS) {
            std::fprintf(stderr, "liveQuantizeAndStage failed\n");
            return 1;
        }
        const auto t1 = std::chrono::steady_clock::now();
        const double ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
        const auto st = stream.stats();
        std::printf("{\"ok\":true,\"file_bytes\":%llu,\"chunk_bytes\":%llu,\"fmt\":\"%s\","
                    "\"elements_quantized\":%llu,\"quantized_bytes\":%zu,\"peak_ram_bytes\":%llu,"
                    "\"ram_budget_bytes\":%llu,\"elapsed_ms\":%.2f}\n",
                    static_cast<unsigned long long>(st.file_size_bytes),
                    static_cast<unsigned long long>(chunk_bytes),
                    hcs::memory::quantFormatName(fmt),
                    static_cast<unsigned long long>(st.elements_quantized),
                    quant_out.size(),
                    static_cast<unsigned long long>(st.peak_ram_bytes),
                    static_cast<unsigned long long>(st.ram_budget_bytes),
                    ms);
        return 0;
    }

    printUsage();
    return 2;
}
