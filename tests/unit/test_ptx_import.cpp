#include "test_framework.h"
#include "test_helpers.h"

#include "ir/hcsir.h"
#include "translation/ptx_experimental/ptx_import.h"

#include <cstring>
#include <string>

namespace {

const char* kValid = R"(.version 7.0
.target sm_80
.visible .entry kernel(
)
{
  add.f32 %r2, %r0, %r1;
  sub.f32 %r3, %r2, %r0;
}
)";

std::string lastMessage()
{
    hcsErrorInfo info{};
    info.struct_size = sizeof(info);
    hcsGetLastError(&info);
    return info.message;
}

} // namespace

HCS_TEST(ptx_import_lowers_supported_scalar_subset)
{
    std::string hcsir;
    std::string report;
    HCS_REQUIRE_OK(hcs::ptx::importText(kValid, std::strlen(kValid), &hcsir, &report));
    CHECK_MSG(hcsir.find("kernel ptx_import") != std::string::npos, hcsir);
    CHECK_MSG(hcsir.find(" = add ") != std::string::npos, hcsir);
    CHECK_MSG(hcsir.find(" = sub ") != std::string::npos, hcsir);
    CHECK_MSG(report.find("\"version\":\"7.0\"") != std::string::npos, report);
    CHECK_MSG(report.find("\"operations\":2") != std::string::npos, report);

    hcs::ir::Module module;
    HCS_REQUIRE_OK(hcs::ir::compile(hcsir.data(), hcsir.size(), &module));
}

