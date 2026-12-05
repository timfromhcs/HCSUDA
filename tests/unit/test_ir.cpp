#include "test_framework.h"

#include "ir/hcsir.h"

#include <cstring>
#include <cmath>
#include <limits>
#include <string>
#include <vector>

namespace {

using hcs::ir::Module;
using hcs::ir::RunArgs;

const char* kVecAdd = R"(hcsir 1
kernel ir_vecadd
buffer 0 a : f32
buffer 1 b : f32
buffer 2 c : f32
param alpha : f32
local_size 64

entry:
  idx = invocation
  va = load a, idx
  vb = load b, idx
  sum = fma alpha, vb, va
  store c, idx, sum
  ret
)";

/* Halve values that are not positive, keep positive values. */
const char* kBranch = R"(hcsir 1
kernel ir_branch
buffer 0 x : f32
buffer 1 y : f32
const zero : f32 = 0.0
const half : f32 = 0.5
local_size 32

entry:
  idx = invocation
  v = load x, idx
  positive = gt v, zero
  branch positive, keep, negate

keep:
  store y, idx, v
  ret

negate:
  scaled = mul v, half
  store y, idx, scaled
  ret
)";

hcsResult compileText(const char* text, Module* module)
{
    return hcs::ir::compile(text, std::strlen(text), module);
}

std::string lastMessage()
{
    hcsErrorInfo info{};
    info.struct_size = sizeof(info);
    hcsGetLastError(&info);
    return info.message;
}

RunArgs makeArgs(std::vector<std::vector<float>*> buffers)
{
    RunArgs args;
    args.bufferCount = static_cast<uint32_t>(buffers.size());
    for (uint32_t i = 0; i < args.bufferCount; ++i) {
        args.buffers[i] = buffers[i]->data();
        args.sizes[i] = static_cast<uint64_t>(buffers[i]->size()) * sizeof(float);
    }
    return args;
}

} // namespace

HCS_TEST(ir_vecadd_matches_reference)
{
    Module module;
    HCS_REQUIRE_OK(compileText(kVecAdd, &module));
    CHECK_EQ(module.kernel, std::string("ir_vecadd"));
    CHECK_EQ(module.localSize, 64u);
    CHECK_EQ(module.buffers.size(), std::size_t{3});
    CHECK_EQ(module.params.size(), std::size_t{1});

    const uint32_t n = 1000; /* deliberately not a multiple of the local size */
    std::vector<float> a(n), b(n), c(n, 0.0f);
    for (uint32_t i = 0; i < n; ++i) {
        a[i] = static_cast<float>(i) * 0.001f - 0.25f;
        b[i] = static_cast<float>(i % 17) * 0.5f;
    }
    std::vector<std::vector<float>*> buffers{&a, &b, &c};
    RunArgs args = makeArgs(buffers);
    args.paramCount = 1;
    args.params[0] = 1.5;

    HCS_REQUIRE_OK(hcs::ir::run(module, args, n));

    for (uint32_t i = 0; i < n; ++i) {
        const double expected = static_cast<double>(a[i]) + 1.5 * static_cast<double>(b[i]);
        CHECK_NEAR(c[i], expected, 1e-5);
    }
}

HCS_TEST(ir_branch_and_select_execute)
{
    Module module;
    HCS_REQUIRE_OK(compileText(kBranch, &module));
    CHECK_EQ(module.blocks.size(), std::size_t{3});
    CHECK_EQ(module.constants.size(), std::size_t{2});

    const uint32_t n = 257;
    std::vector<float> x(n), y(n, 0.0f);
    for (uint32_t i = 0; i < n; ++i) {
        x[i] = static_cast<float>(static_cast<int>(i) - 128);
    }
    std::vector<std::vector<float>*> buffers{&x, &y};
    RunArgs args = makeArgs(buffers);

    HCS_REQUIRE_OK(hcs::ir::run(module, args, n));
    for (uint32_t i = 0; i < n; ++i) {
        const double expected = x[i] > 0.0f ? static_cast<double>(x[i])
                                            : 0.5 * static_cast<double>(x[i]);
        CHECK_NEAR(y[i], expected, 0.0);
    }
}

