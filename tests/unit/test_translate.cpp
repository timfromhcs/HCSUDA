#include "test_framework.h"

#include "ir/hcsir.h"
#include "translation/cuda_source/translator.h"

#include <algorithm>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string fixture()
{
    std::ifstream file(std::string(HCS_TEST_SOURCE_DIR) + "/tests/fixtures/cuda/vecadd.cu",
                       std::ios::binary);
    std::ostringstream stream;
    stream << file.rdbuf();
    return stream.str();
}

std::string lastMessage()
{
    hcsErrorInfo info{};
    info.struct_size = sizeof(info);
    hcsGetLastError(&info);
    return info.message;
}

} // namespace

HCS_TEST(translate_vecadd_subset_produces_runnable_hcsir)
{
    const std::string source = fixture();
    std::string hcsir;
    std::string report;
    HCS_REQUIRE_OK(hcs::cudatranslate::translate(source.data(), source.size(), &hcsir, &report));
    CHECK_MSG(hcsir.find("kernel vec_add_f32") != std::string::npos, hcsir);
    CHECK_MSG(hcsir.find("buffer 0 a : f32") != std::string::npos, hcsir);
    CHECK_MSG(hcsir.find("sum = add va, vb") != std::string::npos, hcsir);
    CHECK_MSG(report.find("\"translated\":1") != std::string::npos, report);

    hcs::ir::Module module;
    HCS_REQUIRE_OK(hcs::ir::compile(hcsir.data(), hcsir.size(), &module));

    const uint32_t n = 1001;
    std::vector<float> a(n), b(n), c(n, 0.0f);
    for (uint32_t i = 0; i < n; ++i) {
        a[i] = static_cast<float>(i % 17) * 0.25f;
        b[i] = static_cast<float>(i % 13) * 0.5f;
    }
    hcs::ir::RunArgs args;
    args.bufferCount = 3;
    args.buffers[0] = a.data();
    args.sizes[0] = n * sizeof(float);
    args.buffers[1] = b.data();
    args.sizes[1] = n * sizeof(float);
    args.buffers[2] = c.data();
    args.sizes[2] = n * sizeof(float);
    args.paramCount = 1;
    args.params[0] = 1.0;
    HCS_REQUIRE_OK(hcs::ir::run(module, args, n));
    for (uint32_t i = 0; i < n; ++i) {
        CHECK_NEAR(c[i], static_cast<double>(a[i]) + static_cast<double>(b[i]), 1e-5);
    }
}

HCS_TEST(translate_fma_variant_uses_fma_opcode)
{
    const char* source = R"(
__global__ void scaled(float* a, float* b, float* c, float alpha, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) { c[i] = alpha * b[i] + a[i]; }
}
)";
    std::string hcsir;
    HCS_REQUIRE_OK(hcs::cudatranslate::translate(source, std::strlen(source), &hcsir, nullptr));
    CHECK_MSG(hcsir.find("kernel scaled") != std::string::npos, hcsir);
    CHECK_MSG(hcsir.find("sum = fma alpha, vb, va") != std::string::npos, hcsir);
}

