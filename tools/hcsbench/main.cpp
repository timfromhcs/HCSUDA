/*
 * HCSBENCH — reproducible micro-benchmarks for HCSUDA devices.
 *
 * Every sample measures one complete dispatch (submit + fence wait) because V1
 * dispatches are synchronous. Results therefore include dispatch overhead and
 * are not a pure kernel-throughput figure. The report states this explicitly.
 */

#include "hcsuda/hcsuda.h"
#include "core/internal.h"
#include "memory/hdd_ram_buffer.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

namespace {

struct Options {
    int deviceFilter = -1;
    int warmup = 5;
    int reps = 25;
    uint32_t vecElements = 1u << 20;
    uint32_t matSize = 256;
    std::string cacheDir;
    bool json = false;
    bool gpuTime = false;
};

struct Timing {
    double medianMs = 0.0;
    double p10Ms = 0.0;
    double p90Ms = 0.0;
    std::vector<double> samplesMs;
    std::vector<double> gpuSamplesMs;
    bool gpuMode = false;
    double gpuMedianMs = 0.0;
    bool ok = false;
    std::string error;
};

Timing measure(hcsContext context, bool wantGpuTime, int warmup, int reps,
               const std::function<hcsResult()>& fn)
{
    Timing timing;
    if (wantGpuTime && context) {
        timing.gpuMode = hcsGpuTimingEnable(context, 1) == HCS_SUCCESS;
    }
    auto gpuSample = [&]() {
        if (!timing.gpuMode) {
            return;
        }
        hcsGpuTimeInfo info{};
        info.struct_size = sizeof(info);
        if (hcsGetLastDispatchGpuTime(context, &info) == HCS_SUCCESS && info.valid != 0) {
            timing.gpuSamplesMs.push_back(static_cast<double>(info.gpu_ns) / 1e6);
        }
    };
    for (int i = 0; i < warmup; ++i) {
        if (fn() != HCS_SUCCESS) {
            timing.error = "warm-up dispatch failed";
            return timing;
        }
        gpuSample();
    }
    std::vector<double> samples;
    samples.reserve(static_cast<size_t>(reps));
    for (int i = 0; i < reps; ++i) {
        const auto begin = std::chrono::steady_clock::now();
        const hcsResult r = fn();
        const auto end = std::chrono::steady_clock::now();
        if (r != HCS_SUCCESS) {
            hcsErrorInfo info{};
            info.struct_size = sizeof(info);
            hcsGetLastError(&info);
            timing.error = std::string("dispatch failed: ") + info.message;
            return timing;
        }
        samples.push_back(std::chrono::duration<double, std::milli>(end - begin).count());
        gpuSample();
    }
    timing.samplesMs = samples;
    std::sort(samples.begin(), samples.end());
    const auto pick = [&samples](double q) {
        if (samples.empty()) {
            return 0.0;
        }
        const double idx = q * static_cast<double>(samples.size() - 1);
        return samples[static_cast<size_t>(idx + 0.5)];
    };
    timing.medianMs = pick(0.5);
    timing.p10Ms = pick(0.1);
    timing.p90Ms = pick(0.9);
    if (!timing.gpuSamplesMs.empty()) {
        std::vector<double> gpu = timing.gpuSamplesMs;
        std::sort(gpu.begin(), gpu.end());
        timing.gpuMedianMs = gpu[gpu.size() / 2];
    }
    timing.ok = true;
    return timing;
}

[[maybe_unused]] double mib(uint64_t bytes)
{
    return static_cast<double>(bytes) / (1024.0 * 1024.0);
}

void fill(std::vector<float>& data, int seed)
{
    for (size_t i = 0; i < data.size(); ++i) {
        const float x = static_cast<float>((i * 37 + static_cast<size_t>(seed) * 101) % 1000);
        data[i] = (x / 1000.0f - 0.5f) * 2.0f;
    }
}

/* Compares a benchmark result against an independently computed host reference.
 * Tolerance is relative with a 1.0 floor so near-zero values cannot dominate. */
bool verifyOutput(hcsBuffer buffer, const std::vector<float>& expected, float tolerance,
                  const char* kernel, const char* device)
{
    std::vector<float> actual(expected.size(), 0.0f);
    const uint64_t bytes = static_cast<uint64_t>(expected.size()) * sizeof(float);
    if (hcsBufferDownload(buffer, 0, actual.data(), bytes) != HCS_SUCCESS) {
        return false;
    }
    bool good = true;
    double worst = 0.0;
    for (size_t i = 0; i < expected.size(); ++i) {
        const double allowed =
            static_cast<double>(tolerance) *
            std::max(1.0, std::fabs(static_cast<double>(expected[i])));
        const double diff = std::fabs(static_cast<double>(actual[i]) - expected[i]);
        worst = std::max(worst, diff);
        if (diff > allowed) {
            good = false;
        }
    }
    if (!good) {
        std::fprintf(stderr, "[verify] %s mismatch on %s, worst %.3g\n", kernel, device, worst);
    }
    return good;
}

struct BenchRow {
    std::string device;
    std::string backend;
    std::string kernel;
    std::string shape;
    Timing timing;
    double gbytes = 0.0;
    double gflops = 0.0;
    bool verified = false;
};

void printRow(const BenchRow& row, bool json, bool firstJson)
{
    const double seconds = row.timing.medianMs / 1000.0;
    const double gbs = seconds > 0.0 ? row.gbytes / seconds : 0.0;
    const double gflops = seconds > 0.0 ? row.gflops / seconds : 0.0;
    if (json) {
        std::string samples;
        for (size_t i = 0; i < row.timing.samplesMs.size(); ++i) {
            if (i != 0) samples += ',';
            char sample[32];
            std::snprintf(sample, sizeof(sample), "%.6f", row.timing.samplesMs[i]);
            samples += sample;
        }
        std::string gpuSamples;
        for (size_t i = 0; i < row.timing.gpuSamplesMs.size(); ++i) {
            if (i != 0) gpuSamples += ',';
            char sample[32];
            std::snprintf(sample, sizeof(sample), "%.6f", row.timing.gpuSamplesMs[i]);
            gpuSamples += sample;
        }
        std::printf("%s{\"device\":\"%s\",\"backend\":\"%s\",\"kernel\":\"%s\","
                    "\"shape\":\"%s\",\"timing_mode\":\"%s\","
                    "\"sample_count\":%zu,\"samples_ms\":[%s],"
                    "\"median_ms\":%.6f,\"p10_ms\":%.6f,"
                    "\"p90_ms\":%.6f,\"gpu_samples_ms\":[%s],\"gpu_median_ms\":%.6f,"
                    "\"gb_per_s\":%.3f,\"gflop_per_s\":%.3f,"
                    "\"verified\":%s}",
                    firstJson ? "" : ",", row.device.c_str(), row.backend.c_str(),
                    row.kernel.c_str(), row.shape.c_str(),
                    row.timing.gpuMode ? "gpu_timestamp" : "wall_clock_submit_and_wait",
                    row.timing.samplesMs.size(),
                    samples.c_str(), row.timing.medianMs,
                    row.timing.p10Ms, row.timing.p90Ms, gpuSamples.c_str(),
                    row.timing.gpuMedianMs, gbs, gflops,
                    row.verified ? "true" : "false");
        return;
    }
    if (!row.timing.ok) {
        std::printf("  %-14s %-18s FAILED: %s\n", row.kernel.c_str(), row.shape.c_str(),
                    row.timing.error.c_str());
        return;
    }
    std::printf("  %-14s %-18s median %8.3f ms  p10 %8.3f  p90 %8.3f  "
                "%7.2f GB/s  %7.2f GFLOP/s%s\n",
                row.kernel.c_str(), row.shape.c_str(), row.timing.medianMs,
                row.timing.p10Ms, row.timing.p90Ms, gbs, gflops,
                row.verified ? "  [verified]" : "");
    if (row.timing.gpuMode) {
        std::printf("  %-14s %-18s GPU(ts) median %8.4f ms\n", "", "",
                    row.timing.gpuMedianMs);
    }
}

uint32_t vkMajor(uint32_t v) { return (v >> 22) & 0x7Fu; }
uint32_t vkMinor(uint32_t v) { return (v >> 12) & 0x3FFu; }

} // namespace