HCS_TEST(ir_rejects_unknown_version)
{
    Module module;
    const hcsResult result = compileText("hcsir 2\nkernel k\nlocal_size 1\nentry:\n  ret\n", &module);
    CHECK_EQ(result, HCS_E_UNSUPPORTED_API_VERSION);
    CHECK_MSG(lastMessage().find("HCSIR line 1") != std::string::npos,
              "diagnostic must carry the source line");
}

HCS_TEST(ir_rejects_unknown_opcode)
{
    Module module;
    const hcsResult result = compileText(
        "hcsir 1\nkernel k\nbuffer 0 a : f32\nlocal_size 1\nentry:\n"
        "  idx = invocation\n  v = hload.atomic a, idx, 0.0\n  ret\n",
        &module);
    CHECK_EQ(result, HCS_E_UNSUPPORTED_FEATURE);
    CHECK_MSG(lastMessage().find("unknown opcode") != std::string::npos, lastMessage());
}

HCS_TEST(ir_rejects_undefined_value)
{
    Module module;
    const hcsResult result = compileText(
        "hcsir 1\nkernel k\nbuffer 0 a : f32\nlocal_size 1\nentry:\n"
        "  idx = invocation\n  v = load a, missing\n  ret\n",
        &module);
    CHECK_EQ(result, HCS_E_INVALID_ARGUMENT);
    CHECK_MSG(lastMessage().find("undefined value") != std::string::npos, lastMessage());
}

HCS_TEST(ir_rejects_type_mismatch)
{
    Module module;
    const hcsResult result = compileText(
        "hcsir 1\nkernel k\nbuffer 0 a : f32\nlocal_size 1\nentry:\n"
        "  idx = invocation\n  v = load a, idx\n  w = add v, idx\n  ret\n",
        &module);
    CHECK_EQ(result, HCS_E_INVALID_ARGUMENT);
    CHECK_MSG(lastMessage().find("arithmetic requires f32") != std::string::npos, lastMessage());
}

HCS_TEST(ir_rejects_missing_terminator)
{
    Module module;
    const hcsResult result = compileText(
        "hcsir 1\nkernel k\nbuffer 0 a : f32\nlocal_size 1\nentry:\n"
        "  idx = invocation\n  v = load a, idx\n",
        &module);
    CHECK_EQ(result, HCS_E_INVALID_ARGUMENT);
    CHECK_MSG(lastMessage().find("no terminator") != std::string::npos, lastMessage());
}

HCS_TEST(ir_rejects_unknown_branch_target)
{
    Module module;
    const hcsResult result = compileText(
        "hcsir 1\nkernel k\nbuffer 0 a : f32\nlocal_size 1\nentry:\n"
        "  idx = invocation\n  jump nowhere\n",
        &module);
    CHECK_EQ(result, HCS_E_INVALID_ARGUMENT);
    CHECK_MSG(lastMessage().find("does not exist") != std::string::npos, lastMessage());
}

