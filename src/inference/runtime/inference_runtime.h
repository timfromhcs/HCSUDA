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
    std::filesystem::path mtmd_cli;
    std::filesystem::path whisper_cli;
    std::filesystem::path python_exe;
    bool has_llama = false;
    bool has_llama_finetune = false;
    bool has_llama_quantize = false;
    bool has_llama_server = false;
    bool has_sd = false;
    bool has_mtmd = false;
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
    std::filesystem::path lora_path;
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
    std::filesystem::path upscale_model;
    std::filesystem::path upscale_helper_script;
    std::filesystem::path output_path;
    std::string prompt;
    std::string lora_apply_mode = "auto";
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
    std::filesystem::path llm_encoder;
    std::filesystem::path vae;
    std::filesystem::path lora_dir;
    std::filesystem::path output_path;
    std::string prompt;
    std::string vae_format = "auto";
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
    uint32_t timeout_seconds = kDefaultBackendTimeoutSeconds;
    bool use_vulkan = true;
};

struct TtsRequest {
    std::filesystem::path model;
    std::filesystem::path config_or_voices;
    std::filesystem::path output_wav;
    std::string text;
    std::string engine = "auto"; // "auto" | "kokoro" | "piper"
    std::string voice = "af_heart";
    uint32_t timeout_seconds = 300;
};

struct VlmRequest {
    std::filesystem::path model;
    std::filesystem::path mmproj;
    std::filesystem::path image;
    std::string prompt = "Describe this image concisely.";
    uint32_t max_tokens = 128;
    uint32_t ctx_size = 4096;
    int32_t gpu_layers = 99;
    bool use_vulkan = true;
};

struct QloraTrainRequest {
    std::filesystem::path base_gguf;
    std::filesystem::path checkpoint_out;
    uint32_t steps = 20;
    uint32_t rank = 4;
    uint32_t bits = 4;
    uint32_t ram_budget_mb = 64;
    bool use_vulkan = true;
};

struct QloraTrainResult {
    bool ok = false;
    std::string backend;
    std::string device_name;
    uint32_t steps = 0;
    uint32_t rank = 4;
    uint32_t bits = 4;
    uint64_t quantized_bytes = 0;
    double initial_loss = 0.0;
    double final_loss = 0.0;
    double elapsed_ms = 0.0;
    std::string error;
    std::string json;
};

RuntimeBackends probeBackends(const std::filesystem::path& exe_dir = {});
std::string backendsToJson(const RuntimeBackends& b);

/* V21-003: HuggingFace catalog queries via the stdlib-only Python helper
 * (scripts/hcs_hf_catalog.py). Argument-array invocation, bounded output,
 * every failure is a structured JSON error from the helper itself. */
struct HfCatalogRequest {
    enum class Kind { kSearch, kTree, kResolve };
    Kind kind = Kind::kSearch;
    std::string query;      /* kSearch */
    std::string repo;       /* kTree / kResolve */
    std::string revision = "main";
    std::string quant;      /* kResolve selector */
    std::string file;       /* kResolve selector */
    bool all = false;       /* kResolve selector */
    uint32_t limit = 10;
    uint32_t timeout_seconds = 30;
};
struct HfCatalogResult {
    bool ok = false;
    int exit_code = -1;
    std::string json;       /* helper output (already JSON) */
    std::string error;
};
HfCatalogResult runHfCatalog(const RuntimeBackends& b, const HfCatalogRequest& req);

std::string quoteProcessArgument(const std::string& arg);

ExecResult runLlm(const RuntimeBackends& b, const LlmRequest& req);

bool applyDiffusionComponents(ImageRequest& req);
bool validateImageRequest(const ImageRequest& req, std::string& error);
std::string buildImageCommand(const RuntimeBackends& b, const ImageRequest& req);

bool validateVideoRequest(const VideoRequest& req, std::string& error);
std::string buildVideoCommand(const RuntimeBackends& b, const VideoRequest& req);

struct AgentSmokeResult {
    uint32_t passed = 0;
    uint32_t total = 0;
    double total_ms = 0.0;
    std::string json;
};
AgentSmokeResult runAgentSmoke(const RuntimeBackends& b, const std::filesystem::path& model);

struct AgentLoopRequest {
    std::filesystem::path model;
    std::filesystem::path lora_path;
    std::string prompt;
    uint32_t max_turns = 4;
    uint32_t max_tokens = 128;
    uint32_t ctx_size = 2048;
    bool use_vulkan = true;
};

struct AgentLoopResult {
    bool ok = false;
    uint32_t turns = 0;
    uint32_t tool_calls = 0;
    double elapsed_ms = 0.0;
    std::string final_answer;
    std::string error;
    std::string json;
};

AgentLoopResult runAgentLoop(const RuntimeBackends& b, const AgentLoopRequest& req);

ExecResult runImage(const RuntimeBackends& b, const ImageRequest& req);
ExecResult runOnnxUpscale(const RuntimeBackends& b, const std::filesystem::path& model,
                          const std::filesystem::path& input_image,
                          const std::filesystem::path& output_image,
                          const std::filesystem::path& helper_script);
ExecResult runVideo(const RuntimeBackends& b, const VideoRequest& req);
ExecResult runStt(const RuntimeBackends& b, const SttRequest& req);
ExecResult runTts(const RuntimeBackends& b, const TtsRequest& req,
                  const std::filesystem::path& helper_script);
bool validateVlmRequest(const VlmRequest& req, std::string& error);
ExecResult runVlm(const RuntimeBackends& b, const VlmRequest& req);
QloraTrainResult runQloraTrain(const QloraTrainRequest& req);

struct QuantizeRequest {
    std::filesystem::path input_gguf;
    std::filesystem::path output_gguf;
    std::string quant_type = "Q4_0";
};

ExecResult runQuantize(const RuntimeBackends& b, const QuantizeRequest& req);

struct FinetuneRequest {
    std::filesystem::path base_model;
    std::filesystem::path train_file;
    std::filesystem::path lora_out;
    uint32_t epochs = 1;
    uint32_t ctx_size = 512;
    int32_t gpu_layers = 99;
    bool use_vulkan = true;
};

bool validateFinetuneRequest(const FinetuneRequest& req, std::string& error);
ExecResult runFinetune(const RuntimeBackends& b, const FinetuneRequest& req);

struct LoraMergeRequest {
    std::filesystem::path base_gguf;
    std::filesystem::path delta_gguf;
    std::filesystem::path output_gguf;
    float scale = 1.0f;
};

struct LoraMergeResult {
    bool ok = false;
    uint64_t merged_tensors = 0;
    uint64_t skipped_tensors = 0;
    double l2_before = 0.0;
    double l2_after = 0.0;
    std::string error;
    std::string json;
};

LoraMergeResult mergeGgufLora(const LoraMergeRequest& req);

} // namespace hcs::inference