int main(int argc, char** argv)
{
    Options options;
    bool listKernels = false;
    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        if (std::strcmp(arg, "--json") == 0) {
            options.json = true;
        } else if (std::strcmp(arg, "--device") == 0 && i + 1 < argc) {
            options.deviceFilter = std::atoi(argv[++i]);
        } else if (std::strcmp(arg, "--reps") == 0 && i + 1 < argc) {
            options.reps = std::max(1, std::atoi(argv[++i]));
        } else if (std::strcmp(arg, "--warmup") == 0 && i + 1 < argc) {
            options.warmup = std::max(0, std::atoi(argv[++i]));
        } else if (std::strcmp(arg, "--size") == 0 && i + 1 < argc) {
            options.vecElements = static_cast<uint32_t>(std::max(1, std::atoi(argv[++i])));
        } else if (std::strcmp(arg, "--mat") == 0 && i + 1 < argc) {
            options.matSize = static_cast<uint32_t>(std::max(16, std::atoi(argv[++i])));
        } else if (std::strcmp(arg, "--cache-dir") == 0 && i + 1 < argc) {
            options.cacheDir = argv[++i];
        } else if (std::strcmp(arg, "--list-kernels") == 0) {
            listKernels = true;
        } else if (std::strcmp(arg, "--gpu-time") == 0) {
            options.gpuTime = true;
        } else if (std::strcmp(arg, "--help") == 0) {
            std::printf("usage: hcsbench [--json] [--device N] [--reps N] [--warmup N]\n"
                        "                [--size elements] [--mat dim] [--cache-dir path]\n"
                        "                [--gpu-time] [--list-kernels]\n");
            return 0;
        }
    }

    if (listKernels) {
        uint32_t count = 0;
        if (hcsEnumerateKernels(nullptr, &count) != HCS_SUCCESS) return 1;
        std::vector<hcsKernelInfo> kernels(count);
        for (auto& item : kernels) item.struct_size = sizeof(item);
        if (hcsEnumerateKernels(kernels.data(), &count) != HCS_SUCCESS) return 1;
        if (options.json) {
            std::printf("{\"kernel_count\":%u,\"kernels\":[", count);
            for (uint32_t k = 0; k < count; ++k) {
                std::printf("%s{\"name\":\"%s\",\"local_size_x\":%u}", k == 0 ? "" : ",",
                            kernels[k].name, kernels[k].local_size_x);
            }
            std::printf("]}\n");
        } else {
            for (const auto& item : kernels) {
                std::printf("%-24s local_size_x=%u\n", item.name, item.local_size_x);
            }
            std::printf("total=%u\n", count);
        }
        return 0;
    }

    if (!options.cacheDir.empty()) {
        hcs::setPipelineCacheDir(options.cacheDir);
    }
    if (hcsInit(nullptr) != HCS_SUCCESS) {
        std::fprintf(stderr, "hcsInit failed\n");
        return 1;
    }
    uint32_t count = 0;
    hcsEnumerateDevices(nullptr, &count);
    std::vector<hcsDeviceInfo> infos(count);
    hcsEnumerateDevices(infos.data(), &count);

    if (!options.json) {
        std::printf("%s HCSBENCH %s\n", HCS_PRODUCT_NAME, hcsGetVersionString());
        std::printf("Each sample = one dispatch including submit + fence wait (V1 is synchronous).\n");
        if (options.gpuTime) {
            std::printf("--gpu-time: samples additionally record GPU-timeline ns per dispatch.\n");
        }
        std::printf("warm-up %d, repetitions %d, vec elements %u, matmul %ux%ux%u\n\n",
                    options.warmup, options.reps, options.vecElements, options.matSize,
                    options.matSize, options.matSize);
    } else {
        std::printf("[");
    }

    bool firstJson = true;
    for (uint32_t i = 0; i < count; ++i) {
        if (options.deviceFilter >= 0 && static_cast<int>(i) != options.deviceFilter) {
            continue;
        }
        hcsDevice device = nullptr;
        if (hcsGetDevice(i, &device) != HCS_SUCCESS) {
            continue;
        }
        hcsContextDesc cdesc{};
        cdesc.struct_size = sizeof(cdesc);
        hcsContext context = nullptr;
        if (hcsCreateContext(device, &cdesc, &context) != HCS_SUCCESS) {
            hcsErrorInfo info{};
            info.struct_size = sizeof(info);
            hcsGetLastError(&info);
            std::fprintf(stderr, "context creation failed on device %u: %s\n", i, info.message);
            continue;
        }
        const std::string deviceName = infos[i].name;
        const std::string backendName = hcsBackendName(infos[i].backend);
        if (!options.json) {
            if (infos[i].backend == HCS_BACKEND_CPU) {
                std::printf("%s [%s]  HCS API %u\n", deviceName.c_str(),
                            backendName.c_str(), hcsGetApiVersion());
            } else {
                std::printf("%s [%s]  api %u.%u\n", deviceName.c_str(), backendName.c_str(),
                            vkMajor(infos[i].api_version), vkMinor(infos[i].api_version));
            }
        }

        std::vector<BenchRow> rows;

        /* vecadd */
        {
            const uint32_t n = options.vecElements;
            std::vector<float> a(n), b(n);
            fill(a, 1);
            fill(b, 2);
            hcsBufferDesc bd{};
            bd.struct_size = sizeof(bd);
            bd.size = static_cast<uint64_t>(n) * sizeof(float);
            bd.usage = HCS_BUFFER_USAGE_STORAGE | HCS_BUFFER_USAGE_HOST_VISIBLE;
            hcsBuffer bufA = nullptr, bufB = nullptr, bufC = nullptr;
            if (hcsBufferCreate(context, &bd, &bufA) == HCS_SUCCESS &&
                hcsBufferCreate(context, &bd, &bufB) == HCS_SUCCESS &&
                hcsBufferCreate(context, &bd, &bufC) == HCS_SUCCESS &&
                hcsBufferUpload(bufA, 0, a.data(), bd.size) == HCS_SUCCESS &&
                hcsBufferUpload(bufB, 0, b.data(), bd.size) == HCS_SUCCESS) {
                hcsKernel kernel = nullptr;
                if (hcsKernelCreate(context, "vecadd_f32", &kernel) == HCS_SUCCESS) {
                    struct {
                        uint32_t n;
                        float alpha;
                        uint32_t p0, p1;
                    } push{n, 1.5f, 0, 0};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = 3;
                    desc.buffers[0] = bufA;
                    desc.buffers[1] = bufB;
                    desc.buffers[2] = bufC;
                    desc.group_count_x = (n + 63) / 64;
                    desc.group_count_y = 1;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = "vecadd_f32";
                    row.shape = "n=" + std::to_string(n);
                    row.gbytes = 3.0 * n * sizeof(float) / 1e9;
                    row.gflops = 2.0 * n / 1e9;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        return hcsDispatch(kernel, &desc, nullptr);
                    });
                    /* Verify against a double-precision host reference. */
                    if (row.timing.ok) {
                        std::vector<float> out(n, 0.0f);
                        if (hcsBufferDownload(bufC, 0, out.data(), bd.size) == HCS_SUCCESS) {
                            bool good = true;
                            float worst = 0.0f;
                            for (uint32_t e = 0; e < n; ++e) {
                                const float ref = static_cast<float>(
                                    static_cast<double>(a[e]) + 1.5 * static_cast<double>(b[e]));
                                const float diff = std::fabs(out[e] - ref);
                                worst = std::max(worst, diff);
                                if (diff > 1e-4f) {
                                    good = false;
                                }
                            }
                            if (!good) {
                                std::fprintf(stderr,
                                             "[verify] vecadd mismatch on %s, worst %.3g\n",
                                             deviceName.c_str(), static_cast<double>(worst));
                            }
                            row.verified = good;
                        }
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (bufA) hcsBufferDestroy(bufA);
            if (bufB) hcsBufferDestroy(bufB);
            if (bufC) hcsBufferDestroy(bufC);
        }

        /* scale */
        {
            const uint32_t n = options.vecElements;
            std::vector<float> x(n);
            fill(x, 3);
            hcsBufferDesc bd{};
            bd.struct_size = sizeof(bd);
            bd.size = static_cast<uint64_t>(n) * sizeof(float);
            hcsBuffer in = nullptr, out = nullptr;
            if (hcsBufferCreate(context, &bd, &in) == HCS_SUCCESS &&
                hcsBufferCreate(context, &bd, &out) == HCS_SUCCESS &&
                hcsBufferUpload(in, 0, x.data(), bd.size) == HCS_SUCCESS) {
                hcsKernel kernel = nullptr;
                if (hcsKernelCreate(context, "scale_f32", &kernel) == HCS_SUCCESS) {
                    struct {
                        uint32_t n;
                        float alpha;
                        uint32_t p0, p1;
                    } push{n, 0.5f, 0, 0};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = 2;
                    desc.buffers[0] = in;
                    desc.buffers[1] = out;
                    desc.group_count_x = (n + 63) / 64;
                    desc.group_count_y = 1;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = "scale_f32";
                    row.shape = "n=" + std::to_string(n);
                    row.gbytes = 2.0 * n * sizeof(float) / 1e9;
                    row.gflops = n / 1e9;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        return hcsDispatch(kernel, &desc, nullptr);
                    });
                    if (row.timing.ok) {
                        std::vector<float> expected(n);
                        for (uint32_t idx = 0; idx < n; ++idx) {
                            expected[idx] = static_cast<float>(0.5 * static_cast<double>(x[idx]));
                        }
                        row.verified =
                            verifyOutput(out, expected, 2e-4f, "scale_f32", deviceName.c_str());
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (in) hcsBufferDestroy(in);
            if (out) hcsBufferDestroy(out);
        }

        /* reduce */
        {
            const uint32_t n = options.vecElements;
            const uint32_t groups = 256;
            std::vector<float> x(n);
            fill(x, 4);
            hcsBufferDesc bd{};
            bd.struct_size = sizeof(bd);
            bd.size = static_cast<uint64_t>(n) * sizeof(float);
            hcsBuffer in = nullptr, out = nullptr;
            hcsBufferDesc od{};
            od.struct_size = sizeof(od);
            od.size = groups * sizeof(float);
            if (hcsBufferCreate(context, &bd, &in) == HCS_SUCCESS &&
                hcsBufferCreate(context, &od, &out) == HCS_SUCCESS &&
                hcsBufferUpload(in, 0, x.data(), bd.size) == HCS_SUCCESS) {
                hcsKernel kernel = nullptr;
                if (hcsKernelCreate(context, "reduce_sum_f32", &kernel) == HCS_SUCCESS) {
                    struct {
                        uint32_t n;
                        uint32_t groups;
                        uint32_t p0, p1;
                    } push{n, groups, 0, 0};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = 2;
                    desc.buffers[0] = in;
                    desc.buffers[1] = out;
                    desc.group_count_x = groups;
                    desc.group_count_y = 1;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = "reduce_sum_f32";
                    row.shape = "n=" + std::to_string(n) + ", g=" + std::to_string(groups);
                    row.gbytes = n * sizeof(float) / 1e9;
                    row.gflops = n / 1e9;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        return hcsDispatch(kernel, &desc, nullptr);
                    });
                    if (row.timing.ok) {
                        const uint64_t chunk = (static_cast<uint64_t>(n) + groups - 1) / groups;
                        std::vector<float> expected(groups, 0.0f);
                        for (uint32_t g = 0; g < groups; ++g) {
                            const uint64_t first = static_cast<uint64_t>(g) * chunk;
                            const uint64_t last = std::min<uint64_t>(n, first + chunk);
                            double sum = 0.0;
                            for (uint64_t idx = first; idx < last; ++idx) {
                                sum += static_cast<double>(x[idx]);
                            }
                            expected[g] = static_cast<float>(sum);
                        }
                        row.verified = verifyOutput(out, expected, 1e-3f, "reduce_sum_f32",
                                                    deviceName.c_str());
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (in) hcsBufferDestroy(in);
            if (out) hcsBufferDestroy(out);
        }

        /* matmul */
        {
            const uint32_t d = options.matSize;
            std::vector<float> a(static_cast<size_t>(d) * d);
            std::vector<float> b(static_cast<size_t>(d) * d);
            fill(a, 5);
            fill(b, 6);
            hcsBufferDesc bd{};
            bd.struct_size = sizeof(bd);
            bd.size = static_cast<uint64_t>(d) * d * sizeof(float);
            hcsBuffer bufA = nullptr, bufB = nullptr, bufC = nullptr;
            if (hcsBufferCreate(context, &bd, &bufA) == HCS_SUCCESS &&
                hcsBufferCreate(context, &bd, &bufB) == HCS_SUCCESS &&
                hcsBufferCreate(context, &bd, &bufC) == HCS_SUCCESS &&
                hcsBufferUpload(bufA, 0, a.data(), bd.size) == HCS_SUCCESS &&
                hcsBufferUpload(bufB, 0, b.data(), bd.size) == HCS_SUCCESS) {
                hcsKernel kernel = nullptr;
                if (hcsKernelCreate(context, "matmul_f32", &kernel) == HCS_SUCCESS) {
                    struct {
                        uint32_t m, n, k, pad;
                    } push{d, d, d, 0};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = 3;
                    desc.buffers[0] = bufA;
                    desc.buffers[1] = bufB;
                    desc.buffers[2] = bufC;
                    desc.group_count_x = (d + 15) / 16;
                    desc.group_count_y = (d + 15) / 16;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = "matmul_f32";
                    row.shape = std::to_string(d) + "x" + std::to_string(d) + "x" +
                                std::to_string(d);
                    row.gbytes = (2.0 * d * d + static_cast<double>(d) * d) * sizeof(float) / 1e9;
                    row.gflops = 2.0 * d * d * d / 1e9;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        return hcsDispatch(kernel, &desc, nullptr);
                    });
                    if (row.timing.ok) {
                        std::vector<float> expected(static_cast<size_t>(d) * d, 0.0f);
                        for (uint32_t rowIdx = 0; rowIdx < d; ++rowIdx) {
                            for (uint32_t col = 0; col < d; ++col) {
                                double sum = 0.0;
                                for (uint32_t k = 0; k < d; ++k) {
                                    sum += static_cast<double>(
                                        a[static_cast<size_t>(rowIdx) * d + k]) *
                                           static_cast<double>(
                                               b[static_cast<size_t>(k) * d + col]);
                                }
                                expected[static_cast<size_t>(rowIdx) * d + col] =
                                    static_cast<float>(sum);
                            }
                        }
                        row.verified = verifyOutput(bufC, expected, 1e-3f, "matmul_f32",
                                                    deviceName.c_str());
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (bufA) hcsBufferDestroy(bufA);
            if (bufB) hcsBufferDestroy(bufB);
            if (bufC) hcsBufferDestroy(bufC);
        }

        /* matvec: y = A*x, row major; verified against a double-precision host reference. */
        {
            const uint32_t d = options.matSize;
            std::vector<float> a(static_cast<size_t>(d) * d), x(d);
            fill(a, 3);
            fill(x, 5);
            hcsBufferDesc matrixDesc{};
            matrixDesc.struct_size = sizeof(matrixDesc);
            matrixDesc.size = static_cast<uint64_t>(d) * d * sizeof(float);
            hcsBufferDesc vectorDesc{};
            vectorDesc.struct_size = sizeof(vectorDesc);
            vectorDesc.size = static_cast<uint64_t>(d) * sizeof(float);
            hcsBuffer bufA = nullptr, bufX = nullptr, bufY = nullptr;
            if (hcsBufferCreate(context, &matrixDesc, &bufA) == HCS_SUCCESS &&
                hcsBufferCreate(context, &vectorDesc, &bufX) == HCS_SUCCESS &&
                hcsBufferCreate(context, &vectorDesc, &bufY) == HCS_SUCCESS &&
                hcsBufferUpload(bufA, 0, a.data(), matrixDesc.size) == HCS_SUCCESS &&
                hcsBufferUpload(bufX, 0, x.data(), vectorDesc.size) == HCS_SUCCESS) {
                hcsKernel kernel = nullptr;
                if (hcsKernelCreate(context, "matvec_f32", &kernel) == HCS_SUCCESS) {
                    struct {
                        uint32_t rows, cols, pad0, pad1;
                    } push{d, d, 0, 0};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = 3;
                    desc.buffers[0] = bufA;
                    desc.buffers[1] = bufX;
                    desc.buffers[2] = bufY;
                    desc.group_count_x = (d + 63) / 64;
                    desc.group_count_y = 1;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = "matvec_f32";
                    row.shape = std::to_string(d) + "x" + std::to_string(d);
                    row.gbytes = (static_cast<double>(d) * d + 2.0 * d) * sizeof(float) / 1e9;
                    row.gflops = 2.0 * d * d / 1e9;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        return hcsDispatch(kernel, &desc, nullptr);
                    });
                    if (row.timing.ok) {
                        std::vector<float> expected(d, 0.0f);
                        for (uint32_t rowIdx = 0; rowIdx < d; ++rowIdx) {
                            double acc = 0.0;
                            for (uint32_t col = 0; col < d; ++col) {
                                acc += static_cast<double>(
                                           a[static_cast<size_t>(rowIdx) * d + col]) *
                                       static_cast<double>(x[col]);
                            }
                            expected[rowIdx] = static_cast<float>(acc);
                        }
                        row.verified = verifyOutput(bufY, expected, 1e-3f, "matvec_f32",
                                                    deviceName.c_str());
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (bufA) hcsBufferDestroy(bufA);
            if (bufX) hcsBufferDestroy(bufX);
            if (bufY) hcsBufferDestroy(bufY);
        }

        /* V21-003: fused Q8_0 GEMV. rows=256, cols=1024 (hidden-size class from
         * the SOTA note), 32 blocks/row, word-aligned row stride. Byte traffic is
         * the packed Q8_0 stream + activations, so GB/s reports decoded-weight
         * bytes actually moved (0.032 kiB per weight element). */
        {
            const uint32_t qrows = 256, qcols = 1024;
            const uint32_t blocksPerRow = (qcols + 31) / 32;
            const size_t rowBytes = static_cast<size_t>(blocksPerRow) * 34;
            const size_t rowStride = ((rowBytes + 3) / 4) * 4;
            std::vector<float> w(static_cast<size_t>(qrows) * qcols), x(qcols);
            fill(w, 149);
            fill(x, 151);
            std::vector<uint8_t> packed(rowStride * qrows, 0u);
            bool quantOk = true;
            for (uint32_t r = 0; r < qrows; ++r) {
                quantOk = quantOk && hcs::memory::quantizeF32ToQ8_0(
                                         w.data() + static_cast<size_t>(r) * qcols,
                                         packed.data() + r * rowStride, qcols) == HCS_SUCCESS;
            }
            if (quantOk) {
                std::vector<uint32_t> words(rowStride / 4 * qrows, 0u);
                for (size_t b = 0; b < packed.size(); ++b) {
                    words[b >> 2] |= static_cast<uint32_t>(packed[b]) << ((b & 3u) * 8u);
                }
                hcsBuffer bufQ = nullptr, bufX2 = nullptr, bufY2 = nullptr;
                hcsBufferDesc qDesc{}, xDesc{}, yDesc{};
                qDesc.struct_size = sizeof(qDesc);
                qDesc.size = static_cast<uint64_t>(words.size()) * sizeof(uint32_t);
                xDesc.struct_size = sizeof(xDesc);
                xDesc.size = static_cast<uint64_t>(qcols) * sizeof(float);
                yDesc.struct_size = sizeof(yDesc);
                yDesc.size = static_cast<uint64_t>(qrows) * sizeof(float);
                if (hcsBufferCreate(context, &qDesc, &bufQ) == HCS_SUCCESS &&
                    hcsBufferCreate(context, &xDesc, &bufX2) == HCS_SUCCESS &&
                    hcsBufferCreate(context, &yDesc, &bufY2) == HCS_SUCCESS &&
                    hcsBufferUpload(bufQ, 0, words.data(), words.size() * sizeof(uint32_t)) == HCS_SUCCESS &&
                    hcsBufferUpload(bufX2, 0, x.data(), qcols * sizeof(float)) == HCS_SUCCESS) {
                    hcsKernel kernel = nullptr;
                    if (hcsKernelCreate(context, "gemv_q8_0_f32", &kernel) == HCS_SUCCESS) {
                        struct {
                            uint32_t rows, cols, roundUpWords, pad0;
                        } push{qrows, qcols, static_cast<uint32_t>(rowStride / 4), 0};
                        hcsDispatchDesc desc{};
                        desc.struct_size = sizeof(desc);
                        desc.buffer_count = 3;
                        desc.buffers[0] = bufQ;
                        desc.buffers[1] = bufX2;
                        desc.buffers[2] = bufY2;
                        desc.group_count_x = qrows;
                        desc.group_count_y = 1;
                        desc.group_count_z = 1;
                        desc.push_constants_size = sizeof(push);
                        std::memcpy(desc.push_constants, &push, sizeof(push));
                        BenchRow row;
                        row.device = deviceName;
                        row.backend = backendName;
                        row.kernel = "gemv_q8_0_f32";
                        row.shape = std::to_string(qrows) + "x" + std::to_string(qcols);
                        row.gbytes = (static_cast<double>(qrows) * rowBytes + qcols * sizeof(float) +
                                      qrows * sizeof(float)) / 1e9;
                        row.gflops = 2.0 * qrows * qcols / 1e9;
                        row.timing = measure(context, options.gpuTime, options.warmup, options.reps,
                                             [&]() { return hcsDispatch(kernel, &desc, nullptr); });
                        if (row.timing.ok) {
                            /* Oracle: dequant each row then dot in f64 (wide tolerance for
                             * the f32 accumulation-order difference). */
                            std::vector<float> expected(qrows, 0.0f);
                            std::vector<float> rowF32(qcols);
                            for (uint32_t r = 0; r < qrows; ++r) {
                                hcs::memory::dequantizeQ8_0ToF32(packed.data() + r * rowStride,
                                                                 rowF32.data(), qcols);
                                double acc = 0.0;
                                for (uint32_t k = 0; k < qcols; ++k) {
                                    acc += static_cast<double>(rowF32[k]) *
                                           static_cast<double>(x[k]);
                                }
                                expected[r] = static_cast<float>(acc);
                            }
                            row.verified = verifyOutput(bufY2, expected, 5e-3f, "gemv_q8_0_f32",
                                                        deviceName.c_str());
                        }
                        rows.push_back(row);
                        hcsKernelDestroy(kernel);
                    }
                }
                if (bufQ) hcsBufferDestroy(bufQ);
                if (bufX2) hcsBufferDestroy(bufX2);
                if (bufY2) hcsBufferDestroy(bufY2);
            }
        }

        /* V21-002: dequant_q8_0_f32 throughput. n=1Mi elements (~32768 blocks). */
        {
            const uint32_t qn = 1024 * 1024;
            const size_t packedBytes = static_cast<size_t>(qn) / 32 * 34;
            std::vector<float> src(qn);
            fill(src, 163);
            std::vector<uint8_t> packed(packedBytes, 0u);
            if (hcs::memory::quantizeF32ToQ8_0(src.data(), packed.data(), qn) == HCS_SUCCESS) {
                std::vector<uint32_t> words((packedBytes + 3) / 4, 0u);
                for (size_t b = 0; b < packedBytes; ++b) {
                    words[b >> 2] |= static_cast<uint32_t>(packed[b]) << ((b & 3u) * 8u);
                }
                hcsBufferDesc qDesc{}, yDesc{};
                qDesc.struct_size = sizeof(qDesc);
                qDesc.size = static_cast<uint64_t>(words.size()) * sizeof(uint32_t);
                yDesc.struct_size = sizeof(yDesc);
                yDesc.size = static_cast<uint64_t>(qn) * sizeof(float);
                hcsBuffer bufQ = nullptr, bufY = nullptr;
                if (hcsBufferCreate(context, &qDesc, &bufQ) == HCS_SUCCESS &&
                    hcsBufferCreate(context, &yDesc, &bufY) == HCS_SUCCESS &&
                    hcsBufferUpload(bufQ, 0, words.data(), words.size() * sizeof(uint32_t)) == HCS_SUCCESS) {
                    hcsKernel kernel = nullptr;
                    if (hcsKernelCreate(context, "dequant_q8_0_f32", &kernel) == HCS_SUCCESS) {
                        struct {
                            uint32_t n, p0, p1, p2;
                        } push{qn, 0, 0, 0};
                        hcsDispatchDesc desc{};
                        desc.struct_size = sizeof(desc);
                        desc.buffer_count = 2;
                        desc.buffers[0] = bufQ;
                        desc.buffers[1] = bufY;
                        desc.group_count_x = (qn + 63) / 64;
                        desc.group_count_y = 1;
                        desc.group_count_z = 1;
                        desc.push_constants_size = sizeof(push);
                        std::memcpy(desc.push_constants, &push, sizeof(push));
                        BenchRow row;
                        row.device = deviceName;
                        row.backend = backendName;
                        row.kernel = "dequant_q8_0_f32";
                        row.shape = "n=" + std::to_string(qn);
                        row.gbytes = (static_cast<double>(packedBytes) + qn * sizeof(float)) / 1e9;
                        row.gflops = 0.0;
                        row.timing = measure(context, options.gpuTime, options.warmup, options.reps,
                                             [&]() { return hcsDispatch(kernel, &desc, nullptr); });
                        if (row.timing.ok) {
                            std::vector<float> expected(qn, 0.0f);
                            hcs::memory::dequantizeQ8_0ToF32(packed.data(), expected.data(), qn);
                            row.verified = verifyOutput(bufY, expected, 1e-6f, "dequant_q8_0_f32",
                                                        deviceName.c_str());
                        }
                        rows.push_back(row);
                        hcsKernelDestroy(kernel);
                    }
                }
                if (bufQ) hcsBufferDestroy(bufQ);
                if (bufY) hcsBufferDestroy(bufY);
            }
        }

        /* V21-003: fused F16 GEMV. rows=256, cols=1024 (hidden-size class),
           word-aligned row stride (cols*2 bytes). */
        {
            const uint32_t qrows = 256, qcols = 1024;
            const size_t rowBytes = static_cast<size_t>(qcols) * 2;
            const size_t rowStride = ((rowBytes + 3) / 4) * 4;
            std::vector<float> w(static_cast<size_t>(qrows) * qcols), x(qcols);
            fill(w, 181);
            fill(x, 191);
            std::vector<uint16_t> bits(static_cast<size_t>(qrows) * qcols);
            hcs::memory::quantizeF32ToF16(w.data(), bits.data(), w.size());
            std::vector<uint32_t> words(rowStride / 4 * qrows, 0u);
            for (uint32_t r = 0; r < qrows; ++r) {
                for (uint32_t k = 0; k < qcols; ++k) {
                    const size_t byteIdx = static_cast<size_t>(r) * rowStride + k * 2;
                    const uint32_t half = bits[static_cast<size_t>(r) * qcols + k];
                    words[byteIdx >> 2] |= (k & 1u) == 0u ? half : (half << 16);
                }
            }
            hcsBufferDesc wDesc{}, xDesc{}, yDesc{};
            wDesc.struct_size = sizeof(wDesc);
            wDesc.size = static_cast<uint64_t>(words.size()) * sizeof(uint32_t);
            xDesc.struct_size = sizeof(xDesc);
            xDesc.size = static_cast<uint64_t>(qcols) * sizeof(float);
            yDesc.struct_size = sizeof(yDesc);
            yDesc.size = static_cast<uint64_t>(qrows) * sizeof(float);
            hcsBuffer bufW = nullptr, bufX2 = nullptr, bufY2 = nullptr;
            if (hcsBufferCreate(context, &wDesc, &bufW) == HCS_SUCCESS &&
                hcsBufferCreate(context, &xDesc, &bufX2) == HCS_SUCCESS &&
                hcsBufferCreate(context, &yDesc, &bufY2) == HCS_SUCCESS &&
                hcsBufferUpload(bufW, 0, words.data(), words.size() * sizeof(uint32_t)) == HCS_SUCCESS &&
                hcsBufferUpload(bufX2, 0, x.data(), qcols * sizeof(float)) == HCS_SUCCESS) {
                hcsKernel kernel = nullptr;
                if (hcsKernelCreate(context, "gemv_f16_f32", &kernel) == HCS_SUCCESS) {
                    struct {
                        uint32_t nrows, ncols, roundUpWords, pad0;
                    } push{qrows, qcols, static_cast<uint32_t>(rowStride / 4), 0};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = 3;
                    desc.buffers[0] = bufW;
                    desc.buffers[1] = bufX2;
                    desc.buffers[2] = bufY2;
                    desc.group_count_x = qrows;
                    desc.group_count_y = 1;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = "gemv_f16_f32";
                    row.shape = std::to_string(qrows) + "x" + std::to_string(qcols);
                    row.gbytes = (static_cast<double>(qrows) * rowBytes + qcols * sizeof(float) +
                                  qrows * sizeof(float)) / 1e9;
                    row.gflops = 2.0 * qrows * qcols / 1e9;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps,
                                         [&]() { return hcsDispatch(kernel, &desc, nullptr); });
                    if (row.timing.ok) {
                        std::vector<float> expected(qrows, 0.0f);
                        std::vector<float> rowF32(qcols);
                        for (uint32_t r = 0; r < qrows; ++r) {
                            hcs::memory::dequantizeF16ToF32(
                                bits.data() + static_cast<size_t>(r) * qcols, rowF32.data(), qcols);
                            double acc = 0.0;
                            for (uint32_t k = 0; k < qcols; ++k) {
                                acc += static_cast<double>(rowF32[k]) * static_cast<double>(x[k]);
                            }
                            expected[r] = static_cast<float>(acc);
                        }
                        row.verified = verifyOutput(bufY2, expected, 5e-3f, "gemv_f16_f32",
                                                    deviceName.c_str());
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (bufW) hcsBufferDestroy(bufW);
            if (bufX2) hcsBufferDestroy(bufX2);
            if (bufY2) hcsBufferDestroy(bufY2);
        }

        /* V21-002: dequant_f16_f32 throughput. n=1Mi elements (2 MiB packed). */
        {
            const uint32_t qn = 1024 * 1024;
            std::vector<float> src(qn);
            fill(src, 167);
            std::vector<uint16_t> bits(qn);
            hcs::memory::quantizeF32ToF16(src.data(), bits.data(), qn);
            std::vector<uint32_t> words((qn + 1) / 2, 0u);
            for (size_t i = 0; i < qn; ++i) {
                if ((i & 1u) == 0u) words[i >> 1] |= bits[i];
                else words[i >> 1] |= static_cast<uint32_t>(bits[i]) << 16;
            }
            hcsBufferDesc xDesc{}, yDesc{};
            xDesc.struct_size = sizeof(xDesc);
            xDesc.size = static_cast<uint64_t>(words.size()) * sizeof(uint32_t);
            yDesc.struct_size = sizeof(yDesc);
            yDesc.size = static_cast<uint64_t>(qn) * sizeof(float);
            hcsBuffer bufX = nullptr, bufY = nullptr;
            if (hcsBufferCreate(context, &xDesc, &bufX) == HCS_SUCCESS &&
                hcsBufferCreate(context, &yDesc, &bufY) == HCS_SUCCESS &&
                hcsBufferUpload(bufX, 0, words.data(), words.size() * sizeof(uint32_t)) == HCS_SUCCESS) {
                hcsKernel kernel = nullptr;
                if (hcsKernelCreate(context, "dequant_f16_f32", &kernel) == HCS_SUCCESS) {
                    struct {
                        uint32_t n, p0, p1, p2;
                    } push{qn, 0, 0, 0};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = 2;
                    desc.buffers[0] = bufX;
                    desc.buffers[1] = bufY;
                    desc.group_count_x = (qn + 63) / 64;
                    desc.group_count_y = 1;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = "dequant_f16_f32";
                    row.shape = "n=" + std::to_string(qn);
                    row.gbytes = (static_cast<double>(qn) * 2 + qn * sizeof(float)) / 1e9;
                    row.gflops = 0.0;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps,
                                         [&]() { return hcsDispatch(kernel, &desc, nullptr); });
                    if (row.timing.ok) {
                        std::vector<float> expected(qn, 0.0f);
                        hcs::memory::dequantizeF16ToF32(bits.data(), expected.data(), qn);
                        row.verified = verifyOutput(bufY, expected, 1e-6f, "dequant_f16_f32",
                                                    deviceName.c_str());
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (bufX) hcsBufferDestroy(bufX);
            if (bufY) hcsBufferDestroy(bufY);
        }

        /* V21.1a: split Q8_0 GEMV (kSplits=32, two-pass). Partial pass only —
           the reduce pass is shared with the dot/reduce family. */
        {
            const uint32_t qrows = 256, qcols = 1024, ksplits = 32;
            const uint32_t blocksPerRow = (qcols + 31) / 32;
            const size_t rowBytes = static_cast<size_t>(blocksPerRow) * 34;
            const size_t rowStride = ((rowBytes + 3) / 4) * 4;
            std::vector<float> w(static_cast<size_t>(qrows) * qcols), x(qcols);
            fill(w, 269);
            fill(x, 271);
            std::vector<uint8_t> packed(rowStride * qrows, 0u);
            bool quantOk = true;
            for (uint32_t r = 0; r < qrows; ++r) {
                quantOk = quantOk && hcs::memory::quantizeF32ToQ8_0(
                                         w.data() + static_cast<size_t>(r) * qcols,
                                         packed.data() + r * rowStride, qcols) == HCS_SUCCESS;
            }
            if (quantOk) {
                std::vector<uint32_t> words(rowStride / 4 * qrows, 0u);
                for (size_t b = 0; b < packed.size(); ++b) {
                    words[b >> 2] |= static_cast<uint32_t>(packed[b]) << ((b & 3u) * 8u);
                }
                hcsBufferDesc qDesc{}, xDesc{}, pDesc{};
                qDesc.struct_size = sizeof(qDesc);
                qDesc.size = static_cast<uint64_t>(words.size()) * sizeof(uint32_t);
                xDesc.struct_size = sizeof(xDesc);
                xDesc.size = static_cast<uint64_t>(qcols) * sizeof(float);
                pDesc.struct_size = sizeof(pDesc);
                pDesc.size = static_cast<uint64_t>(ksplits * qrows) * sizeof(float);
                hcsBuffer bufQ = nullptr, bufX2 = nullptr, bufP = nullptr;
                if (hcsBufferCreate(context, &qDesc, &bufQ) == HCS_SUCCESS &&
                    hcsBufferCreate(context, &xDesc, &bufX2) == HCS_SUCCESS &&
                    hcsBufferCreate(context, &pDesc, &bufP) == HCS_SUCCESS &&
                    hcsBufferUpload(bufQ, 0, words.data(), words.size() * sizeof(uint32_t)) == HCS_SUCCESS &&
                    hcsBufferUpload(bufX2, 0, x.data(), qcols * sizeof(float)) == HCS_SUCCESS) {
                    hcsKernel kernel = nullptr;
                    if (hcsKernelCreate(context, "gemv_q8_0_split_f32", &kernel) == HCS_SUCCESS) {
                        struct {
                            uint32_t nrows, ncols, roundUpWords, kSplits;
                        } push{qrows, qcols, static_cast<uint32_t>(rowStride / 4), ksplits};
                        hcsDispatchDesc desc{};
                        desc.struct_size = sizeof(desc);
                        desc.buffer_count = 3;
                        desc.buffers[0] = bufQ;
                        desc.buffers[1] = bufX2;
                        desc.buffers[2] = bufP;
                        desc.group_count_x = qrows * ksplits;
                        desc.group_count_y = 1;
                        desc.group_count_z = 1;
                        desc.push_constants_size = sizeof(push);
                        std::memcpy(desc.push_constants, &push, sizeof(push));
                        BenchRow row;
                        row.device = deviceName;
                        row.backend = backendName;
                        row.kernel = "gemv_q8_0_split_f32";
                        row.shape = std::to_string(qrows) + "x" + std::to_string(qcols) +
                                    " ks=" + std::to_string(ksplits);
                        row.gbytes = (static_cast<double>(qrows) * rowBytes + qcols * sizeof(float) +
                                      ksplits * qrows * sizeof(float)) / 1e9;
                        row.gflops = 2.0 * qrows * qcols / 1e9;
                        row.timing = measure(context, options.gpuTime, options.warmup, options.reps,
                                             [&]() { return hcsDispatch(kernel, &desc, nullptr); });
                        if (row.timing.ok) {
                            /* Spot verification: split 0, row 0 against the per-slice oracle. */
                            std::vector<float> partials(static_cast<size_t>(ksplits) * qrows, 0.0f);
                            if (hcsBufferDownload(bufP, 0, partials.data(),
                                                  partials.size() * sizeof(float)) == HCS_SUCCESS) {
                                std::vector<float> rowF32(qcols);
                                hcs::memory::dequantizeQ8_0ToF32(packed.data(), rowF32.data(), qcols);
                                double acc = 0.0;
                                const uint32_t splitBlocks = (blocksPerRow + ksplits - 1) / ksplits;
                                for (uint32_t k = 0; k < splitBlocks * 32 && k < qcols; ++k) {
                                    acc += static_cast<double>(rowF32[k]) *
                                           static_cast<double>(x[k]);
                                }
                                row.verified = std::fabs(partials[0] - acc) <= 1e-4 *
                                               std::max(1.0, std::fabs(acc));
                            }
                        }
                        rows.push_back(row);
                        hcsKernelDestroy(kernel);
                    }
                }
                if (bufQ) hcsBufferDestroy(bufQ);
                if (bufX2) hcsBufferDestroy(bufX2);
                if (bufP) hcsBufferDestroy(bufP);
            }
        }

        /* V21.1d: split F16 GEMV (kSplits=32, two-pass). Partial pass only. */
        {
            const uint32_t qrows = 256, qcols = 1024, ksplits = 32;
            const size_t rowBytes = static_cast<size_t>(qcols) * 2;
            const size_t rowStride = ((rowBytes + 3) / 4) * 4;
            std::vector<float> w(static_cast<size_t>(qrows) * qcols), x(qcols);
            fill(w, 311);
            fill(x, 313);
            std::vector<uint16_t> bits(static_cast<size_t>(qrows) * qcols);
            hcs::memory::quantizeF32ToF16(w.data(), bits.data(), w.size());
            std::vector<uint32_t> words(rowStride / 4 * qrows, 0u);
            for (uint32_t r = 0; r < qrows; ++r) {
                for (uint32_t k = 0; k < qcols; ++k) {
                    const size_t byteIdx = static_cast<size_t>(r) * rowStride + k * 2;
                    const uint32_t half = bits[static_cast<size_t>(r) * qcols + k];
                    words[byteIdx >> 2] |= (k & 1u) == 0u ? half : (half << 16);
                }
            }
            hcsBufferDesc wDesc{}, xDesc{}, pDesc{};
            wDesc.struct_size = sizeof(wDesc);
            wDesc.size = static_cast<uint64_t>(words.size()) * sizeof(uint32_t);
            xDesc.struct_size = sizeof(xDesc);
            xDesc.size = static_cast<uint64_t>(qcols) * sizeof(float);
            pDesc.struct_size = sizeof(pDesc);
            pDesc.size = static_cast<uint64_t>(ksplits * qrows) * sizeof(float);
            hcsBuffer bufW = nullptr, bufX2 = nullptr, bufP = nullptr;
            if (hcsBufferCreate(context, &wDesc, &bufW) == HCS_SUCCESS &&
                hcsBufferCreate(context, &xDesc, &bufX2) == HCS_SUCCESS &&
                hcsBufferCreate(context, &pDesc, &bufP) == HCS_SUCCESS &&
                hcsBufferUpload(bufW, 0, words.data(), words.size() * sizeof(uint32_t)) == HCS_SUCCESS &&
                hcsBufferUpload(bufX2, 0, x.data(), qcols * sizeof(float)) == HCS_SUCCESS) {
                hcsKernel kernel = nullptr;
                if (hcsKernelCreate(context, "gemv_f16_split_f32", &kernel) == HCS_SUCCESS) {
                    struct {
                        uint32_t nrows, ncols, roundUpWords, kSplits;
                    } push{qrows, qcols, static_cast<uint32_t>(rowStride / 4), ksplits};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = 3;
                    desc.buffers[0] = bufW;
                    desc.buffers[1] = bufX2;
                    desc.buffers[2] = bufP;
                    desc.group_count_x = qrows * ksplits;
                    desc.group_count_y = 1;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = "gemv_f16_split_f32";
                    row.shape = std::to_string(qrows) + "x" + std::to_string(qcols) +
                                " ks=" + std::to_string(ksplits);
                    row.gbytes = (static_cast<double>(qrows) * rowBytes + qcols * sizeof(float) +
                                  ksplits * qrows * sizeof(float)) / 1e9;
                    row.gflops = 2.0 * qrows * qcols / 1e9;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps,
                                         [&]() { return hcsDispatch(kernel, &desc, nullptr); });
                    if (row.timing.ok) {
                        std::vector<float> partials(static_cast<size_t>(ksplits) * qrows, 0.0f);
                        if (hcsBufferDownload(bufP, 0, partials.data(),
                                              partials.size() * sizeof(float)) == HCS_SUCCESS) {
                            std::vector<float> rowF32(qcols);
                            hcs::memory::dequantizeF16ToF32(bits.data(), rowF32.data(), qcols);
                            double acc = 0.0;
                            const uint32_t splitElems = (qcols + ksplits - 1) / ksplits;
                            for (uint32_t k = 0; k < splitElems && k < qcols; ++k) {
                                acc += static_cast<double>(rowF32[k]) *
                                       static_cast<double>(x[k]);
                            }
                            row.verified = std::fabs(partials[0] - acc) <= 1e-4 *
                                           std::max(1.0, std::fabs(acc));
                        }
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (bufW) hcsBufferDestroy(bufW);
            if (bufX2) hcsBufferDestroy(bufX2);
            if (bufP) hcsBufferDestroy(bufP);
        }

        /* dot: partial products, then a single-workgroup final reduction. */
        {
            const uint32_t n = options.vecElements;
            const uint32_t groups = 256;
            std::vector<float> a(n), b(n), out(1, 0.0f);
            fill(a, 8);
            fill(b, 9);
            hcsBufferDesc vectorDesc{};
            vectorDesc.struct_size = sizeof(vectorDesc);
            vectorDesc.size = static_cast<uint64_t>(n) * sizeof(float);
            hcsBufferDesc partialDesc{};
            partialDesc.struct_size = sizeof(partialDesc);
            partialDesc.size = static_cast<uint64_t>(groups) * sizeof(float);
            hcsBufferDesc outDesc{};
            outDesc.struct_size = sizeof(outDesc);
            outDesc.size = sizeof(float);
            hcsBuffer bufA = nullptr, bufB = nullptr, bufP = nullptr, bufOut = nullptr;
            if (hcsBufferCreate(context, &vectorDesc, &bufA) == HCS_SUCCESS &&
                hcsBufferCreate(context, &vectorDesc, &bufB) == HCS_SUCCESS &&
                hcsBufferCreate(context, &partialDesc, &bufP) == HCS_SUCCESS &&
                hcsBufferCreate(context, &outDesc, &bufOut) == HCS_SUCCESS &&
                hcsBufferUpload(bufA, 0, a.data(), vectorDesc.size) == HCS_SUCCESS &&
                hcsBufferUpload(bufB, 0, b.data(), vectorDesc.size) == HCS_SUCCESS) {
                hcsKernel dotKernel = nullptr, finalKernel = nullptr;
                if (hcsKernelCreate(context, "dot_f32", &dotKernel) == HCS_SUCCESS &&
                    hcsKernelCreate(context, "reduce_final_f32", &finalKernel) == HCS_SUCCESS) {
                    struct { uint32_t n, groups, pad0, pad1; } dotPush{n, groups, 0, 0};
                    struct { uint32_t n, pad0, pad1, pad2; } finalPush{groups, 0, 0, 0};
                    hcsDispatchDesc dotDesc{};
                    dotDesc.struct_size = sizeof(dotDesc);
                    dotDesc.buffer_count = 3;
                    dotDesc.buffers[0] = bufA;
                    dotDesc.buffers[1] = bufB;
                    dotDesc.buffers[2] = bufP;
                    dotDesc.group_count_x = groups;
                    dotDesc.group_count_y = 1;
                    dotDesc.group_count_z = 1;
                    dotDesc.push_constants_size = sizeof(dotPush);
                    std::memcpy(dotDesc.push_constants, &dotPush, sizeof(dotPush));
                    hcsDispatchDesc finalDesc{};
                    finalDesc.struct_size = sizeof(finalDesc);
                    finalDesc.buffer_count = 2;
                    finalDesc.buffers[0] = bufP;
                    finalDesc.buffers[1] = bufOut;
                    finalDesc.group_count_x = 1;
                    finalDesc.group_count_y = 1;
                    finalDesc.group_count_z = 1;
                    finalDesc.push_constants_size = sizeof(finalPush);
                    std::memcpy(finalDesc.push_constants, &finalPush, sizeof(finalPush));
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = "dot_f32";
                    row.shape = "n=" + std::to_string(n) + ", g=" + std::to_string(groups);
                    row.gbytes = 2.0 * n * sizeof(float) / 1e9;
                    row.gflops = 2.0 * n / 1e9;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        hcsResult result = hcsDispatch(dotKernel, &dotDesc, nullptr);
                        if (result == HCS_SUCCESS) {
                            result = hcsDispatch(finalKernel, &finalDesc, nullptr);
                        }
                        return result;
                    });
                    if (row.timing.ok) {
                        double expected = 0.0;
                        for (uint32_t idx = 0; idx < n; ++idx) {
                            expected += static_cast<double>(a[idx]) * static_cast<double>(b[idx]);
                        }
                        std::vector<float> expectedOut(1, static_cast<float>(expected));
                        row.verified = verifyOutput(bufOut, expectedOut, 1e-2f, "dot_f32",
                                                    deviceName.c_str());
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(dotKernel);
                    hcsKernelDestroy(finalKernel);
                }
            }
            if (bufA) hcsBufferDestroy(bufA);
            if (bufB) hcsBufferDestroy(bufB);
            if (bufP) hcsBufferDestroy(bufP);
            if (bufOut) hcsBufferDestroy(bufOut);
        }

        /* gemm: C = alpha*A*B + beta*C, verified against a double-precision host reference. */
        {
            const uint32_t d = options.matSize;
            std::vector<float> a(static_cast<size_t>(d) * d), b(static_cast<size_t>(d) * d),
                c(static_cast<size_t>(d) * d), initial(static_cast<size_t>(d) * d);
            fill(a, 5);
            fill(b, 6);
            fill(initial, 7);
            c = initial;
            hcsBufferDesc descBuf{};
            descBuf.struct_size = sizeof(descBuf);
            descBuf.size = static_cast<uint64_t>(d) * d * sizeof(float);
            hcsBuffer bufA = nullptr, bufB = nullptr, bufC = nullptr;
            if (hcsBufferCreate(context, &descBuf, &bufA) == HCS_SUCCESS &&
                hcsBufferCreate(context, &descBuf, &bufB) == HCS_SUCCESS &&
                hcsBufferCreate(context, &descBuf, &bufC) == HCS_SUCCESS &&
                hcsBufferUpload(bufA, 0, a.data(), descBuf.size) == HCS_SUCCESS &&
                hcsBufferUpload(bufB, 0, b.data(), descBuf.size) == HCS_SUCCESS &&
                hcsBufferUpload(bufC, 0, c.data(), descBuf.size) == HCS_SUCCESS) {
                hcsKernel kernel = nullptr;
                if (hcsKernelCreate(context, "gemm_f32", &kernel) == HCS_SUCCESS) {
                    struct {
                        uint32_t m, n, k, pad;
                        float alpha, beta, pad0, pad1;
                    } push{d, d, d, 0, 2.0f, 0.0f, 0.0f, 0.0f};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = 3;
                    desc.buffers[0] = bufA;
                    desc.buffers[1] = bufB;
                    desc.buffers[2] = bufC;
                    desc.group_count_x = (d + 15) / 16;
                    desc.group_count_y = (d + 15) / 16;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = "gemm_f32";
                    row.shape = std::to_string(d) + "x" + std::to_string(d) + "x" +
                                std::to_string(d);
                    row.gbytes = (3.0 * static_cast<double>(d) * d) * sizeof(float) / 1e9;
                    row.gflops = 2.0 * d * d * d / 1e9;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        return hcsDispatch(kernel, &desc, nullptr);
                    });
                    if (row.timing.ok) {
                        std::vector<float> expected(static_cast<size_t>(d) * d, 0.0f);
                        for (uint32_t rowIdx = 0; rowIdx < d; ++rowIdx) {
                            for (uint32_t col = 0; col < d; ++col) {
                                double sum = 0.0;
                                for (uint32_t t = 0; t < d; ++t) {
                                    sum += static_cast<double>(
                                               a[static_cast<size_t>(rowIdx) * d + t]) *
                                           static_cast<double>(
                                               b[static_cast<size_t>(t) * d + col]);
                                }
                                const size_t index = static_cast<size_t>(rowIdx) * d + col;
                                /* beta=0 keeps repeated benchmark dispatches idempotent;
                                 * the non-zero beta path is covered by KC-19. */
                                expected[index] = static_cast<float>(2.0 * sum);
                            }
                        }
                        row.verified = verifyOutput(bufC, expected, 2e-3f, "gemm_f32",
                                                    deviceName.c_str());
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (bufA) hcsBufferDestroy(bufA);
            if (bufB) hcsBufferDestroy(bufB);
            if (bufC) hcsBufferDestroy(bufC);
        }

        /* fill and copy: verified device-side buffer primitives. */
        {
            const uint32_t n = options.vecElements;
            std::vector<float> x(n), expectedFill(n, 3.5f);
            fill(x, 11);
            hcsBufferDesc bd{};
            bd.struct_size = sizeof(bd);
            bd.size = static_cast<uint64_t>(n) * sizeof(float);
            hcsBuffer bufX = nullptr, bufOut = nullptr;
            if (hcsBufferCreate(context, &bd, &bufX) == HCS_SUCCESS &&
                hcsBufferCreate(context, &bd, &bufOut) == HCS_SUCCESS &&
                hcsBufferUpload(bufX, 0, x.data(), bd.size) == HCS_SUCCESS) {
                hcsKernel fillKernel = nullptr, copyKernel = nullptr;
                if (hcsKernelCreate(context, "fill_f32", &fillKernel) == HCS_SUCCESS &&
                    hcsKernelCreate(context, "copy_f32", &copyKernel) == HCS_SUCCESS) {
                    struct { uint32_t n; float value; uint32_t p0, p1; } fillPush{n, 3.5f, 0, 0};
                    struct { uint32_t n, p0, p1, p2; } copyPush{n, 0, 0, 0};
                    hcsDispatchDesc fillDesc{};
                    fillDesc.struct_size = sizeof(fillDesc);
                    fillDesc.buffer_count = 1;
                    fillDesc.buffers[0] = bufOut;
                    fillDesc.group_count_x = (n + 63) / 64;
                    fillDesc.group_count_y = 1;
                    fillDesc.group_count_z = 1;
                    fillDesc.push_constants_size = sizeof(fillPush);
                    std::memcpy(fillDesc.push_constants, &fillPush, sizeof(fillPush));
                    BenchRow fillRow;
                    fillRow.device = deviceName;
                    fillRow.backend = backendName;
                    fillRow.kernel = "fill_f32";
                    fillRow.shape = "n=" + std::to_string(n);
                    fillRow.gbytes = static_cast<double>(n) * sizeof(float) / 1e9;
                    fillRow.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        return hcsDispatch(fillKernel, &fillDesc, nullptr);
                    });
                    if (fillRow.timing.ok) {
                        fillRow.verified = verifyOutput(bufOut, expectedFill, 1e-3f, "fill_f32",
                                                        deviceName.c_str());
                    }
                    rows.push_back(fillRow);

                    hcsDispatchDesc copyDesc{};
                    copyDesc.struct_size = sizeof(copyDesc);
                    copyDesc.buffer_count = 2;
                    copyDesc.buffers[0] = bufX;
                    copyDesc.buffers[1] = bufOut;
                    copyDesc.group_count_x = (n + 63) / 64;
                    copyDesc.group_count_y = 1;
                    copyDesc.group_count_z = 1;
                    copyDesc.push_constants_size = sizeof(copyPush);
                    std::memcpy(copyDesc.push_constants, &copyPush, sizeof(copyPush));
                    BenchRow copyRow;
                    copyRow.device = deviceName;
                    copyRow.backend = backendName;
                    copyRow.kernel = "copy_f32";
                    copyRow.shape = "n=" + std::to_string(n);
                    copyRow.gbytes = 2.0 * n * sizeof(float) / 1e9;
                    copyRow.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        return hcsDispatch(copyKernel, &copyDesc, nullptr);
                    });
                    if (copyRow.timing.ok) {
                        copyRow.verified = verifyOutput(bufOut, x, 1e-3f, "copy_f32",
                                                        deviceName.c_str());
                    }
                    rows.push_back(copyRow);
                    hcsKernelDestroy(fillKernel);
                    hcsKernelDestroy(copyKernel);
                }
            }
            if (bufX) hcsBufferDestroy(bufX);
            if (bufOut) hcsBufferDestroy(bufOut);
        }

        /* vecsub / vecmul / vecdiv: verified elementwise binary operations. */
        {
            const uint32_t n = options.vecElements;
            const char* names[] = {"vecsub_f32", "vecmul_f32", "vecdiv_f32"};
            std::vector<float> a(n), b(n), expected(n);
            fill(a, 13);
            fill(b, 14);
            for (uint32_t idx = 0; idx < n; ++idx) {
                b[idx] = b[idx] == 0.0f ? 1.0f : b[idx];
            }
            hcsBufferDesc bd{};
            bd.struct_size = sizeof(bd);
            bd.size = static_cast<uint64_t>(n) * sizeof(float);
            hcsBuffer bufA = nullptr, bufB = nullptr, bufC = nullptr;
            if (hcsBufferCreate(context, &bd, &bufA) == HCS_SUCCESS &&
                hcsBufferCreate(context, &bd, &bufB) == HCS_SUCCESS &&
                hcsBufferCreate(context, &bd, &bufC) == HCS_SUCCESS &&
                hcsBufferUpload(bufA, 0, a.data(), bd.size) == HCS_SUCCESS &&
                hcsBufferUpload(bufB, 0, b.data(), bd.size) == HCS_SUCCESS) {
                for (uint32_t op = 0; op < 3; ++op) {
                    hcsKernel kernel = nullptr;
                    if (hcsKernelCreate(context, names[op], &kernel) != HCS_SUCCESS) continue;
                    struct { uint32_t n, p0, p1, p2; } push{n, 0, 0, 0};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = 3;
                    desc.buffers[0] = bufA;
                    desc.buffers[1] = bufB;
                    desc.buffers[2] = bufC;
                    desc.group_count_x = (n + 63) / 64;
                    desc.group_count_y = 1;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    for (uint32_t idx = 0; idx < n; ++idx) {
                        expected[idx] = op == 0 ? a[idx] - b[idx] : op == 1 ? a[idx] * b[idx] : a[idx] / b[idx];
                    }
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = names[op];
                    row.shape = "n=" + std::to_string(n);
                    row.gbytes = 3.0 * n * sizeof(float) / 1e9;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        return hcsDispatch(kernel, &desc, nullptr);
                    });
                    if (row.timing.ok) {
                        row.verified = verifyOutput(bufC, expected, 1e-3f, names[op],
                                                    deviceName.c_str());
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (bufA) hcsBufferDestroy(bufA);
            if (bufB) hcsBufferDestroy(bufB);
            if (bufC) hcsBufferDestroy(bufC);
        }

        /* clamp: verified elementwise bound operation. */
        {
            const uint32_t n = options.vecElements;
            std::vector<float> x(n), expected(n);
            fill(x, 12);
            for (uint32_t idx = 0; idx < n; ++idx) expected[idx] = std::max(-0.25f, std::min(0.25f, x[idx]));
            hcsBufferDesc bd{};
            bd.struct_size = sizeof(bd);
            bd.size = static_cast<uint64_t>(n) * sizeof(float);
            hcsBuffer bufX = nullptr, bufOut = nullptr;
            if (hcsBufferCreate(context, &bd, &bufX) == HCS_SUCCESS &&
                hcsBufferCreate(context, &bd, &bufOut) == HCS_SUCCESS &&
                hcsBufferUpload(bufX, 0, x.data(), bd.size) == HCS_SUCCESS) {
                hcsKernel kernel = nullptr;
                if (hcsKernelCreate(context, "clamp_f32", &kernel) == HCS_SUCCESS) {
                    struct { uint32_t n; float lo, hi; uint32_t pad; } push{n, -0.25f, 0.25f, 0};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = 2;
                    desc.buffers[0] = bufX;
                    desc.buffers[1] = bufOut;
                    desc.group_count_x = (n + 63) / 64;
                    desc.group_count_y = 1;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = "clamp_f32";
                    row.shape = "n=" + std::to_string(n);
                    row.gbytes = 2.0 * n * sizeof(float) / 1e9;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        return hcsDispatch(kernel, &desc, nullptr);
                    });
                    if (row.timing.ok) {
                        row.verified = verifyOutput(bufOut, expected, 1e-3f, "clamp_f32",
                                                    deviceName.c_str());
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (bufX) hcsBufferDestroy(bufX);
            if (bufOut) hcsBufferDestroy(bufOut);
        }

        /* matadd / matsub / matscale: verified row-major matrix primitives. */
        {
            const uint32_t d = options.matSize;
            const uint32_t elemCount = d * d;
            const char* names[] = {"matadd_f32", "matsub_f32", "matscale_f32"};
            std::vector<float> a(elemCount), b(elemCount), expected(elemCount);
            fill(a, 15);
            fill(b, 16);
            hcsBufferDesc bd{};
            bd.struct_size = sizeof(bd);
            bd.size = static_cast<uint64_t>(elemCount) * sizeof(float);
            hcsBuffer bufA = nullptr, bufB = nullptr, bufC = nullptr;
            if (hcsBufferCreate(context, &bd, &bufA) == HCS_SUCCESS &&
                hcsBufferCreate(context, &bd, &bufB) == HCS_SUCCESS &&
                hcsBufferCreate(context, &bd, &bufC) == HCS_SUCCESS &&
                hcsBufferUpload(bufA, 0, a.data(), bd.size) == HCS_SUCCESS &&
                hcsBufferUpload(bufB, 0, b.data(), bd.size) == HCS_SUCCESS) {
                for (uint32_t op = 0; op < 3; ++op) {
                    hcsKernel kernel = nullptr;
                    if (hcsKernelCreate(context, names[op], &kernel) != HCS_SUCCESS) continue;
                    struct { uint32_t rows, cols; uint32_t pad0; float alpha; } push{d, d, 0, 2.0f};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = op == 2 ? 2 : 3;
                    desc.buffers[0] = bufA;
                    desc.buffers[1] = op == 2 ? bufC : bufB;
                    desc.buffers[2] = op == 2 ? nullptr : bufC;
                    desc.group_count_x = (d + 15) / 16;
                    desc.group_count_y = (d + 15) / 16;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    for (uint32_t idx = 0; idx < elemCount; ++idx) {
                        expected[idx] = op == 0 ? a[idx] + b[idx] : op == 1 ? a[idx] - b[idx] : 2.0f * a[idx];
                    }
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = names[op];
                    row.shape = std::to_string(d) + "x" + std::to_string(d);
                    row.gbytes = static_cast<double>(elemCount) * sizeof(float) * (op == 2 ? 2 : 3) / 1e9;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        return hcsDispatch(kernel, &desc, nullptr);
                    });
                    if (row.timing.ok) {
                        row.verified = verifyOutput(bufC, expected, 1e-3f, names[op],
                                                    deviceName.c_str());
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (bufA) hcsBufferDestroy(bufA);
            if (bufB) hcsBufferDestroy(bufB);
            if (bufC) hcsBufferDestroy(bufC);
        }

        /* scan: exclusive chunked prefix sum; the shader now handles chunks
         * larger than one workgroup by iterating over 256-element blocks. */
        {
            const uint32_t n = options.vecElements;
            const uint32_t groups = 256;
            std::vector<float> x(n);
            fill(x, 7);
            hcsBufferDesc inDesc{};
            inDesc.struct_size = sizeof(inDesc);
            inDesc.size = static_cast<uint64_t>(n) * sizeof(float);
            hcsBufferDesc outDesc = inDesc;
            hcsBuffer in = nullptr, out = nullptr;
            if (hcsBufferCreate(context, &inDesc, &in) == HCS_SUCCESS &&
                hcsBufferCreate(context, &outDesc, &out) == HCS_SUCCESS &&
                hcsBufferUpload(in, 0, x.data(), inDesc.size) == HCS_SUCCESS) {
                hcsKernel kernel = nullptr;
                if (hcsKernelCreate(context, "scan_f32", &kernel) == HCS_SUCCESS) {
                    struct {
                        uint32_t n;
                        uint32_t groups;
                        uint32_t p0, p1;
                    } push{n, groups, 0, 0};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = 2;
                    desc.buffers[0] = in;
                    desc.buffers[1] = out;
                    desc.group_count_x = groups;
                    desc.group_count_y = 1;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = "scan_f32";
                    row.shape = "n=" + std::to_string(n) + ", g=" + std::to_string(groups);
                    row.gbytes = 2.0 * n * sizeof(float) / 1e9;
                    row.gflops = n / 1e9;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        return hcsDispatch(kernel, &desc, nullptr);
                    });
                    if (row.timing.ok) {
                        const uint64_t chunk = (static_cast<uint64_t>(n) + groups - 1) / groups;
                        std::vector<float> expected(n, 0.0f);
                        for (uint32_t g = 0; g < groups; ++g) {
                            const uint64_t first = static_cast<uint64_t>(g) * chunk;
                            const uint64_t last = std::min<uint64_t>(n, first + chunk);
                            double prefix = 0.0;
                            for (uint64_t idx = first; idx < last; ++idx) {
                                expected[idx] = static_cast<float>(prefix);
                                prefix += static_cast<double>(x[idx]);
                            }
                        }
                        row.verified = verifyOutput(out, expected, 5e-4f, "scan_f32",
                                                    deviceName.c_str());
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (in) hcsBufferDestroy(in);
            if (out) hcsBufferDestroy(out);
        }

        /* transpose: 16x16 tiled row-major transpose */
        {
            const uint32_t d = options.matSize;
            const uint64_t elements = static_cast<uint64_t>(d) * d;
            std::vector<float> a(static_cast<size_t>(elements));
            fill(a, 8);
            hcsBufferDesc bd{};
            bd.struct_size = sizeof(bd);
            bd.size = elements * sizeof(float);
            hcsBuffer in = nullptr, out = nullptr;
            if (hcsBufferCreate(context, &bd, &in) == HCS_SUCCESS &&
                hcsBufferCreate(context, &bd, &out) == HCS_SUCCESS &&
                hcsBufferUpload(in, 0, a.data(), bd.size) == HCS_SUCCESS) {
                hcsKernel kernel = nullptr;
                if (hcsKernelCreate(context, "transpose_f32", &kernel) == HCS_SUCCESS) {
                    struct {
                        uint32_t rows;
                        uint32_t cols;
                        uint32_t p0, p1;
                    } push{d, d, 0, 0};
                    hcsDispatchDesc desc{};
                    desc.struct_size = sizeof(desc);
                    desc.buffer_count = 2;
                    desc.buffers[0] = in;
                    desc.buffers[1] = out;
                    desc.group_count_x = (d + 15) / 16;
                    desc.group_count_y = (d + 15) / 16;
                    desc.group_count_z = 1;
                    desc.push_constants_size = sizeof(push);
                    std::memcpy(desc.push_constants, &push, sizeof(push));
                    BenchRow row;
                    row.device = deviceName;
                    row.backend = backendName;
                    row.kernel = "transpose_f32";
                    row.shape = std::to_string(d) + "x" + std::to_string(d);
                    row.gbytes = 2.0 * static_cast<double>(elements) * sizeof(float) / 1e9;
                    row.gflops = 0.0;
                    row.timing = measure(context, options.gpuTime, options.warmup, options.reps, [&]() {
                        return hcsDispatch(kernel, &desc, nullptr);
                    });
                    if (row.timing.ok) {
                        std::vector<float> expected(static_cast<size_t>(elements), 0.0f);
                        for (uint32_t r = 0; r < d; ++r) {
                            for (uint32_t c = 0; c < d; ++c) {
                                expected[static_cast<size_t>(c) * d + r] =
                                    a[static_cast<size_t>(r) * d + c];
                            }
                        }
                        row.verified = verifyOutput(out, expected, 1e-5f, "transpose_f32",
                                                    deviceName.c_str());
                    }
                    rows.push_back(row);
                    hcsKernelDestroy(kernel);
                }
            }
            if (in) hcsBufferDestroy(in);
            if (out) hcsBufferDestroy(out);
        }

        for (const auto& row : rows) {
            printRow(row, options.json, firstJson);
            firstJson = false;
        }
        if (!options.json) {
            std::printf("\n");
        }
        hcsDestroyContext(context);
    }

    if (options.json) {
        std::printf("]\n");
    } else {
        std::printf("Done. Report generated from real dispatches on the devices above.\n");
    }
    hcsShutdown();
    return 0;
}
