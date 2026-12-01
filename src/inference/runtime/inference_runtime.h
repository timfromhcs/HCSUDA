#pragma once

#include "hcsuda/hcsuda.h"

#include <cstdint>
#include <filesystem>
#include <string>

namespace hcs::inference {

constexpr uint32_t kDefaultBackendTimeoutSeconds = 1800;

struct RuntimeBackends {
    std::string device_name;
    std::string active_compute_backend; // "Vulkan" or "CPU"
    uint64_t budget_bytes = 0;
    uint64_t default_cap_bytes = 0;
    std::filesystem::path llama_cli;
    std::filesystem::path llama_finetune;
    std::filesystem::path llama_quantize;
    std::filesystem::path llama_server;
    std::filesystem::path sd_cli;
    std::filesystem::path whisper_cli;
    std::filesystem::path python_exe;
    bool has_llama = false;
    bool has_llama_finetune = false;
    bool has_llama_quantize = false;
    bool has_llama_server = false;
    bool has_sd = false;
    bool has_whisper = false;
    bool has_python_onnx = false;
};

struct ExecResult {
    bool ok = false;
    int exit_code = -1;
    double elapsed_ms = 0.0;
    std::string command;
    std::string stdout_text;
    std::string stderr_text;
    std::string error;
};

struct LlmRequest {
    std::filesystem::path model;
    std::string prompt;
    std::string expected_sha256;
    uint32_t max_tokens = 64;
    uint32_t ctx_size = 2048;
    uint32_t timeout_seconds = kDefaultBackendTimeoutSeconds;
    int32_t gpu_layers = 99;
    bool use_vulkan = true;
};

struct ImageRequest {
    std::filesystem::path diffusion_model;
    std::filesystem::path llm_encoder;
    std::filesystem::path vae;
    std::filesystem::path init_image;
    std::filesystem::path lora_dir;
    std::filesystem::path output_path;
    std::string prompt;
    uint32_t width = 512;
    uint32_t height = 512;
    uint32_t steps = 8;
    float cfg_scale = 1.0f;
    float strength = 0.75f;
    bool offload_to_cpu = true;
    bool vae_tiling = true;
};

struct VideoRequest {
    std::filesystem::path diffusion_model;
    std::filesystem::path t5xxl;
    std::filesystem::path vae;
    std::filesystem::path output_path;
    std::string prompt;
    uint32_t width = 416;
    uint32_t height = 240;
    uint32_t frames = 5;
    uint32_t steps = 6;
    float cfg_scale = 5.0f;
    bool offload_to_cpu = true;
    bool vae_on_cpu = true;
};

struct SttRequest {
    std::filesystem::path model;
    std::filesystem::path audio_wav;
    std::string language = "auto";
    bool use_vulkan = true;
};

struct TtsRequest {
    std::filesystem::path model;
    std::filesystem::path config_or_voices;
    std::filesystem::path output_wav;
    std::string text;
    std::string engine = "auto"; // "auto" | "kokoro" | "piper"
    std::string voice = "af_heart";
};

RuntimeBackends probeBackends(const std::filesystem::path& exe_dir = {});
std::string backendsToJson(const RuntimeBackends& b);

std::string quoteProcessArgument(const std::string& arg);

ExecResult runLlm(const RuntimeBackends& b, const LlmRequest& req);

bool validateImageRequest(const ImageRequest& req, std::string& error);
std::string buildImageCommand(const RuntimeBackends& b, const ImageRequest& req);

struct AgentSmokeResult {
    uint32_t passed = 0;
    uint32_t total = 0;
    double total_ms = 0.0;
    std::string json;
};
AgentSmokeResult runAgentSmoke(const RuntimeBackends& b, const std::filesystem::path& model);

ExecResult runImage(const RuntimeBackends& b, const ImageRequest& req);
ExecResult runVideo(const RuntimeBackends& b, const VideoRequest& req);
ExecResult runStt(const RuntimeBackends& b, const SttRequest& req);
ExecResult runTts(const RuntimeBackends& b, const TtsRequest& req,
                  const std::filesystem::path& helper_script);

struct QuantizeRequest {
    std::filesystem::path input_gguf;
    std::filesystem::path output_gguf;
    std::string quant_type = "Q4_0";
};

ExecResult runQuantize(const RuntimeBackends& b, const QuantizeRequest& req);

} // namespace hcs::inference