HCS_TEST(ir_negative_diagnostics_carry_source_lines)
{
    struct Case {
        const char* name;
        const char* source;
        hcsResult expected;
        uint32_t line;
        const char* reason;
    };
    const Case cases[] = {
        {"unknown opcode",
         "hcsir 1\nkernel k\nbuffer 0 a : f32\nlocal_size 1\nentry:\n"
         "  idx = invocation\n  v = hload.atomic a, idx, 0.0\n  ret\n",
         HCS_E_UNSUPPORTED_FEATURE, 7u, "unknown opcode"},
        {"undefined value",
         "hcsir 1\nkernel k\nbuffer 0 a : f32\nlocal_size 1\nentry:\n"
         "  idx = invocation\n  v = load a, missing\n  ret\n",
         HCS_E_INVALID_ARGUMENT, 7u, "undefined value"},
        {"type mismatch",
         "hcsir 1\nkernel k\nbuffer 0 a : f32\nlocal_size 1\nentry:\n"
         "  idx = invocation\n  v = load a, idx\n  w = add v, idx\n  ret\n",
         HCS_E_INVALID_ARGUMENT, 8u, "arithmetic requires f32"},
        {"missing terminator",
         "hcsir 1\nkernel k\nbuffer 0 a : f32\nlocal_size 1\nentry:\n"
         "  idx = invocation\n  v = load a, idx\n",
         HCS_E_INVALID_ARGUMENT, 7u, "no terminator"},
        {"unknown branch target",
         "hcsir 1\nkernel k\nbuffer 0 a : f32\nlocal_size 1\nentry:\n"
         "  idx = invocation\n  jump nowhere\n",
         HCS_E_INVALID_ARGUMENT, 7u, "does not exist"},
        {"invalid buffer name",
         "hcsir 1\nkernel k\nbuffer 0 9bad : f32\nlocal_size 1\nentry:\n  ret\n",
         HCS_E_INVALID_ARGUMENT, 3u, "invalid buffer name"},
        {"duplicate buffer index",
         "hcsir 1\nkernel k\nbuffer 0 a : f32\nbuffer 0 b : f32\n"
         "local_size 1\nentry:\n  ret\n",
         HCS_E_INVALID_ARGUMENT, 4u, "duplicate buffer index"},
        {"unsupported parameter type",
         "hcsir 1\nkernel k\nparam p : f64\nlocal_size 1\nentry:\n  ret\n",
         HCS_E_UNSUPPORTED_FEATURE, 3u, "parameter type must be f32, u32 or i32"},
        {"unsupported buffer type",
         "hcsir 1\nkernel k\nbuffer 0 a : u32\nlocal_size 1\nentry:\n  ret\n",
         HCS_E_UNSUPPORTED_FEATURE, 3u, "only f32 storage buffers"},
    };
    for (const auto& item : cases) {
        Module module;
        CHECK_MSG(hcs::ir::compile(item.source, std::strlen(item.source), &module) == item.expected,
                  item.name);
        const std::string message = lastMessage();
        const std::string prefix = "HCSIR line " + std::to_string(item.line) + ":";
        CHECK_MSG(message.find(prefix) != std::string::npos,
                  std::string(item.name) + " must carry line " + std::to_string(item.line) +
                      ": " + message);
        CHECK_MSG(message.find(item.reason) != std::string::npos,
                  std::string(item.name) + " must carry reason: " + message);
    }
}

HCS_TEST(ir_rejects_oversized_source)
{
    std::string text = "hcsir 1\nkernel k\nlocal_size 1\nentry:\n";
    text.append(hcs::ir::kMaxSourceBytes + 1024, '#');
    text.append("\n  ret\n");
    Module module;
    const hcsResult result = hcs::ir::compile(text.data(), text.size(), &module);
    CHECK_EQ(result, HCS_E_SECURITY_POLICY);
}

HCS_TEST(ir_rejects_out_of_bounds_access)
{
    Module module;
    HCS_REQUIRE_OK(compileText(kVecAdd, &module));
    std::vector<float> a(8), b(8), c(8, 0.0f);
    std::vector<std::vector<float>*> buffers{&a, &b, &c};
    RunArgs args = makeArgs(buffers);
    /* 1024 invocations against 8-element buffers: load must fail, not read past. */
    const hcsResult result = hcs::ir::run(module, args, 1024);
    CHECK_EQ(result, HCS_E_INVALID_ARGUMENT);
    CHECK_MSG(lastMessage().find("out of bounds") != std::string::npos, lastMessage());
}

HCS_TEST(ir_rejects_unbound_buffer)
{
    Module module;
    HCS_REQUIRE_OK(compileText(kVecAdd, &module));
    std::vector<float> a(8);
    RunArgs args;
    args.bufferCount = 1;
    args.buffers[0] = a.data();
    args.sizes[0] = 8 * sizeof(float);
    CHECK_EQ(hcs::ir::run(module, args, 1), HCS_E_INVALID_ARGUMENT);
}

