#include "test_framework.h"

#include "translation/binary/inspect.h"

#include <cstring>
#include <string>
#include <vector>

HCS_TEST(binary_inspect_caps_embedded_payloads)
{
    const unsigned char header[8]{0x49, 0x48, 0x57, 0x45, 0, 0, 0, 0};
    std::string container(reinterpret_cast<const char*>(header), sizeof(header));
    for (int i = 0; i < 40; ++i) {
        container.append("\x7f" "ELF", 4);
        container.append(".version 7.0\n.target sm_80\n");
    }
    hcs::cudabinary::Report report;
    HCS_REQUIRE_OK(hcs::cudabinary::inspect(container.data(), container.size(), &report));
    CHECK_EQ(report.kind, hcs::cudabinary::Kind::Fatbin);
    CHECK_EQ(report.embeddedElf, 32u);
    CHECK_EQ(report.embeddedPtx, 32u);
    CHECK(!report.executable);

    const unsigned char truncated[] = {0x7F, 'E'};
    HCS_REQUIRE_OK(hcs::cudabinary::inspect(truncated, sizeof(truncated), &report));
    CHECK(report.kind == hcs::cudabinary::Kind::Unknown);
}

HCS_TEST(binary_inspect_rejects_invalid_and_oversized)
{
    hcs::cudabinary::Report report;
    CHECK_EQ(hcs::cudabinary::inspect(nullptr, 0, &report), HCS_E_INVALID_ARGUMENT);
    const char bytes[] = {'X', 'X', 'X', 'X'};
    CHECK_EQ(hcs::cudabinary::inspect(bytes, sizeof(bytes), &report), HCS_SUCCESS);
    CHECK(report.kind == hcs::cudabinary::Kind::Unknown);
    CHECK(!report.executable);
    std::vector<unsigned char> huge((64u << 20) + 1, 0x7F);
    CHECK_EQ(hcs::cudabinary::inspect(huge.data(), huge.size(), &report), HCS_E_SECURITY_POLICY);
}

HCS_TEST(binary_inspect_classifies_known_headers)
{
    hcs::cudabinary::Report report;
    std::string elf("\x7F" "ELF", 4);
    elf.push_back(2); /* ELFCLASS64 */
    elf.push_back(1);
    elf.push_back(1);
    elf.push_back(0);
    elf.append(10, 0); /* pad through e_type */
    elf.push_back(static_cast<char>(0xB2));
    elf.push_back(0x00); /* e_machine = 0x00B2 */
    elf.append(".text\0sm_80\0", 12);
    CHECK_EQ(hcs::cudabinary::inspect(elf.data(), elf.size(), &report), HCS_SUCCESS);
    CHECK(report.kind == hcs::cudabinary::Kind::ElfCubin);
    CHECK_EQ(report.elfClass, 2u);
    CHECK_EQ(report.elfMachine, 0xB2u);
    CHECK(report.smTarget == "sm_80");
    CHECK(!report.executable);
    CHECK_MSG(report.reason.find("unsupported") != std::string::npos, report.reason);
    const std::string elfJson = hcs::cudabinary::toJson(report);
    CHECK_MSG(elfJson.find("\"elf_class\":2") != std::string::npos, elfJson);
    CHECK_MSG(elfJson.find("\"sm_target\":\"sm_80\"") != std::string::npos, elfJson);

    unsigned char fatbin[8]{};
    fatbin[0] = 0x49; fatbin[1] = 0x48; fatbin[2] = 0x57; fatbin[3] = 0x45;
    CHECK_EQ(hcs::cudabinary::inspect(fatbin, sizeof(fatbin), &report), HCS_SUCCESS);
    CHECK(report.kind == hcs::cudabinary::Kind::Fatbin);
    CHECK(!report.executable);

    std::string container(reinterpret_cast<const char*>(fatbin), sizeof(fatbin));
    container.append("\x7f" "ELF", 4);
    container.append(".version 7.5\n.target sm_90\n");
    CHECK_EQ(hcs::cudabinary::inspect(container.data(), container.size(), &report), HCS_SUCCESS);
    CHECK(report.kind == hcs::cudabinary::Kind::Fatbin);
    CHECK_EQ(report.embeddedElf, 1u);
    CHECK_EQ(report.embeddedPtx, 1u);
    CHECK_EQ(report.ptxVersion, 7u);
    CHECK(report.target == "sm_90");
    const std::string fatbinJson = hcs::cudabinary::toJson(report);
    CHECK_MSG(fatbinJson.find("\"embedded_elf\":1") != std::string::npos, fatbinJson);
    CHECK_MSG(fatbinJson.find("\"embedded_ptx\":1") != std::string::npos, fatbinJson);

    const char ptx[] = ".version 7.0\n.target sm_80\n.visible .entry k() { ret; }\n";
    CHECK_EQ(hcs::cudabinary::inspect(ptx, std::strlen(ptx), &report), HCS_SUCCESS);
    CHECK(report.kind == hcs::cudabinary::Kind::PtxText);
    CHECK_EQ(report.ptxVersion, 7u);
    CHECK(report.target == "sm_80");
    const std::string json = hcs::cudabinary::toJson(report);
    CHECK_MSG(json.find("ptx_text") != std::string::npos, json);
    CHECK_MSG(json.find("sm_80") != std::string::npos, json);
}

/* Report fields are extracted from untrusted binary bytes. Embedded NUL or control
 * bytes must not leak into the JSON report, and executable must stay false. */
HCS_TEST(binary_inspect_escapes_untrusted_metadata)
{
    const unsigned char header[8]{0x49, 0x48, 0x57, 0x45, 0, 0, 0, 0};
    std::string container(reinterpret_cast<const char*>(header), sizeof(header));
    const char dirty[] = ".target sm_80\x01\x7f\x80\n";
    container.append(dirty, sizeof(dirty) - 1);

    hcs::cudabinary::Report report;
    HCS_REQUIRE_OK(hcs::cudabinary::inspect(container.data(), container.size(), &report));
    CHECK_EQ(report.kind, hcs::cudabinary::Kind::Fatbin);
    CHECK(report.target.find('\0') == std::string::npos);

    const std::string json = hcs::cudabinary::toJson(report);
    CHECK_MSG(json.find("\\u0001") != std::string::npos, json);
    CHECK_MSG(json.find("\\u007f") != std::string::npos, json);
    CHECK_MSG(json.find("\\u0080") != std::string::npos, json);
    for (char c : json) {
        const unsigned char u = static_cast<unsigned char>(c);
        CHECK_MSG(u >= 0x20 && u < 0x7f, "JSON report contains a non-printable byte");
    }
    CHECK_MSG(json.find("\"executable\":false") != std::string::npos, json);
}

HCS_TEST(binary_inspect_token_stops_at_nul)
{
    const unsigned char header[8]{0x49, 0x48, 0x57, 0x45, 0, 0, 0, 0};
    std::string container(reinterpret_cast<const char*>(header), sizeof(header));
    const char withNul[] = ".target sm_80\0junk\n";
    container.append(withNul, sizeof(withNul) - 1);

    hcs::cudabinary::Report report;
    HCS_REQUIRE_OK(hcs::cudabinary::inspect(container.data(), container.size(), &report));
    CHECK_EQ(report.target, std::string("sm_80"));
    CHECK(!report.executable);
}