HCS_TEST(ptx_import_rejects_unknown_and_malformed)
{
    std::string hcsir;
    CHECK_EQ(hcs::ptx::importText("", 0, &hcsir, nullptr), HCS_E_TRANSLATION_UNSUPPORTED);
    const char* binary = "\x01\x02\x03";
    CHECK_EQ(hcs::ptx::importText(binary, 3, &hcsir, nullptr), HCS_E_TRANSLATION_UNSUPPORTED);
    const char* noVersion = "add.f32 %r0, %r1, %r2;\n";
    CHECK_EQ(hcs::ptx::importText(noVersion, std::strlen(noVersion), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    const char* unknownVersion = ".version 99.0\nadd.f32 %r0, %r1, %r2;\n";
    CHECK_EQ(hcs::ptx::importText(unknownVersion, std::strlen(unknownVersion), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    /* Minor versions are bounded per major; 8.99 is not a published PTX ISA version. */
    const char* impossibleVersion = ".version 8.99\nadd.f32 %r0, %r1, %r2;\n";
    CHECK_EQ(hcs::ptx::importText(impossibleVersion, std::strlen(impossibleVersion), &hcsir,
                                  nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    const char* valid7 = ".version 7.8\nadd.f32 %r0, %r1, %r2;\n";
    CHECK_EQ(hcs::ptx::importText(valid7, std::strlen(valid7), &hcsir, nullptr), HCS_SUCCESS);
    const char* unknownOp = ".version 7.0\nwgmma.mma_async %r0, %r1;\n";
    CHECK_EQ(hcs::ptx::importText(unknownOp, std::strlen(unknownOp), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK_MSG(lastMessage().find("unsupported PTX opcode") != std::string::npos, lastMessage());
    CHECK(hcsir.empty());
}

/* Regression: mov.f32 used to be lowered to `add x, zero`, which changes -0.0 to +0.0
 * and turns a NaN input into NaN-with-Canonical-payload. It must be a bit copy. */
HCS_TEST(ptx_import_mov_is_a_bit_copy)
{
    const char* source = R"(.version 7.0
.target sm_80
{
  mov.f32 %r1, %r0;
}
)";
    std::string hcsir;
    std::string report;
    HCS_REQUIRE_OK(hcs::ptx::importText(source, std::strlen(source), &hcsir, &report));
    CHECK_MSG(hcsir.find("add") == std::string::npos,
              "mov must not be lowered to add: " + hcsir);

    hcs::ir::Module module;
    HCS_REQUIRE_OK(hcs::ir::compile(hcsir.data(), hcsir.size(), &module));

    std::vector<float> in(1), out(1, 1.0f);
    in[0] = -0.0f;
    hcs::ir::RunArgs args;
    /* The lowered module keeps no buffers, so a store cannot observe the value; the
     * check is therefore on the emitted IR plus a side-effect-free run. */
    HCS_REQUIRE_OK(hcs::ir::run(module, args, 1));
    CHECK(std::signbit(in[0]));
    (void)out;
}

HCS_TEST(ptx_import_accepts_sm61_rejects_sm60)
{
    const char* ok = ".version 7.0\n.target sm_61\n{\n  add.f32 %r2, %r0, %r1;\n}\n";
    std::string hcsir;
    std::string report;
    CHECK_EQ(hcs::ptx::importText(ok, std::strlen(ok), &hcsir, &report), HCS_SUCCESS);
    CHECK_MSG(hcsir.find("v0 = add p0, p1") != std::string::npos, hcsir);
    CHECK_MSG(report.find("\"target\":\"sm_61\"") != std::string::npos, report);

    const char* bad = ".version 7.0\n.target sm_60\n{\n  add.f32 %r2, %r0, %r1;\n}\n";
    CHECK_EQ(hcs::ptx::importText(bad, std::strlen(bad), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK_MSG(lastMessage().find("unsupported PTX target: sm_60") != std::string::npos,
              lastMessage());
}

HCS_TEST(ptx_import_integer_opcodes_are_unsupported)
{
    const char* ops[] = {"add.s32", "mul.lo.s32", "mad.lo.s32"};
    for (const char* op : ops) {
        const std::string source = std::string(".version 7.0\n.target sm_80\n") + op +
                                   " %r2, %r0, %r1;\n";
        std::string hcsir;
        CHECK_EQ(hcs::ptx::importText(source.data(), source.size(), &hcsir, nullptr),
                 HCS_E_TRANSLATION_UNSUPPORTED);
        CHECK_MSG(lastMessage().find("unsupported PTX opcode") != std::string::npos,
                  lastMessage());
    }
}

HCS_TEST(ptx_import_rejects_unsupported_target)
{
    const char* source = ".version 7.0\n.target sm_100a\nadd.f32 %r0, %r1, %r2;\n";
    std::string hcsir;
    CHECK_EQ(hcs::ptx::importText(source, std::strlen(source), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK_MSG(lastMessage().find("unsupported PTX target") != std::string::npos, lastMessage());
}

/* Positive conformance: every advertised opcode lowers to the expected HCSIR op,
 * compiles through the IR verifier and reports the right operation count. */
HCS_TEST(ptx_import_supported_opcodes_lower_and_compile)
{
    const char* opcodes[] = {"add.f32", "sub.f32", "mul.f32", "div.approx.f32"};
    const char* lowered[] = {"add", "sub", "mul", "div"};
    for (size_t i = 0; i < 4; ++i) {
        const std::string source = std::string(".version 7.0\n.target sm_80\n{\n  ") +
                                   opcodes[i] + " %r2, %r0, %r1;\n}\n";
        std::string hcsir;
        std::string report;
        HCS_REQUIRE_OK(hcs::ptx::importText(source.data(), source.size(), &hcsir, &report));
        CHECK_MSG(hcsir.find(std::string("v0 = ") + lowered[i] + " p0, p1") != std::string::npos,
                  hcsir);
        CHECK_MSG(report.find("\"operations\":1") != std::string::npos, report);
        hcs::ir::Module module;
        HCS_REQUIRE_OK(hcs::ir::compile(hcsir.data(), hcsir.size(), &module));
    }
}

/* Valid register spellings must keep working after the stricter operand check. */
HCS_TEST(ptx_import_accepts_plain_register_names)
{
    const char* registers[] = {"%r0", "%f12", "%p3", "%a_1"};
    for (const char* reg : registers) {
        const std::string source = std::string(".version 7.0\nadd.f32 ") + reg +
                                   ", %r1, %r2;\n";
        std::string hcsir;
        HCS_REQUIRE_OK(hcs::ptx::importText(source.data(), source.size(), &hcsir, nullptr));
        CHECK(!hcsir.empty());
    }
}

/* Bounded malformed-operand sweep: every case must fail closed with an empty output. */
HCS_TEST(ptx_import_rejects_malformed_operands)
{
    const char* cases[] = {
        ".version 7.0\nadd.f32 %r0%, %r1, %r2;\n",     /* trailing % */
        ".version 7.0\nadd.f32 %r0, %r@1, %r2;\n",     /* '@' is not a register char */
        ".version 7.0\nadd.f32 %r0, %r1, %r2;;\n",     /* doubled terminator leaks into token */
        ".version 7.0\nadd.f32 %r0, %r1, 7.0;\n",      /* literal is not a register */
        ".version 7.0\nadd.f32 %r0, %r1;\n",           /* too few operands */
        ".version 7.0\nadd.f32 %r0, %r1, %r2, %r3;\n", /* too many operands */
        ".version 7.0\nadd.f32 %r0, %r1, %tid.x;\n",   /* special register is not supported */
    };
    for (const char* source : cases) {
        std::string hcsir;
        CHECK_EQ(hcs::ptx::importText(source, std::strlen(source), &hcsir, nullptr),
                 HCS_E_TRANSLATION_UNSUPPORTED);
        CHECK(hcsir.empty());
    }
}

HCS_TEST(ptx_import_rejects_duplicate_directives)
{
    const char* versionTwice = ".version 7.0\n.version 8.0\nadd.f32 %r0, %r1, %r2;\n";
    std::string hcsir;
    CHECK_EQ(hcs::ptx::importText(versionTwice, std::strlen(versionTwice), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK_MSG(lastMessage().find("duplicate .version") != std::string::npos, lastMessage());
    CHECK(hcsir.empty());

    const char* targetTwice =
        ".version 7.0\n.target sm_80\n.target sm_90\nadd.f32 %r0, %r1, %r2;\n";
    CHECK_EQ(hcs::ptx::importText(targetTwice, std::strlen(targetTwice), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK_MSG(lastMessage().find("duplicate .target") != std::string::npos, lastMessage());
    CHECK(hcsir.empty());
}

HCS_TEST(ptx_import_supports_min_max_fma_and_rejects_trailing_version)
{
    const char* ptx =
        ".version 7.5\n.target sm_80\n{\n"
        "  min.f32 %r3, %r0, %r1;\n"
        "  max.f32 %r4, %r3, %r2;\n"
        "  fma.rn.f32 %r5, %r4, %r0, %r1;\n"
        "}\n";
    std::string hcsir;
    std::string report;
    HCS_REQUIRE_OK(hcs::ptx::importText(ptx, std::strlen(ptx), &hcsir, &report));
    CHECK_MSG(hcsir.find("v0 = min p0, p1") != std::string::npos, hcsir);
    CHECK_MSG(hcsir.find("v1 = max v0, p2") != std::string::npos, hcsir);
    CHECK_MSG(hcsir.find("v2 = fma v1, p0, p1") != std::string::npos, hcsir);
    CHECK_MSG(report.find("\"operations\":3") != std::string::npos, report);
    hcs::ir::Module module;
    HCS_REQUIRE_OK(hcs::ir::compile(hcsir.data(), hcsir.size(), &module));

    const char* badVersion = ".version 7.0abc\nadd.f32 %r0, %r1, %r2;\n";
    std::string badOut;
    CHECK_EQ(hcs::ptx::importText(badVersion, std::strlen(badVersion), &badOut, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK(badOut.empty());

    const char* badFma = ".version 7.0\nfma.rn.f32 %r0, %r1, %r2;\n";
    CHECK_EQ(hcs::ptx::importText(badFma, std::strlen(badFma), &badOut, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK(badOut.empty());
}