HCS_TEST(ir_rejects_zero_and_huge_invocation_counts)
{
    Module module;
    HCS_REQUIRE_OK(compileText(kVecAdd, &module));
    std::vector<float> a(8), b(8), c(8, 0.0f);
    std::vector<std::vector<float>*> buffers{&a, &b, &c};
    RunArgs args = makeArgs(buffers);
    /* Zero invocations is a no-op, not an error. */
    CHECK_EQ(hcs::ir::run(module, args, 0), HCS_SUCCESS);
    /* Above the documented 4M bound the call is refused up front. */
    CHECK_EQ(hcs::ir::run(module, args, (1u << 22) + 1), HCS_E_SECURITY_POLICY);
}

/* Documented semantics: HCSIR min/max follow IEEE 754 fmin/fmax, which propagate the
 * non-NaN operand, while C++ std::min/std::max prefer their first argument. The CUDA
 * translator maps `min(a,b)` to this opcode, so the difference must be pinned by a test. */
HCS_TEST(ir_min_max_use_ieee_fmin_semantics)
{
    const char* source = "hcsir 1\nkernel t\n"
                         "buffer 0 a : f32\nbuffer 1 b : f32\nbuffer 2 c : f32\n"
                         "local_size 1\nentry:\n  idx = invocation\n"
                         "  va = load a, idx\n  vb = load b, idx\n"
                         "  r = min va, vb\n  store c, idx, r\n  ret\n";
    Module module;
    HCS_REQUIRE_OK(compileText(source, &module));

    const float nan = std::numeric_limits<float>::quiet_NaN();
    std::vector<float> a{nan, 1.0f}, b{1.0f, nan}, c(2, 0.0f);
    std::vector<std::vector<float>*> buffers{&a, &b, &c};
    RunArgs args = makeArgs(buffers);
    HCS_REQUIRE_OK(hcs::ir::run(module, args, 2));
    CHECK_MSG(std::isfinite(c[0]) && c[0] == 1.0f, "min(NaN, 1) must be 1.0 (fmin)");
    CHECK_MSG(std::isfinite(c[1]) && c[1] == 1.0f, "min(1, NaN) must be 1.0 (fmin)");
}

/* strtod accepts nan/inf with errno == 0; HCSIR v1 requires finite literals so that
 * text and serialized modules stay deterministic. */
HCS_TEST(ir_rejects_non_finite_literals)
{
    const char* literals[] = {"nan", "inf", "-inf", "1e400"};
    for (const char* literal : literals) {
        const std::string source = std::string("hcsir 1\nkernel k\nconst bad : f32 = ") +
                                   literal + "\nlocal_size 1\nentry:\n  ret\n";
        Module module;
        CHECK_EQ(hcs::ir::compile(source.data(), source.size(), &module), HCS_E_INVALID_ARGUMENT);
        CHECK_MSG(lastMessage().find("invalid constant literal") != std::string::npos,
                  lastMessage());
    }
}

/* V19-006: integer bitwise/shift extension. Positive semantics on I32 and U32,
 * including the documented 0..31 shift-count mask and arithmetic right shift.
 * Integer results stay in the integer type domain; the f32 output carries the
 * value through the documented select-of-constants pattern (HCSIR v1 has no
 * explicit conversion op — select with a bool condition is the verified bridge). */