HCS_TEST(translate_elementwise_shapes_match_cpu_reference)
{
    const char* index = "int i = blockIdx.x * blockDim.x + threadIdx.x;";
    const std::string sources[] = {
        std::string("__global__ void vec_sub(float* a, float* b, float* c, int n) { ") +
            index + " if (i < n) { c[i] = a[i] - b[i]; } }",
        std::string("__global__ void vec_mul(float* a, float* b, float* c, int n) { ") +
            index + " if (i < n) { c[i] = a[i] * b[i]; } }",
        std::string("__global__ void vec_scale(float* a, float* c, float alpha, int n) { ") +
            index + " if (i < n) { c[i] = alpha * a[i]; } }",
        std::string("__global__ void vec_fma(float* a, float* b, float* c, float alpha, int n) { ") +
            index + " if (i < n) { c[i] = alpha * b[i] + a[i]; } }",
        std::string("__global__ void vec_axpby(float* a, float* b, float* c, float alpha, "
                    "float beta, int n) { ") +
            index + " if (i < n) { c[i] = alpha * a[i] + beta * b[i]; } }",
        std::string("__global__ void vec_div(float* a, float* b, float* c, int n) { ") +
            index + " if (i < n) { c[i] = a[i] / b[i]; } }",
    };
    const char* operations[] = {"vecsub", "vecmul", "vecscale", "fma", "axpby", "vecdiv"};
    const char* opcodes[] = {"sum = sub va, vb", "sum = mul va, vb", "sum = mul alpha, va",
                             "sum = fma alpha, vb, va", "sum = add ta, tb", "sum = div va, vb"};
    const uint32_t bufferCounts[] = {3, 3, 2, 3, 3, 3};

    const uint32_t n = 257;
    std::vector<float> a(n), b(n), out(n, 0.0f);
    for (uint32_t i = 0; i < n; ++i) {
        a[i] = static_cast<float>(i % 11) * 0.25f;
        b[i] = 1.0f + static_cast<float>(i % 7) * 0.5f; /* keep vecdiv denominators nonzero */
    }
    for (uint32_t shape = 0; shape < 6; ++shape) {
        const std::string& source = sources[shape];
        std::string hcsir;
        std::string report;
        HCS_REQUIRE_OK(hcs::cudatranslate::translate(source.data(), source.size(), &hcsir, &report));
        CHECK_MSG(hcsir.find(opcodes[shape]) != std::string::npos, hcsir);
        CHECK_MSG(report.find(std::string("\"operation\":\"") + operations[shape] + "\"") !=
                      std::string::npos,
                  report);

        hcs::ir::Module module;
        HCS_REQUIRE_OK(hcs::ir::compile(hcsir.data(), hcsir.size(), &module));
        std::fill(out.begin(), out.end(), 0.0f);
        hcs::ir::RunArgs args{};
        args.bufferCount = bufferCounts[shape];
        args.buffers[0] = a.data();
        args.sizes[0] = n * sizeof(float);
        if (bufferCounts[shape] == 3) {
            args.buffers[1] = b.data();
            args.sizes[1] = n * sizeof(float);
            args.buffers[2] = out.data();
            args.sizes[2] = n * sizeof(float);
            args.paramCount = shape == 4 ? 2 : (shape == 3 ? 1 : 0);
        } else {
            args.buffers[1] = out.data();
            args.sizes[1] = n * sizeof(float);
            args.paramCount = 1;
        }
        args.params[0] = 2.0;
        if (shape == 4) args.params[1] = 3.0;
        HCS_REQUIRE_OK(hcs::ir::run(module, args, n));
        for (uint32_t i = 0; i < n; ++i) {
            const float expected = shape == 0   ? a[i] - b[i]
                                   : shape == 1 ? a[i] * b[i]
                                   : shape == 2 ? 2.0f * a[i]
                                   : shape == 3 ? 2.0f * b[i] + a[i]
                                   : shape == 4 ? 2.0f * a[i] + 3.0f * b[i]
                                                : a[i] / b[i];
            CHECK_NEAR(out[i], static_cast<double>(expected), 1e-5);
        }
    }
}

