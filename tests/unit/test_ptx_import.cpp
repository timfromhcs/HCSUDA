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
    const char* unknownOp = ".version 7.0\nwgmma.mma_async %r0, %r1;\n";
    CHECK_EQ(hcs::ptx::importText(unknownOp, std::strlen(unknownOp), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK_MSG(lastMessage().find("unsupported PTX opcode") != std::string::npos, lastMessage());
    CHECK(hcsir.empty());
}

HCS_TEST(ptx_import_rejects_unsupported_target)
{
    const char* source = ".version 7.0\n.target sm_100a\nadd.f32 %r0, %r1, %r2;\n";
    std::string hcsir;
    CHECK_EQ(hcs::ptx::importText(source, std::strlen(source), &hcsir, nullptr),
             HCS_E_TRANSLATION_UNSUPPORTED);
    CHECK_MSG(lastMessage().find("unsupported PTX target") != std::string::npos, lastMessage());
}
