#include "hcsuda/hcsuda.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

extern const unsigned char hcs_spv_dlm_corrupt[];
extern const unsigned int hcs_spv_dlm_corrupt_len;
extern const unsigned char hcs_spv_dlm_masked_ce[];
extern const unsigned int hcs_spv_dlm_masked_ce_len;
extern const unsigned char hcs_spv_dlm_denoise[];
extern const unsigned int hcs_spv_dlm_denoise_len;
extern const unsigned char hcs_spv_dlm_sgd[];
extern const unsigned int hcs_spv_dlm_sgd_len;

namespace {

struct Session {
    hcsContext context = nullptr;
    hcsFlow flow = nullptr;
    bool valid = false;
};

bool openSession(Session& s) {
    hcsInitDesc init{};
    init.struct_size = sizeof(init);
    init.app_name = "hcsdlm";
    init.app_version = 1;
    hcsResult init_result = hcsInit(&init);
    if (init_result != HCS_SUCCESS && init_result != HCS_E_ALREADY_INITIALIZED) return false;
    hcsDeviceInfo devices[16];
    uint32_t count = 16;
    if (hcsEnumerateDevices(devices, &count) != HCS_SUCCESS) return false;
    uint32_t chosen = count;
    for (uint32_t i = 0; i < count; ++i) {
        if (devices[i].backend == HCS_BACKEND_VULKAN) { chosen = i; break; }
    }
    if (chosen == count) {
        std::fprintf(stderr, "{\"ok\":false,\"error\":\"no Vulkan device\"}\n");
        return false;
    }
    hcsDevice device = nullptr;
    if (hcsGetDevice(chosen, &device) != HCS_SUCCESS) return false;
    hcsContextDesc cdesc{};
    cdesc.struct_size = sizeof(cdesc);
    if (hcsCreateContext(device, &cdesc, &s.context) != HCS_SUCCESS) return false;
    hcsFlowDesc fdesc{};
    fdesc.struct_size = sizeof(fdesc);
    if (hcsFlowCreate(s.context, &fdesc, &s.flow) != HCS_SUCCESS) return false;
    s.valid = true;
    return true;
}

void closeSession(Session& s) {
    if (s.flow) hcsFlowDestroy(s.flow);
    if (s.context) hcsDestroyContext(s.context);
    s.valid = false;
}

hcsBuffer makeBuffer(hcsContext ctx, size_t bytes, const void* data) {
    hcsBufferDesc desc{};
    desc.struct_size = sizeof(desc);
    desc.usage = HCS_BUFFER_USAGE_STORAGE | HCS_BUFFER_USAGE_HOST_VISIBLE |
                 HCS_BUFFER_USAGE_TRANSFER_SRC | HCS_BUFFER_USAGE_TRANSFER_DST;
    desc.size = static_cast<uint64_t>(bytes);
    hcsBuffer buffer = nullptr;
    if (hcsBufferCreate(ctx, &desc, &buffer) != HCS_SUCCESS) return nullptr;
    if (data && hcsBufferUpload(buffer, 0, data, static_cast<uint64_t>(bytes)) != HCS_SUCCESS) {
        hcsBufferDestroy(buffer);
        return nullptr;
    }
    return buffer;
}

bool runShader(Session& s, const unsigned char* spv, unsigned int spv_len,
               const std::vector<hcsBuffer>& buffers, uint32_t groups,
               const uint32_t push[4]) {
    hcsProgram program = nullptr;
    hcsKernel kernel = nullptr;
    bool ok = false;
    if (hcsProgramCreateSpirv(s.context, spv, static_cast<size_t>(spv_len), &program) != HCS_SUCCESS) {
        std::fprintf(stderr, "SPIR-V program creation failed\n");
        return false;
    }
    if (hcsKernelFromProgram(program, &kernel) != HCS_SUCCESS) {
        hcsProgramDestroy(program);
        return false;
    }
    hcsDispatchDesc desc{};
    desc.struct_size = sizeof(desc);
    desc.buffer_count = static_cast<uint32_t>(buffers.size());
    desc.group_count_x = groups;
    desc.group_count_y = 1;
    desc.group_count_z = 1;
    desc.push_constants_size = 16;
    std::memcpy(desc.push_constants, push, 16);
    for (size_t i = 0; i < buffers.size() && i < 8; ++i) desc.buffers[i] = buffers[i];
    if (hcsDispatch(kernel, &desc, s.flow) == HCS_SUCCESS &&
        hcsFlowSynchronize(s.flow, 10000000000ull) == HCS_SUCCESS) {
        ok = true;
    }
    hcsKernelDestroy(kernel);
    hcsProgramDestroy(program);
    return ok;
}

uint32_t hash32(uint32_t x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    x ^= x >> 16;
    return x;
}

uint32_t floatBits(float v) {
    uint32_t bits = 0;
    std::memcpy(&bits, &v, sizeof(bits));
    return bits;
}

float bitsFloat(uint32_t bits) {
    float v = 0.0f;
    std::memcpy(&v, &bits, sizeof(v));
    return v;
}

bool closeEnough(float a, float b, float atol, float rtol) {
    return std::fabs(a - b) <= atol + rtol * std::fabs(b);
}

bool verifyCorrupt(Session& s) {
    const uint32_t n = 191;
    const uint32_t mask_token = 1000;
    const uint32_t seed = 12345;
    const float t = 0.35f;
    std::vector<int> x0(n), expected(2 * n), actual(2 * n);
    for (uint32_t i = 0; i < n; ++i) x0[i] = static_cast<int>(i * 7 + 3);
    for (uint32_t i = 0; i < n; ++i) {
        uint32_t h = hash32(i ^ seed);
        float u = static_cast<float>(h & 0x00ffffffu) / 16777216.0f;
        uint32_t m = u < t ? 1u : 0u;
        expected[i] = m ? static_cast<int>(mask_token) : x0[i];
        expected[n + i] = static_cast<int>(m);
    }
    hcsBuffer bx = makeBuffer(s.context, x0.size() * sizeof(int), x0.data());
    hcsBuffer bs = makeBuffer(s.context, actual.size() * sizeof(int), actual.data());
    uint32_t push[4] = { n, mask_token, seed, floatBits(t) };
    bool ok = bx && bs && runShader(s, hcs_spv_dlm_corrupt, hcs_spv_dlm_corrupt_len,
                                    { bx, bs }, (n + 63) / 64, push);
    if (ok) ok = hcsBufferDownload(bs, 0, actual.data(), actual.size() * sizeof(int)) == HCS_SUCCESS;
    if (ok) {
        for (size_t i = 0; i < expected.size(); ++i) {
            if (expected[i] != actual[i]) { ok = false; std::fprintf(stderr, "corrupt mismatch at %zu\n", i); break; }
        }
    }
    hcsBufferDestroy(bx);
    hcsBufferDestroy(bs);
    return ok;
}

bool verifyMaskedCE(Session& s) {
    const uint32_t n = 37, vocab = 24, masked = 24;
    std::vector<float> logits(static_cast<size_t>(n) * vocab);
    std::vector<int> target(n);
    std::vector<float> gradExpected(logits.size()), gradActual(logits.size());
    std::vector<float> lossExpected(n), lossActual(n);
    for (uint32_t i = 0; i < n; ++i) {
        for (uint32_t j = 0; j < vocab; ++j) {
            logits[i * vocab + j] = std::sin(static_cast<float>((i + 1) * (j + 3))) * 1.5f;
        }
        target[i] = (i % 3 == 0) ? -1 : static_cast<int>((i * 5) % vocab);
    }
    uint32_t count = 0;
    for (uint32_t i = 0; i < n; ++i) {
        if (target[i] < 0) { lossExpected[i] = 0.0f; continue; }
        ++count;
        float mx = -3.4028235e38f;
        for (uint32_t j = 0; j < vocab; ++j) mx = std::max(mx, logits[i * vocab + j]);
        float sum = 0.0f;
        for (uint32_t j = 0; j < vocab; ++j) sum += std::exp(logits[i * vocab + j] - mx);
        float ce = 0.0f;
        for (uint32_t j = 0; j < vocab; ++j) {
            float p = std::exp(logits[i * vocab + j] - mx) / sum;
            float g = p / static_cast<float>(masked);
            if (static_cast<int>(j) == target[i]) {
                ce = -std::log(std::max(p, 1e-30f));
                g -= 1.0f / static_cast<float>(masked);
            }
            gradExpected[i * vocab + j] = g;
        }
        lossExpected[i] = ce / static_cast<float>(masked);
    }
    hcsBuffer bl = makeBuffer(s.context, logits.size() * sizeof(float), logits.data());
    hcsBuffer bt = makeBuffer(s.context, target.size() * sizeof(int), target.data());
    hcsBuffer bg = makeBuffer(s.context, gradExpected.size() * sizeof(float), nullptr);
    hcsBuffer bo = makeBuffer(s.context, lossExpected.size() * sizeof(float), nullptr);
    uint32_t push[4] = { n, vocab, masked, 0 };
    bool ok = bl && bt && bg && bo && runShader(s, hcs_spv_dlm_masked_ce, hcs_spv_dlm_masked_ce_len,
                                                { bl, bt, bg, bo }, (n + 63) / 64, push);
    if (ok) {
        ok = hcsBufferDownload(bg, 0, gradActual.data(), gradActual.size() * sizeof(float)) == HCS_SUCCESS &&
             hcsBufferDownload(bo, 0, lossActual.data(), lossActual.size() * sizeof(float)) == HCS_SUCCESS;
    }
    if (ok) {
        for (size_t i = 0; i < gradActual.size() && ok; ++i)
            ok = closeEnough(gradActual[i], gradExpected[i], 2e-5f, 5e-3f);
        for (size_t i = 0; i < lossActual.size() && ok; ++i)
            ok = closeEnough(lossActual[i], lossExpected[i], 2e-5f, 5e-3f);
    }
    if (count != masked) ok = false;
    hcsBufferDestroy(bl); hcsBufferDestroy(bt); hcsBufferDestroy(bg); hcsBufferDestroy(bo);
    return ok;
}

bool verifyDenoise(Session& s) {
    const uint32_t n = 71, vocab = 19;
    const float threshold = 0.25f;
    std::vector<float> logits(static_cast<size_t>(n) * vocab);
    std::vector<int> stateExpected(3 * n), stateActual(3 * n);
    for (uint32_t i = 0; i < n; ++i) {
        for (uint32_t j = 0; j < vocab; ++j)
            logits[i * vocab + j] = std::cos(static_cast<float>((i + 2) * (j + 1))) * 0.8f;
        stateExpected[i] = -1;
        stateExpected[n + i] = 1;
        stateExpected[2 * n + i] = 0;
        stateActual[i] = -1;
        stateActual[n + i] = 1;
        stateActual[2 * n + i] = 0;
    }
    for (uint32_t i = 0; i < n; ++i) {
        float best = -3.4028235e38f;
        int best_id = 0;
        for (uint32_t j = 0; j < vocab; ++j)
            if (logits[i * vocab + j] > best) { best = logits[i * vocab + j]; best_id = static_cast<int>(j); }
        stateExpected[2 * n + i] = static_cast<int>(floatBits(best));
        if (best >= threshold) { stateExpected[i] = best_id; stateExpected[n + i] = 0; }
    }
    hcsBuffer bl = makeBuffer(s.context, logits.size() * sizeof(float), logits.data());
    hcsBuffer bs = makeBuffer(s.context, stateActual.size() * sizeof(int), stateActual.data());
    uint32_t push[4] = { n, vocab, floatBits(threshold), 0 };
    bool ok = bl && bs && runShader(s, hcs_spv_dlm_denoise, hcs_spv_dlm_denoise_len,
                                    { bl, bs }, (n + 63) / 64, push);
    if (ok) ok = hcsBufferDownload(bs, 0, stateActual.data(), stateActual.size() * sizeof(int)) == HCS_SUCCESS;
    if (ok) {
        for (size_t i = 0; i < stateExpected.size(); ++i) {
            if (stateExpected[i] != stateActual[i]) { ok = false; std::fprintf(stderr, "denoise mismatch at %zu\n", i); break; }
        }
    }
    hcsBufferDestroy(bl); hcsBufferDestroy(bs);
    return ok;
}

bool verifySgd(Session& s) {
    const uint32_t n = 257;
    const float lr = 0.01f;
    std::vector<float> param(n), grad(n), expected(n), actual(n);
    for (uint32_t i = 0; i < n; ++i) {
        param[i] = static_cast<float>(i % 11) * 0.1f;
        grad[i] = static_cast<float>(i % 7) * 0.05f - 0.15f;
        expected[i] = param[i] - lr * grad[i];
    }
    hcsBuffer bp = makeBuffer(s.context, param.size() * sizeof(float), param.data());
    hcsBuffer bg = makeBuffer(s.context, grad.size() * sizeof(float), grad.data());
    uint32_t push[4] = { n, floatBits(lr), 0, 0 };
    bool ok = bp && bg && runShader(s, hcs_spv_dlm_sgd, hcs_spv_dlm_sgd_len,
                                    { bp, bg }, (n + 63) / 64, push);
    if (ok) ok = hcsBufferDownload(bp, 0, actual.data(), actual.size() * sizeof(float)) == HCS_SUCCESS;
    if (ok) {
        for (uint32_t i = 0; i < n; ++i)
            if (!closeEnough(actual[i], expected[i], 1e-5f, 1e-5f)) { ok = false; break; }
    }
    hcsBufferDestroy(bp); hcsBufferDestroy(bg);
    return ok;
}

void printResult(const char* command, bool ok) {
    std::printf("{\"command\":\"%s\",\"ok\":%s}\n", command, ok ? "true" : "false");
}

}  // namespace

int main(int argc, char** argv) {
    std::string command = argc > 1 ? argv[1] : "verify";
    Session session;
    if (!openSession(session)) {
        std::printf("{\"ok\":false,\"error\":\"vulkan_session_failed\",\"command\":\"%s\"}\n",
                    command.c_str());
        return 2;
    }
    bool ok = true;
    if (command == "verify" || command == "infer") {
        ok = verifyCorrupt(session) && verifyDenoise(session);
    }
    if (command == "verify" || command == "train") {
        ok = verifyMaskedCE(session) && verifySgd(session) && ok;
    }
    if (command != "verify" && command != "infer" && command != "train") {
        std::printf("{\"ok\":false,\"error\":\"unknown_command\"}\n");
        closeSession(session);
        return 2;
    }
    printResult(command.c_str(), ok);
    closeSession(session);
    return ok ? 0 : 1;
}
