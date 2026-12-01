#pragma once

#include "hcsuda/hcsuda.h"

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace hcs::train {

struct LoraTrainConfig {
    uint32_t batch_size = 16;
    uint32_t in_dim = 32;
    uint32_t out_dim = 32;
    uint32_t rank = 4;
    uint32_t steps = 25;
    float alpha = 1.0f;
    float learning_rate = 0.05f;
    bool prefer_vulkan = true;
    std::filesystem::path checkpoint_out;
};

struct LoraTrainResult {
    bool ok = false;
    std::string backend;      // "Vulkan" or "CPU"
    std::string device_name;
    float initial_loss = 0.0f;
    float final_loss = 0.0f;
    uint32_t steps_run = 0;
    double elapsed_ms = 0.0;
    std::string checkpoint_path;
    std::string error;
};

/*
 * Native HCSUDA LoRA trainer executing matrix forward/backward passes via
 * hcsDispatch (matmul_f32, transpose_f32, matadd_f32, matsub_f32, matscale_f32)
 * on the selected Vulkan or CPU backend.
 */
hcsResult trainNativeLora(const LoraTrainConfig& cfg,
                          const std::vector<float>& x_data,
                          const std::vector<float>& w_base,
                          const std::vector<float>& y_target,
                          LoraTrainResult* out);

/*
 * Synthetic self-test helper: generates a deterministic low-rank teacher target
 * and verifies that NativeLoraTrainer reduces MSE loss on the active backend.
 */
hcsResult trainNativeLoraSelfTest(const LoraTrainConfig& cfg, LoraTrainResult* out);

struct ScratchTrainConfig {
    uint32_t batch_size = 32;
    uint32_t in_dim = 16;
    uint32_t hidden_dim = 8;
    uint32_t out_dim = 16;
    uint32_t steps = 40;
    uint64_t seed = 42;
    float learning_rate = 0.25f;
    bool prefer_vulkan = true;
    std::string arch = "dense"; // "dense" or "moe"
    uint32_t num_experts = 4;
    uint32_t top_k = 2;
    std::filesystem::path data_jsonl;
    std::filesystem::path checkpoint_out;
};

/*
 * Train-from-scratch without any pretrained base model:
 * initializes weights from Xavier random distribution and trains on generated
 * synthetic curriculum data on the active Vulkan or CPU backend.
 */
hcsResult trainFromScratchRandomInit(const ScratchTrainConfig& cfg, LoraTrainResult* out);

} // namespace hcs::train