HCS_TEST(translate_scalar_broadcast_shapes)
{
    const char* index = "int i = blockIdx.x * blockDim.x + threadIdx.x;";
    const std::string sources[] = {
        std::string("__global__ void sadd(float* a, float* c, float alpha, int n) { ") + index +
            " if (i < n) { c[i] = a[i] + alpha; } }",
        std::string("__global__ void sadd_rev(float* a, float* c, float alpha, int n) { ") + index +
            " if (i < n) { c[i] = alpha + a[i]; } }",
        std::string("__global__ void ssub(float* a, float* c, float alpha, int n) { ") + index +
            " if (i < n) { c[i] = a[i] - alpha; } }",
        std::string("__global__ void smul(float* a, float* c, float alpha, int n) { ") + index +
            " if (i < n) { c[i] = a[i] * alpha; } }",
        std::string("__global__ void sdiv(float* a, float* c, float alpha, int n) { ") + index +
            " if (i < n) { c[i] = a[i] / alpha; } }",
    };
    const char* operations[] = {"vecadd_scalar", "vecadd_scalar", "vecsub_scalar",
                                "vecmul_scalar", "vecdiv_scalar"};
    const char* opcodes[] = {"sum = add va, alpha", "sum = add va, alpha", "sum = sub va, alpha",
                             "sum = mul va, alpha", "sum = div va, alpha"};
    const uint32_t n = 257;
    std::vector<float> a(n), c(n, 0.0f);
    for (uint32_t i = 0; i < n; ++i) a[i] = static_cast<float>(i % 9) * 0.25f;
    for (uint32_t shape = 0; shape < 5; ++shape) {
        std::string hcsir;
        std::string report;
        HCS_REQUIRE_OK(hcs::cudatranslate::translate(sources[shape].data(), sources[shape].size(),
                                                    &hcsir, &report));
        CHECK_MSG(hcsir.find(opcodes[shape]) != std::string::npos, hcsir);
        CHECK_MSG(report.find(std::string("\"operation\":\"") + operations[shape] + "\"") !=
                      std::string::npos,
                  report);
        hcs::ir::Module module;
        HCS_REQUIRE_OK(hcs::ir::compile(hcsir.data(), hcsir.size(), &module));
        std::fill(c.begin(), c.end(), 0.0f);
        hcs::ir::RunArgs args{};
        args.bufferCount = 2;
        args.buffers[0] = a.data();
        args.sizes[0] = n * sizeof(float);
        args.buffers[1] = c.data();
        args.sizes[1] = n * sizeof(float);
        args.paramCount = 1;
        args.params[0] = 2.0;
        HCS_REQUIRE_OK(hcs::ir::run(module, args, n));
        for (uint32_t i = 0; i < n; ++i) {
            const float expected = shape <= 1 ? a[i] + 2.0f
                                   : shape == 2 ? a[i] - 2.0f
                                   : shape == 3 ? a[i] * 2.0f
                                                : a[i] / 2.0f;
            CHECK_NEAR(c[i], static_cast<double>(expected), 1e-5);
        }
    }
}

/* The 2-D flattener must derive rows/cols from the index expression and bounds guard, not
 * from the position of integer parameters in the signature. */
HCS_TEST(translate_row_major_2d_reordered_int_parameters)
{
    const char* source = R"(
__global__ void mat_add2d_reordered(float* a, float* b, float* c, int cols, int rows) {
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;
    if (row < rows && col < cols) {
        int i = row * cols + col;
        c[i] = a[i] + b[i];
    }
}
)";
    std::string hcsir;
    std::string report;
    HCS_REQUIRE_OK(hcs::cudatranslate::translate(source, std::strlen(source), &hcsir, &report));
    CHECK_MSG(hcsir.find("kernel mat_add2d_reordered") != std::string::npos, hcsir);
    CHECK_MSG(report.find("\"index_model\":\"2d_row_major\"") != std::string::npos, report);

    const char* scalar = R"(
__global__ void mat_add2d_scalar(float* a, float* c, int cols, int rows, float alpha) {
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;
    if (col < cols && row < rows) {
        int i = row * cols + col;
        c[i] = a[i] + alpha;
    }
}
)";
    HCS_REQUIRE_OK(hcs::cudatranslate::translate(scalar, std::strlen(scalar), &hcsir, &report));
    CHECK_MSG(hcsir.find("sum = add va, alpha") != std::string::npos, hcsir);
}

HCS_TEST(translate_row_major_2d_kernel_flattens_index)
{
    const char* source = R"(
__global__ void mat_add2d(float* a, float* b, float* c, int rows, int cols) {
    int row = blockIdx.y * blockDim.y + threadIdx.y;
    int col = blockIdx.x * blockDim.x + threadIdx.x;
    if (row < rows && col < cols) {
        int i = row * cols + col;
        c[i] = a[i] + b[i];
    }
}
)";
    std::string hcsir;
    std::string report;
    HCS_REQUIRE_OK(hcs::cudatranslate::translate(source, std::strlen(source), &hcsir, &report));
    CHECK_MSG(hcsir.find("kernel mat_add2d") != std::string::npos, hcsir);
    CHECK_MSG(hcsir.find("i = invocation") != std::string::npos, hcsir);
    CHECK_MSG(hcsir.find("sum = add va, vb") != std::string::npos, hcsir);
    CHECK_MSG(report.find("\"index_model\":\"2d_row_major\"") != std::string::npos, report);

    hcs::ir::Module module;
    HCS_REQUIRE_OK(hcs::ir::compile(hcsir.data(), hcsir.size(), &module));
    const uint32_t rows = 7, cols = 5;
    const uint32_t n = rows * cols;
    std::vector<float> a(n), b(n), c(n, 0.0f);
    for (uint32_t i = 0; i < n; ++i) {
        a[i] = static_cast<float>(i % 9) * 0.25f;
        b[i] = static_cast<float>(i % 4) * 0.5f;
    }
    hcs::ir::RunArgs args{};
    args.bufferCount = 3;
    args.buffers[0] = a.data();
    args.sizes[0] = n * sizeof(float);
    args.buffers[1] = b.data();
    args.sizes[1] = n * sizeof(float);
    args.buffers[2] = c.data();
    args.sizes[2] = n * sizeof(float);
    HCS_REQUIRE_OK(hcs::ir::run(module, args, n));
    for (uint32_t i = 0; i < n; ++i) {
        CHECK_NEAR(c[i], static_cast<double>(a[i] + b[i]), 1e-5);
    }
}

