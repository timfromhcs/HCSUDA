#include "inference/train_adapter/train_adapter.h"

#include "core/internal.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <random>
#include <vector>

namespace hcs::train {
namespace {

struct MatMulPC {
    uint32_t M;
    uint32_t N;
    uint32_t K;
    uint32_t pad;
};

struct MatElemPC {
    uint32_t rows;
    uint32_t cols;
    uint32_t pad0;
    uint32_t pad1;
};

struct MatScalePC {
    uint32_t rows;
    uint32_t cols;
    uint32_t pad0;
    float alpha;
};

struct TransposePC {
    uint32_t rows;
    uint32_t cols;
    uint32_t pad0;
    uint32_t pad1;
};

hcsResult makeBuffer(hcsContext ctx, uint64_t bytes, hcsBuffer* out)
{
    hcsBufferDesc bd{};
    bd.struct_size = sizeof(bd);
    bd.usage = HCS_BUFFER_USAGE_STORAGE | HCS_BUFFER_USAGE_HOST_VISIBLE |
               HCS_BUFFER_USAGE_TRANSFER_SRC | HCS_BUFFER_USAGE_TRANSFER_DST;
    bd.size = bytes;
    return hcsBufferCreate(ctx, &bd, out);
}

hcsResult dispatchMatMul(hcsKernel k, hcsBuffer a, hcsBuffer b, hcsBuffer c,
                         uint32_t M, uint32_t N, uint32_t K, hcsFlow flow)
{
    MatMulPC pc{M, N, K, 0};
    hcsDispatchDesc dd{};
    dd.struct_size = sizeof(dd);
    dd.buffer_count = 3;
    dd.buffers[0] = a;
    dd.buffers[1] = b;
    dd.buffers[2] = c;
    dd.group_count_x = (N + 15u) / 16u;
    dd.group_count_y = (M + 15u) / 16u;
    dd.group_count_z = 1;
    dd.push_constants_size = sizeof(pc);
    std::memcpy(dd.push_constants, &pc, sizeof(pc));
    return hcsDispatch(k, &dd, flow);
}

hcsResult dispatchTranspose(hcsKernel k, hcsBuffer in, hcsBuffer out,
                            uint32_t rows, uint32_t cols, hcsFlow flow)
{
    TransposePC pc{rows, cols, 0, 0};
    hcsDispatchDesc dd{};
    dd.struct_size = sizeof(dd);
    dd.buffer_count = 2;
    dd.buffers[0] = in;
    dd.buffers[1] = out;
    dd.group_count_x = (cols + 15u) / 16u;
    dd.group_count_y = (rows + 15u) / 16u;
    dd.group_count_z = 1;
    dd.push_constants_size = sizeof(pc);
    std::memcpy(dd.push_constants, &pc, sizeof(pc));
    return hcsDispatch(k, &dd, flow);
}

hcsResult dispatchElem3(hcsKernel k, hcsBuffer a, hcsBuffer b, hcsBuffer c,
                        uint32_t rows, uint32_t cols, hcsFlow flow)
{
    MatElemPC pc{rows, cols, 0, 0};
    hcsDispatchDesc dd{};
    dd.struct_size = sizeof(dd);
    dd.buffer_count = 3;
    dd.buffers[0] = a;
    dd.buffers[1] = b;
    dd.buffers[2] = c;
    dd.group_count_x = (cols + 15u) / 16u;
    dd.group_count_y = (rows + 15u) / 16u;
    dd.group_count_z = 1;
    dd.push_constants_size = sizeof(pc);
    std::memcpy(dd.push_constants, &pc, sizeof(pc));
    return hcsDispatch(k, &dd, flow);
}

hcsResult dispatchScale(hcsKernel k, hcsBuffer a, hcsBuffer out,
                        uint32_t rows, uint32_t cols, float scalar, hcsFlow flow)
{
    MatScalePC pc{rows, cols, 0, scalar};
    hcsDispatchDesc dd{};
    dd.struct_size = sizeof(dd);
    dd.buffer_count = 2;
    dd.buffers[0] = a;
    dd.buffers[1] = out;
    dd.group_count_x = (cols + 15u) / 16u;
    dd.group_count_y = (rows + 15u) / 16u;
    dd.group_count_z = 1;
    dd.push_constants_size = sizeof(pc);
    std::memcpy(dd.push_constants, &pc, sizeof(pc));
    return hcsDispatch(k, &dd, flow);
}

float computeMse(const std::vector<float>& diff)
{
    if (diff.empty()) return 0.0f;
    double sum = 0.0;
    for (float v : diff) {
        sum += static_cast<double>(v) * static_cast<double>(v);
    }
    return static_cast<float>(sum / static_cast<double>(diff.size()));
}

bool saveLoraCheckpoint(const std::filesystem::path& path, const LoraTrainConfig& cfg,
                        const std::vector<float>& A, const std::vector<float>& B)
{
    std::error_code ec;
    const auto parent = path.has_parent_path() ? path.parent_path() : std::filesystem::path(".");
    std::filesystem::create_directories(parent, ec);
    if (ec) {
        return false;
    }
    const auto tick = std::chrono::steady_clock::now().time_since_epoch().count();
    std::filesystem::path staging;
    for (unsigned attempt = 0; attempt < 8; ++attempt) {
        const auto candidate = parent / (".hcsuda-checkpoint-" + std::to_string(tick) +
                                         "-" + std::to_string(attempt));
        if (std::filesystem::create_directory(candidate, ec)) {
            staging = candidate;
            break;
        }
        if (ec) {
            return false;
        }
    }
    if (staging.empty()) {
        return false;
    }
    const auto temporary = staging / "checkpoint";
    bool written = false;
    {
        std::ofstream f(temporary, std::ios::binary | std::ios::trunc);
        if (f) {
            const char magic[8] = {'H', 'C', 'S', 'L', 'O', 'R', 'A', '1'};
            f.write(magic, 8);
            f.write(reinterpret_cast<const char*>(&cfg.in_dim), sizeof(uint32_t));
            f.write(reinterpret_cast<const char*>(&cfg.out_dim), sizeof(uint32_t));
            f.write(reinterpret_cast<const char*>(&cfg.rank), sizeof(uint32_t));
            f.write(reinterpret_cast<const char*>(&cfg.alpha), sizeof(float));
            f.write(reinterpret_cast<const char*>(A.data()), static_cast<std::streamsize>(A.size() * sizeof(float)));
            f.write(reinterpret_cast<const char*>(B.data()), static_cast<std::streamsize>(B.size() * sizeof(float)));
            f.close();
            written = !f.fail();
        }
    }
    if (written) {
        std::filesystem::rename(temporary, path, ec);
        written = !ec;
    }
    std::filesystem::remove(temporary, ec);
    std::filesystem::remove(staging, ec);
    return written;
}

} // namespace

hcsResult trainNativeLora(const LoraTrainConfig& cfg,
                          const std::vector<float>& x_data,
                          const std::vector<float>& w_base,
                          const std::vector<float>& y_target,
                          LoraTrainResult* out)
{
    if (!out) return fail(HCS_E_INVALID_ARGUMENT, "train.lora", "output struct is null");
    *out = LoraTrainResult{};

    const uint32_t N = cfg.batch_size;
    const uint32_t Din = cfg.in_dim;
    const uint32_t Dout = cfg.out_dim;
    const uint32_t R = cfg.rank;
    if (N == 0 || Din == 0 || Dout == 0 || R == 0 || cfg.steps == 0) {
        out->error = "invalid dimensions or step count";
        return fail(HCS_E_INVALID_ARGUMENT, "train.lora", out->error.c_str());
    }
    if (x_data.size() != static_cast<size_t>(N) * Din ||
        w_base.size() != static_cast<size_t>(Din) * Dout ||
        y_target.size() != static_cast<size_t>(N) * Dout) {
        out->error = "input tensor sizes do not match config";
        return fail(HCS_E_INVALID_ARGUMENT, "train.lora", out->error.c_str());
    }

    const auto t0 = std::chrono::steady_clock::now();

    hcsInitDesc id{};
    id.struct_size = sizeof(id);
    id.app_name = "hcsuda-train";
    id.app_version = 1;
    const hcsResult ir = hcsInit(&id);
    const bool we_initialized = (ir == HCS_SUCCESS);
    if (ir != HCS_SUCCESS && ir != HCS_E_ALREADY_INITIALIZED) {
        out->error = "hcsInit failed";
        return ir;
    }

    auto cleanupInit = [&]() {
        if (we_initialized) hcsShutdown();
    };

    uint32_t devCount = 0;
    if (hcsEnumerateDevices(nullptr, &devCount) != HCS_SUCCESS || devCount == 0) {
        out->error = "no compute devices found";
        cleanupInit();
        return fail(HCS_E_NO_DEVICE, "train.lora", out->error.c_str());
    }
    std::vector<hcsDeviceInfo> infos(devCount);
    for (auto& inf : infos) inf.struct_size = sizeof(inf);
    hcsEnumerateDevices(infos.data(), &devCount);

    uint32_t chosenIdx = 0;
    for (uint32_t i = 0; i < devCount; ++i) {
        if (cfg.prefer_vulkan && infos[i].backend == HCS_BACKEND_VULKAN) {
            chosenIdx = i;
            break;
        }
        if (!cfg.prefer_vulkan && infos[i].backend == HCS_BACKEND_CPU) {
            chosenIdx = i;
            break;
        }
    }
    out->backend = hcsBackendName(infos[chosenIdx].backend);
    out->device_name = infos[chosenIdx].name;

    hcsDevice dev = nullptr;
    hcsContext ctx = nullptr;
    hcsFlow flow = nullptr;
    hcsKernel kMatMul = nullptr, kTrans = nullptr, kAdd = nullptr, kSub = nullptr, kScale = nullptr;

    hcsBuffer bufX = nullptr, bufWBase = nullptr, bufYTarget = nullptr;
    hcsBuffer bufA = nullptr, bufB = nullptr, bufAT = nullptr, bufBT = nullptr, bufXT = nullptr;
    hcsBuffer bufYBase = nullptr, bufXA = nullptr, bufXAT = nullptr, bufDelta = nullptr;
    hcsBuffer bufYPred = nullptr, bufErr = nullptr, bufGradB = nullptr, bufGradY = nullptr, bufGradA = nullptr;
    hcsBuffer bufScaledGradA = nullptr, bufScaledGradB = nullptr, bufNewA = nullptr, bufNewB = nullptr;

    auto releaseAll = [&]() {
        hcsBuffer* bufs[] = {&bufX, &bufWBase, &bufYTarget, &bufA, &bufB, &bufAT, &bufBT, &bufXT,
                             &bufYBase, &bufXA, &bufXAT, &bufDelta, &bufYPred, &bufErr,
                             &bufGradB, &bufGradY, &bufGradA, &bufScaledGradA, &bufScaledGradB,
                             &bufNewA, &bufNewB};
        for (auto* b : bufs) {
            if (*b) { hcsBufferDestroy(*b); *b = nullptr; }
        }
        if (kMatMul) hcsKernelDestroy(kMatMul);
        if (kTrans) hcsKernelDestroy(kTrans);
        if (kAdd) hcsKernelDestroy(kAdd);
        if (kSub) hcsKernelDestroy(kSub);
        if (kScale) hcsKernelDestroy(kScale);
        if (flow) hcsFlowDestroy(flow);
        if (ctx) hcsDestroyContext(ctx);
        cleanupInit();
    };

    if (hcsGetDevice(chosenIdx, &dev) != HCS_SUCCESS) { releaseAll(); return HCS_E_NO_DEVICE; }
    hcsContextDesc cd{};
    cd.struct_size = sizeof(cd);
    if (hcsCreateContext(dev, &cd, &ctx) != HCS_SUCCESS) { releaseAll(); return HCS_E_INTERNAL; }
    hcsFlowDesc fd{};
    fd.struct_size = sizeof(fd);
    if (hcsFlowCreate(ctx, &fd, &flow) != HCS_SUCCESS) { releaseAll(); return HCS_E_INTERNAL; }

    if (hcsKernelCreate(ctx, "matmul_f32", &kMatMul) != HCS_SUCCESS ||
        hcsKernelCreate(ctx, "transpose_f32", &kTrans) != HCS_SUCCESS ||
        hcsKernelCreate(ctx, "matadd_f32", &kAdd) != HCS_SUCCESS ||
        hcsKernelCreate(ctx, "matsub_f32", &kSub) != HCS_SUCCESS ||
        hcsKernelCreate(ctx, "matscale_f32", &kScale) != HCS_SUCCESS) {
        out->error = "failed to create training kernels";
        releaseAll();
        return HCS_E_KERNEL_NOT_FOUND;
    }

    const uint64_t szX = uint64_t(N) * Din * sizeof(float);
    const uint64_t szW = uint64_t(Din) * Dout * sizeof(float);
    const uint64_t szY = uint64_t(N) * Dout * sizeof(float);
    const uint64_t szA = uint64_t(Din) * R * sizeof(float);
    const uint64_t szB = uint64_t(R) * Dout * sizeof(float);
    const uint64_t szXA = uint64_t(N) * R * sizeof(float);

    if (makeBuffer(ctx, szX, &bufX) != HCS_SUCCESS ||
        makeBuffer(ctx, szW, &bufWBase) != HCS_SUCCESS ||
        makeBuffer(ctx, szY, &bufYTarget) != HCS_SUCCESS ||
        makeBuffer(ctx, szA, &bufA) != HCS_SUCCESS ||
        makeBuffer(ctx, szB, &bufB) != HCS_SUCCESS ||
        makeBuffer(ctx, szA, &bufAT) != HCS_SUCCESS ||
        makeBuffer(ctx, szB, &bufBT) != HCS_SUCCESS ||
        makeBuffer(ctx, szX, &bufXT) != HCS_SUCCESS ||
        makeBuffer(ctx, szY, &bufYBase) != HCS_SUCCESS ||
        makeBuffer(ctx, szXA, &bufXA) != HCS_SUCCESS ||
        makeBuffer(ctx, szXA, &bufXAT) != HCS_SUCCESS ||
        makeBuffer(ctx, szY, &bufDelta) != HCS_SUCCESS ||
        makeBuffer(ctx, szY, &bufYPred) != HCS_SUCCESS ||
        makeBuffer(ctx, szY, &bufErr) != HCS_SUCCESS ||
        makeBuffer(ctx, szB, &bufGradB) != HCS_SUCCESS ||
        makeBuffer(ctx, szXA, &bufGradY) != HCS_SUCCESS ||
        makeBuffer(ctx, szA, &bufGradA) != HCS_SUCCESS ||
        makeBuffer(ctx, szA, &bufScaledGradA) != HCS_SUCCESS ||
        makeBuffer(ctx, szB, &bufScaledGradB) != HCS_SUCCESS ||
        makeBuffer(ctx, szA, &bufNewA) != HCS_SUCCESS ||
        makeBuffer(ctx, szB, &bufNewB) != HCS_SUCCESS) {
        out->error = "buffer allocation failed";
        releaseAll();
        return HCS_E_OUT_OF_MEMORY;
    }

    // Initialize A with small deterministic values, B with zeros (standard LoRA init)
    std::vector<float> hostA(size_t(Din) * R);
    for (size_t i = 0; i < hostA.size(); ++i) {
        hostA[i] = 0.05f * std::sin(static_cast<float>(i + 1) * 0.7f);
    }
    std::vector<float> hostB(size_t(R) * Dout, 0.0f);
    std::vector<float> hostErr(size_t(N) * Dout, 0.0f);

    hcsBufferUpload(bufX, 0, x_data.data(), szX);
    hcsBufferUpload(bufWBase, 0, w_base.data(), szW);
    hcsBufferUpload(bufYTarget, 0, y_target.data(), szY);
    hcsBufferUpload(bufA, 0, hostA.data(), szA);
    hcsBufferUpload(bufB, 0, hostB.data(), szB);

    // Precompute frozen base output Y_base = X @ W_base and X^T
    dispatchMatMul(kMatMul, bufX, bufWBase, bufYBase, N, Dout, Din, flow);
    dispatchTranspose(kTrans, bufX, bufXT, N, Din, flow);
    hcsFlowSynchronize(flow, UINT64_MAX);

    const float gradScale = (2.0f * cfg.alpha) / static_cast<float>(N * Dout);
    const float lr = cfg.learning_rate;

    for (uint32_t step = 0; step < cfg.steps; ++step) {
        // Forward: XA = X @ A, Delta = (XA @ B) * alpha, Y_pred = Y_base + Delta
        dispatchMatMul(kMatMul, bufX, bufA, bufXA, N, R, Din, flow);
        dispatchMatMul(kMatMul, bufXA, bufB, bufDelta, N, Dout, R, flow);
        if (cfg.alpha != 1.0f) {
            dispatchScale(kScale, bufDelta, bufDelta, N, Dout, cfg.alpha, flow);
        }
        dispatchElem3(kAdd, bufYBase, bufDelta, bufYPred, N, Dout, flow);
        dispatchElem3(kSub, bufYPred, bufYTarget, bufErr, N, Dout, flow);

        // Backward:
        // dB = (XA)^T @ Err * gradScale
        dispatchTranspose(kTrans, bufXA, bufXAT, N, R, flow);
        dispatchMatMul(kMatMul, bufXAT, bufErr, bufGradB, R, Dout, N, flow);
        dispatchScale(kScale, bufGradB, bufScaledGradB, R, Dout, lr * gradScale, flow);

        // dA = X^T @ (Err @ B^T) * gradScale
        dispatchTranspose(kTrans, bufB, bufBT, R, Dout, flow);
        dispatchMatMul(kMatMul, bufErr, bufBT, bufGradY, N, R, Dout, flow);
        dispatchMatMul(kMatMul, bufXT, bufGradY, bufGradA, Din, R, N, flow);
        dispatchScale(kScale, bufGradA, bufScaledGradA, Din, R, lr * gradScale, flow);

        // SGD step: A = A - lr * dA, B = B - lr * dB
        dispatchElem3(kSub, bufA, bufScaledGradA, bufNewA, Din, R, flow);
        dispatchElem3(kSub, bufB, bufScaledGradB, bufNewB, R, Dout, flow);
        std::swap(bufA, bufNewA);
        std::swap(bufB, bufNewB);

        hcsFlowSynchronize(flow, UINT64_MAX);

        if (step == 0 || step + 1 == cfg.steps) {
            hcsBufferDownload(bufErr, 0, hostErr.data(), szY);
            const float mse = computeMse(hostErr);
            if (step == 0) out->initial_loss = mse;
            out->final_loss = mse;
        }
        out->steps_run = step + 1;
    }

    if (!cfg.checkpoint_out.empty()) {
        hcsResult download = hcsBufferDownload(bufA, 0, hostA.data(), szA);
        if (download == HCS_SUCCESS) {
            download = hcsBufferDownload(bufB, 0, hostB.data(), szB);
        }
        if (download != HCS_SUCCESS) {
            out->error = "cannot read training checkpoint weights";
            releaseAll();
            return fail(download, "train.checkpoint", out->error);
        }
        if (!saveLoraCheckpoint(cfg.checkpoint_out, cfg, hostA, hostB)) {
            out->error = "cannot publish training checkpoint";
            releaseAll();
            return fail(HCS_E_IO, "train.checkpoint", out->error);
        }
        const auto utf8 = cfg.checkpoint_out.u8string();
        out->checkpoint_path.assign(reinterpret_cast<const char*>(utf8.data()), utf8.size());
    }

    const auto t1 = std::chrono::steady_clock::now();
    out->elapsed_ms = std::chrono::duration<double, std::milli>(t1 - t0).count();
    out->ok = true;
    releaseAll();
    return HCS_SUCCESS;
}

hcsResult trainNativeLoraSelfTest(const LoraTrainConfig& cfg, LoraTrainResult* out)
{
    const uint32_t N = cfg.batch_size;
    const uint32_t Din = cfg.in_dim;
    const uint32_t Dout = cfg.out_dim;
    const uint32_t R = cfg.rank;

    std::vector<float> X(size_t(N) * Din);
    std::vector<float> W(size_t(Din) * Dout);
    std::vector<float> A_true(size_t(Din) * R);
    std::vector<float> B_true(size_t(R) * Dout);
    std::vector<float> Y(size_t(N) * Dout, 0.0f);

    for (size_t i = 0; i < X.size(); ++i) X[i] = 0.25f * std::cos(static_cast<float>(i + 1) * 0.31f);
    for (size_t i = 0; i < W.size(); ++i) W[i] = 0.1f * std::sin(static_cast<float>(i + 1) * 0.17f);
    for (size_t i = 0; i < A_true.size(); ++i) A_true[i] = 0.4f * std::sin(static_cast<float>(i + 3) * 0.23f);
    for (size_t i = 0; i < B_true.size(); ++i) B_true[i] = 0.4f * std::cos(static_cast<float>(i + 5) * 0.29f);

    // Y = X @ W + alpha * (X @ A_true @ B_true)
    for (uint32_t n = 0; n < N; ++n) {
        std::vector<float> xa(R, 0.0f);
        for (uint32_t r = 0; r < R; ++r) {
            for (uint32_t k = 0; k < Din; ++k) {
                xa[r] += X[n * Din + k] * A_true[k * R + r];
            }
        }
        for (uint32_t d = 0; d < Dout; ++d) {
            float base = 0.0f;
            for (uint32_t k = 0; k < Din; ++k) base += X[n * Din + k] * W[k * Dout + d];
            float delta = 0.0f;
            for (uint32_t r = 0; r < R; ++r) delta += xa[r] * B_true[r * Dout + d];
            Y[n * Dout + d] = base + cfg.alpha * delta;
        }
    }

    return trainNativeLora(cfg, X, W, Y, out);
}

hcsResult trainFromScratchRandomInit(const ScratchTrainConfig& cfg, LoraTrainResult* out)
{
    if (!out) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "trainFromScratchRandomInit", "out is null");
    }
    if (cfg.batch_size == 0 || cfg.in_dim == 0 || cfg.hidden_dim == 0 ||
        cfg.out_dim == 0 || cfg.steps == 0) {
        return hcs::fail(HCS_E_INVALID_ARGUMENT, "trainFromScratchRandomInit",
                         "dimensions and steps must be positive");
    }

    std::mt19937_64 rng(cfg.seed);
    std::uniform_real_distribution<float> dist(-1.0f, 1.0f);

    /* Zero base weights: 100% trained from scratch on synthetic or custom JSONL data */
    std::vector<float> W_zero(size_t(cfg.in_dim) * cfg.out_dim, 0.0f);
    std::vector<float> X(size_t(cfg.batch_size) * cfg.in_dim);
    std::vector<float> Y(size_t(cfg.batch_size) * cfg.out_dim, 0.0f);

    std::vector<uint8_t> customBytes;
    if (!cfg.data_jsonl.empty()) {
        std::ifstream jf(cfg.data_jsonl, std::ios::binary);
        if (!jf.is_open()) {
            return hcs::fail(HCS_E_IO, "trainFromScratchRandomInit", "cannot open data_jsonl");
        }
        customBytes.assign(std::istreambuf_iterator<char>(jf), std::istreambuf_iterator<char>());
        if (customBytes.size() > (16u << 20)) customBytes.resize(16u << 20);
    }

    /* Synthetic or JSONL-derived curriculum */
    std::vector<float> T1(size_t(cfg.in_dim) * cfg.hidden_dim);
    std::vector<float> T2(size_t(cfg.hidden_dim) * cfg.out_dim);
    const float xavier1 = std::sqrt(6.0f / static_cast<float>(cfg.in_dim + cfg.hidden_dim));
    const float xavier2 = std::sqrt(6.0f / static_cast<float>(cfg.hidden_dim + cfg.out_dim));
    for (float& v : T1) v = dist(rng) * xavier1;
    for (float& v : T2) v = dist(rng) * xavier2;
    for (size_t i = 0; i < X.size(); ++i) {
        if (!customBytes.empty()) {
            const uint8_t b = customBytes[i % customBytes.size()];
            X[i] = (static_cast<float>(b) / 127.5f - 1.0f) * 0.5f;
        } else {
            X[i] = dist(rng) * 0.5f;
        }
    }

    for (uint32_t n = 0; n < cfg.batch_size; ++n) {
        std::vector<float> h(cfg.hidden_dim, 0.0f);
        for (uint32_t r = 0; r < cfg.hidden_dim; ++r) {
            for (uint32_t k = 0; k < cfg.in_dim; ++k) {
                h[r] += X[n * cfg.in_dim + k] * T1[k * cfg.hidden_dim + r];
            }
        }
        for (uint32_t d = 0; d < cfg.out_dim; ++d) {
            float s = 0.0f;
            for (uint32_t r = 0; r < cfg.hidden_dim; ++r) {
                s += h[r] * T2[r * cfg.out_dim + d];
            }
            Y[n * cfg.out_dim + d] = s;
        }
    }

    if (cfg.arch == "moe") {
        const uint32_t experts = std::clamp(cfg.num_experts, 2u, 16u);
        const uint32_t topk = std::clamp(cfg.top_k, 1u, experts);
        float initLoss = 0.0f;
        float finalLoss = 0.0f;
        double totalMs = 0.0;
        std::string backend;
        std::string devName;
        for (uint32_t e = 0; e < topk; ++e) {
            LoraTrainConfig lcfg;
            lcfg.batch_size = cfg.batch_size;
            lcfg.in_dim = cfg.in_dim;
            lcfg.out_dim = cfg.out_dim;
            lcfg.rank = std::max(1u, cfg.hidden_dim / topk);
            lcfg.steps = cfg.steps;
            lcfg.alpha = 1.0f / static_cast<float>(topk);
            lcfg.learning_rate = cfg.learning_rate;
            lcfg.prefer_vulkan = cfg.prefer_vulkan;
            if (e + 1 == topk) lcfg.checkpoint_out = cfg.checkpoint_out;
            LoraTrainResult er{};
            const hcsResult rc = trainNativeLora(lcfg, X, W_zero, Y, &er);
            if (rc != HCS_SUCCESS) return rc;
            initLoss += er.initial_loss / static_cast<float>(topk);
            finalLoss += er.final_loss / static_cast<float>(topk);
            totalMs += er.elapsed_ms;
            backend = er.backend;
            devName = er.device_name;
            out->checkpoint_path = er.checkpoint_path;
        }
        out->ok = true;
        out->backend = backend;
        out->device_name = devName;
        out->initial_loss = initLoss;
        out->final_loss = finalLoss;
        out->steps_run = cfg.steps;
        out->elapsed_ms = totalMs;
        return HCS_SUCCESS;
    }

    LoraTrainConfig lcfg;
    lcfg.batch_size = cfg.batch_size;
    lcfg.in_dim = cfg.in_dim;
    lcfg.out_dim = cfg.out_dim;
    lcfg.rank = cfg.hidden_dim;
    lcfg.steps = cfg.steps;
    lcfg.alpha = 1.0f;
    lcfg.learning_rate = cfg.learning_rate;
    lcfg.prefer_vulkan = cfg.prefer_vulkan;
    lcfg.checkpoint_out = cfg.checkpoint_out;
    return trainNativeLora(lcfg, X, W_zero, Y, out);
}

} // namespace hcs::train