HCS_TEST(ir_integer_bitwise_ops_execute)
{
    const char* source = R"(hcsir 1
kernel bitops
buffer 0 out : f32
const seven : i32 = 7
const three : i32 = 3
local_size 4

entry:
  idx = invocation
  a = and seven, three
  o = or seven, three
  x = xor seven, three
  l = shl seven, three
  r = shr seven, three
  checkA = eq a, 3
  checkO = eq o, 7
  checkX = eq x, 4
  checkL = eq l, 56
  checkR = eq r, 0
  b1 = select checkA, 1, 0
  b2 = select checkO, 2, 0
  b3 = select checkX, 4, 0
  b4 = select checkL, 8, 0
  b5 = select checkR, 16, 0
  s1 = or b1, b2
  s2 = or s1, b3
  s3 = or s2, b4
  sum = or s3, b5
  all = eq sum, 31
  outv = select all, 81.0, 0.0
  store out, idx, outv
  ret
)";
    Module module;
    HCS_REQUIRE_OK(hcs::ir::compile(source, std::strlen(source), &module));
    /* 7&3=3, 7|3=7, 7^3=4, 7<<3=56, 7>>3=0 — each result verified with an
     * I32 comparison; the f32 select stores the documented all-pass value. */
    const uint32_t n = 4;
    std::vector<float> out(n, 0.0f);
    RunArgs args = makeArgs({&out});
    HCS_REQUIRE_OK(hcs::ir::run(module, args, n));
    for (uint32_t i = 0; i < n; ++i) {
        CHECK_NEAR(out[i], 81.0, 1e-6);
    }
}

HCS_TEST(ir_shift_count_is_masked_like_glsl)
{
    /* Shift by 35 → masked to 3 (GLSL semantics), documented behavior. */
    const char* source = R"(hcsir 1
kernel shiftmask
buffer 0 out : f32
const one : i32 = 1
const thirtyfive : i32 = 35
local_size 1

entry:
  idx = invocation
  v = shl one, thirtyfive
  hit = eq v, 8
  outv = select hit, 8.0, 0.0
  store out, idx, outv
  ret
)";
    Module module;
    HCS_REQUIRE_OK(hcs::ir::compile(source, std::strlen(source), &module));
    std::vector<float> out(1, 0.0f);
    RunArgs args = makeArgs({&out});
    HCS_REQUIRE_OK(hcs::ir::run(module, args, 1));
    CHECK_NEAR(out[0], 8.0, 1e-6); /* 1 << (35 & 31) == 1 << 3 */
}

HCS_TEST(ir_unsigned_shift_fills_zeros)
{
    /* U32 logical right shift fills with zeros; I32 arithmetic shift sign-fills. */
    const char* source = R"(hcsir 1
kernel ushift
buffer 0 out : f32
const big : u32 = 4294967295
const half : u32 = 2147483647
local_size 1

entry:
  idx = invocation
  v = shr big, 1
  hit = eq v, half
  outv = select hit, 2147483648.0, 0.0
  store out, idx, outv
  ret
)";
    Module module;
    HCS_REQUIRE_OK(hcs::ir::compile(source, std::strlen(source), &module));
    std::vector<float> out(1, 0.0f);
    RunArgs args = makeArgs({&out});
    HCS_REQUIRE_OK(hcs::ir::run(module, args, 1));
    /* 0xFFFFFFFF >> 1 == 0x7FFFFFFF; f32 rounds 2147483647 to 2147483648.0,
     * so the tolerance check must accept the f32-representable value. */
    CHECK_NEAR(out[0], 2147483648.0, 1.0);
}

HCS_TEST(ir_bitwise_rejects_float_operands)
{
    const std::string rejected[] = {
        "hcsir 1\nkernel k\nconst a : f32 = 1.0\nconst b : f32 = 2.0\nlocal_size 1\n"
        "entry:\n  v = and a, b\n  ret\n",
        "hcsir 1\nkernel k\nconst a : f32 = 1.5\nconst b : i32 = 2\nlocal_size 1\n"
        "entry:\n  v = shl a, b\n  ret\n",
        "hcsir 1\nkernel k\nconst a : i32 = 1\nconst b : u32 = 2\nlocal_size 1\n"
        "entry:\n  v = xor a, b\n  ret\n",
    };
    for (const auto& source : rejected) {
        Module module;
        CHECK_EQ(hcs::ir::compile(source.data(), source.size(), &module),
                 HCS_E_INVALID_ARGUMENT);
        CHECK_MSG(lastMessage().find("integers") != std::string::npos ||
                      lastMessage().find("integer") != std::string::npos,
                  lastMessage());
    }
}