HCS_TEST(translate_fails_closed_on_unsupported_constructs)
{
    const char* atomic = R"(
__global__ void bad(float* a, float* b, float* c, float alpha, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    c[i] = a[i] + b[i];
    atomicAdd(&c[0], 1.0f);
}
)";
    std::string hcsir;
    CHECK_EQ(hcs::cudatranslate::translate(atomic, std::strlen(atomic), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK_MSG(lastMessage().find("atomic") != std::string::npos, lastMessage());
    CHECK(hcsir.empty());

    const char* noGlobal = "int main() { return 0; }\n";
    CHECK_EQ(hcs::cudatranslate::translate(noGlobal, std::strlen(noGlobal), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK_EQ(hcs::cudatranslate::translate(nullptr, 0, &hcsir, nullptr), HCS_E_INVALID_ARGUMENT);
}

HCS_TEST(translate_min_max_shapes_match_cpu_reference)
{
    const char* index = "int i = blockIdx.x * blockDim.x + threadIdx.x;";
    const std::string sources[] = {
        std::string("__global__ void vec_min(float* a, float* b, float* c, int n) { ") + index +
            " if (i < n) { c[i] = min(a[i], b[i]); } }",
        std::string("__global__ void vec_max(float* a, float* b, float* c, int n) { ") + index +
            " if (i < n) { c[i] = max(a[i], b[i]); } }",
    };
    const char* opcodes[] = {"sum = min va, vb", "sum = max va, vb"};
    const char* operations[] = {"vecmin", "vecmax"};
    const uint32_t n = 257;
    std::vector<float> a(n), b(n), out(n, 0.0f);
    for (uint32_t i = 0; i < n; ++i) {
        a[i] = static_cast<float>(i % 11) * 0.25f - 1.0f;
        b[i] = static_cast<float>(i % 7) * 0.5f - 1.5f;
    }
    for (uint32_t shape = 0; shape < 2; ++shape) {
        const std::string& source = sources[shape];
        std::string hcsir;
        std::string report;
        HCS_REQUIRE_OK(hcs::cudatranslate::translate(source.data(), source.size(), &hcsir, &report));
        CHECK_MSG(hcsir.find(opcodes[shape]) != std::string::npos, hcsir);
        CHECK_MSG(report.find(std::string("\"operation\":\"") + operations[shape] + "\"") !=
                      std::string::npos,
                  report);

        hcs::ir::Module module;
        HCS_REQUIRE_OK(hcs::ir::compile(hcsir.data(), hcsir.size(), &module));
        std::fill(out.begin(), out.end(), 0.0f);
        hcs::ir::RunArgs args{};
        args.bufferCount = 3;
        args.buffers[0] = a.data();
        args.sizes[0] = n * sizeof(float);
        args.buffers[1] = b.data();
        args.sizes[1] = n * sizeof(float);
        args.buffers[2] = out.data();
        args.sizes[2] = n * sizeof(float);
        HCS_REQUIRE_OK(hcs::ir::run(module, args, n));
        for (uint32_t i = 0; i < n; ++i) {
            const float expected = shape == 0 ? std::min(a[i], b[i]) : std::max(a[i], b[i]);
            CHECK_NEAR(out[i], static_cast<double>(expected), 1e-6);
        }
    }
}
/* The lowering does not translate conditions (docs/api/hcsport.md), so a guard that changes
 * behaviour must fail closed. Previously `if (i <= n)` and even `if (0) { ... }` were silently
 * dropped and produced an unconditional kernel that computed what the source never runs. */
HCS_TEST(translate_rejects_semantic_changing_guards)
{
    const char* index = "int i = blockIdx.x * blockDim.x + threadIdx.x;";
    const std::string rejected[] = {
        std::string("__global__ void k(float* a, float* b, float* c, int n) { ") + index +
            " if (i <= n) { c[i] = a[i] + b[i]; } }",
        std::string("__global__ void k(float* a, float* b, float* c, int n) { ") + index +
            " if (0) { c[i] = a[i] + b[i]; } }",
        std::string("__global__ void k(float* a, float* b, float* c, int flag, int n) { ") + index +
            " if (flag) { c[i] = a[i] + b[i]; } }",
    };
    for (const auto& source : rejected) {
        std::string hcsir;
        CHECK_EQ(hcs::cudatranslate::translate(source.data(), source.size(), &hcsir, nullptr),
                 HCS_E_TRANSLATION_UNSUPPORTED);
        CHECK(hcsir.empty());
    }

    /* The documented `i < n` guard and the guard-free form keep working. */
    const std::string accepted[] = {
        std::string("__global__ void k(float* a, float* b, float* c, int n) { ") + index +
            " if (i < n) { c[i] = a[i] + b[i]; } }",
        std::string("__global__ void k(float* a, float* b, float* c, int n) { ") + index +
            " c[i] = a[i] + b[i]; }",
    };
    for (const auto& source : accepted) {
        std::string hcsir;
        HCS_REQUIRE_OK(hcs::cudatranslate::translate(source.data(), source.size(), &hcsir, nullptr));
        CHECK_MSG(hcsir.find(" = add ") != std::string::npos, hcsir);
    }
}

/* Positive conformance for the stricter body checks: an unguarded, fully canonical
 * kernel must still translate and match the CPU reference. */
HCS_TEST(translate_unguarded_kernel_still_matches_reference)
{
    const char* source = R"(
__global__ void vec_add_plain(float* a, float* b, float* c, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    c[i] = a[i] + b[i];
}
)";
    std::string hcsir;
    std::string report;
    HCS_REQUIRE_OK(hcs::cudatranslate::translate(source, std::strlen(source), &hcsir, &report));
    CHECK_MSG(hcsir.find("sum = add va, vb") != std::string::npos, hcsir);

    hcs::ir::Module module;
    HCS_REQUIRE_OK(hcs::ir::compile(hcsir.data(), hcsir.size(), &module));
    const uint32_t n = 129;
    std::vector<float> a(n), b(n), c(n, 0.0f);
    for (uint32_t i = 0; i < n; ++i) {
        a[i] = static_cast<float>(i % 7) * 0.5f;
        b[i] = static_cast<float>(i % 5) * 0.25f;
    }
    hcs::ir::RunArgs args{};
    args.bufferCount = 3;
    args.buffers[0] = a.data();
    args.sizes[0] = n * sizeof(float);
    args.buffers[1] = b.data();
    args.sizes[1] = n * sizeof(float);
    args.buffers[2] = c.data();
    args.sizes[2] = n * sizeof(float);
    HCS_REQUIRE_OK(hcs::ir::run(module, args, n));
    for (uint32_t i = 0; i < n; ++i) {
        CHECK_NEAR(c[i], static_cast<double>(a[i] + b[i]), 1e-6);
    }
}

/* Duplicate parameter names used to emit two HCSIR buffers with the same identifier. */
HCS_TEST(translate_rejects_duplicate_parameter_names)
{
    const char* source = R"(
__global__ void dup(float* a, float* a, float* c, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) { c[i] = a[i] + a[i]; }
}
)";
    std::string hcsir;
    CHECK_EQ(hcs::cudatranslate::translate(source, std::strlen(source), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK_MSG(lastMessage().find("duplicate parameter name") != std::string::npos, lastMessage());
    CHECK(hcsir.empty());
}

/* A second statement after the supported assignment was silently dropped. */
HCS_TEST(translate_rejects_extra_buffer_write)
{
    const char* source = R"(
__global__ void extra(float* a, float* b, float* c, float* d, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) {
        c[i] = a[i] + b[i];
        d[i] = a[i] * b[i];
    }
}
)";
    std::string hcsir;
    CHECK_EQ(hcs::cudatranslate::translate(source, std::strlen(source), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK_MSG(lastMessage().find("exactly one buffer write") != std::string::npos, lastMessage());
    CHECK(hcsir.empty());
}

/* An extra local statement is not part of the documented subset either. */
HCS_TEST(translate_rejects_extra_local_statement)
{
    const char* source = R"(
__global__ void extra_local(float* a, float* b, float* c, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    float t = a[i] * b[i];
    if (i < n) { c[i] = a[i] + b[i]; }
}
)";
    std::string hcsir;
    CHECK_EQ(hcs::cudatranslate::translate(source, std::strlen(source), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK_MSG(lastMessage().find("extra statements") != std::string::npos, lastMessage());
    CHECK(hcsir.empty());
}

HCS_TEST(translate_rejects_compound_or_spoofed_guards_and_bad_2d)
{
    const char* index = "int i = blockIdx.x * blockDim.x + threadIdx.x;";
    const std::string rejected[] = {
        std::string("__global__ void k(float* a, float* b, float* c, int n) { ") + index +
            " if (i < n && false) { c[i] = a[i] + b[i]; } }",
        std::string("__global__ void k(float* a, float* b, float* c, int n) { ") + index +
            " if (0 < n) { c[i] = a[i] + b[i]; } }",
        "__global__ void k2d(float* a, float* b, float* c, int rows, int cols) { "
        "int row = blockIdx.y * blockDim.y + threadIdx.y; "
        "int col = blockIdx.x * blockDim.x + threadIdx.x; "
        "int i = row * cols + col; "
        "if (row < rows && col < cols || true) { c[i] = a[i] + b[i]; } }",
        "__global__ void k2d_bad(float* a, float* b, float* c, int rows, int cols) { "
        "int row = blockIdx.y * blockDim.y + threadIdx.y; "
        "int col = blockIdx.x * blockDim.x + threadIdx.x; "
        "int i = col * rows + row; "
        "if (row < rows && col < cols) { c[i] = a[i] + b[i]; } }",
    };
    for (const auto& source : rejected) {
        std::string hcsir;
        CHECK_EQ(hcs::cudatranslate::translate(source.data(), source.size(), &hcsir, nullptr),
                 HCS_E_TRANSLATION_UNSUPPORTED);
        CHECK(hcsir.empty());
    }
}

HCS_TEST(translate_rejects_warp_intrinsics_and_cublas_calls)
{
    const std::string unsupported[] = {
        "__global__ void warp_k(float* a, int n) { int i = blockIdx.x * blockDim.x + threadIdx.x; "
        "float v = __shfl_sync(0xffffffff, a[i], 0); a[i] = v; }",
        "__global__ void coop_k(float* a) { __syncthreads(); a[0] = 1.0f; }",
        "void host_cublas() { cublasHandle_t h; cublasCreate(&h); }",
    };
    for (const auto& source : unsupported) {
        std::string hcsir;
        CHECK_EQ(hcs::cudatranslate::translate(source.data(), source.size(), &hcsir, nullptr),
                 HCS_E_TRANSLATION_UNSUPPORTED);
        CHECK(hcsir.empty());
    }
}

HCS_TEST(translate_rejects_unsupported_source_outside_kernel)
{
    const std::string kernel =
        "__global__ void helper_k(float* a, float* c, float alpha, int n) { "
        "int i = blockIdx.x * blockDim.x + threadIdx.x; "
        "if (i < n) { c[i] = alpha * a[i]; } }";
    std::string validHcsir;
    CHECK_EQ(hcs::cudatranslate::translate(kernel.data(), kernel.size(), &validHcsir, nullptr),
             HCS_SUCCESS);
    CHECK(!validHcsir.empty());
    const std::string unsupported[] = {
        std::string("__device__ float helper(float x) { return x + 1.0f; }\n") + kernel,
        std::string("template <typename T> T id(T x) { return x; }\n") + kernel,
    };
    for (const auto& source : unsupported) {
        std::string hcsir;
        CHECK_MSG(hcs::cudatranslate::translate(source.data(), source.size(), &hcsir, nullptr) ==
                      HCS_E_TRANSLATION_UNSUPPORTED,
                  source);
        CHECK(hcsir.empty());
    }
}
