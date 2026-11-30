#include "test_framework.h"

#include "cli/args.h"
#include "cli/json_escape.h"
#include "translation/cuda_source/scanner.h"

#include <cstring>
#include <string>

namespace {

const char* kSample = R"(#include <cuda_runtime.h>
#include <cstdio>

__global__ void vec_add(float* a, float* b, float* c, int n) {
    int i = blockIdx.x * blockDim.x + threadIdx.x;
    if (i < n) c[i] = a[i] + b[i];
    __syncthreads();
}

int main() {
    float *d_a, *d_b, *d_c;
    cudaMalloc(&d_a, 1024);
    cudaMalloc(&d_b, 1024);
    cudaMalloc(&d_c, 1024);
    vec_add<<<4, 256>>>(d_a, d_b, d_c, 1024);
    cudaDeviceSynchronize();
    atomicAdd(&d_c[0], 1.0f);
    cudaFree(d_a);
    return 0;
}
)";

hcsResult scanText(const char* text, hcs::cudascan::Report* report)
{
    return hcs::cudascan::scan(text, std::strlen(text), report);
}

std::string lastMessage()
{
    hcsErrorInfo info{};
    info.struct_size = sizeof(info);
    hcsGetLastError(&info);
    return info.message;
}

} // namespace

HCS_TEST(hcsport_scan_reports_constructs_without_claiming_translation)
{
    hcs::cudascan::Report report;
    HCS_REQUIRE_OK(scanText(kSample, &report));
    CHECK(report.lines >= 15);
    CHECK(report.findings.size() >= 10);
    CHECK(report.manualCount > 0);
    CHECK_EQ(report.unsupportedCount, 1u); /* only atomicAdd in this sample */

    bool sawLaunch = false;
    bool sawAtomic = false;
    for (const auto& finding : report.findings) {
        if (finding.construct == "<<<") {
            sawLaunch = true;
            CHECK_EQ(finding.classification, hcs::cudascan::Classification::ManualPort);
            CHECK(finding.line > 0 && finding.column > 0);
        }
        if (finding.construct == "atomicAdd") {
            sawAtomic = true;
            CHECK_EQ(finding.classification, hcs::cudascan::Classification::Unsupported);
        }
    }
    CHECK(sawLaunch);
    CHECK(sawAtomic);

    const std::string json = hcs::cudascan::toJson(report);
    CHECK_MSG(json.find("\"translated\":0") != std::string::npos, "must not claim translations");
    CHECK_MSG(json.find("\"unsupported\":1") != std::string::npos, json);
    CHECK_MSG(json.find("\"classification\":\"unsupported\"") != std::string::npos, json);
}

HCS_TEST(hcsport_rejects_binary_and_oversized_input)
{
    hcs::cudascan::Report report;
    const char binary[] = {'a', '\0', 'b'};
    CHECK_EQ(hcs::cudascan::scan(binary, sizeof(binary), &report), HCS_E_INVALID_ARGUMENT);
    CHECK_MSG(lastMessage().find("binary input") != std::string::npos, lastMessage());

    std::string huge(hcs::cudascan::kMaxSourceBytes + 1, 'x');
    CHECK_EQ(hcs::cudascan::scan(huge.data(), huge.size(), &report), HCS_E_SECURITY_POLICY);
    CHECK_EQ(hcs::cudascan::scan("", 0, &report), HCS_E_SECURITY_POLICY);
    CHECK_EQ(hcs::cudascan::scan(nullptr, 4, &report), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(hcs::cudascan::scan("int x;", 6, nullptr), HCS_E_INVALID_ARGUMENT);
}

HCS_TEST(hcsport_plain_host_code_has_no_findings)
{
    const char* host = "int main() { return 0; }\n";
    hcs::cudascan::Report report;
    HCS_REQUIRE_OK(scanText(host, &report));
    CHECK_EQ(report.findings.size(), std::size_t{0});
    CHECK_EQ(report.manualCount, 0u);
    CHECK_EQ(report.unsupportedCount, 0u);
}

HCS_TEST(hcsport_cli_rejects_missing_values)
{
    const char* cases[][2] = {{"--scan", nullptr},   {"--convert", nullptr},
                              {"--inspect", nullptr}, {"--output", nullptr},
                              {"--report", nullptr}};
    for (const auto& test : cases) {
        const char* argv[] = {"hcsport", test[0]};
        hcs::cli::PortOptions options;
        CHECK_EQ(hcs::cli::parsePortArgs(2, argv, &options), hcs::cli::ParseResult::MissingValue);
        CHECK_EQ(std::string(options.problem), std::string(test[0]));
    }

    const char* compilerCases[] = {"--input", "--output"};
    for (const char* flag : compilerCases) {
        const char* argv[] = {"hcscc", flag};
        hcs::cli::CompilerOptions options;
        CHECK_EQ(hcs::cli::parseCompilerArgs(2, argv, &options),
                 hcs::cli::ParseResult::MissingValue);
        CHECK_EQ(std::string(options.problem), std::string(flag));
    }
}

HCS_TEST(hcsport_cli_rejects_conflicting_modes_and_unknown_flags)
{
    {
        const char* argv[] = {"hcsport", "--scan", "a.cu", "--convert", "b.cu"};
        hcs::cli::PortOptions options;
        CHECK_EQ(hcs::cli::parsePortArgs(5, argv, &options),
                 hcs::cli::ParseResult::ConflictingModes);
    }
    {
        const char* argv[] = {"hcsport", "--inspect", "a.cubin", "--scan", "b.cu"};
        hcs::cli::PortOptions options;
        CHECK_EQ(hcs::cli::parsePortArgs(5, argv, &options),
                 hcs::cli::ParseResult::ConflictingModes);
    }
    {
        const char* argv[] = {"hcsport", "--bogus"};
        hcs::cli::PortOptions options;
        CHECK_EQ(hcs::cli::parsePortArgs(2, argv, &options),
                 hcs::cli::ParseResult::UnknownArgument);
        CHECK_EQ(std::string(options.problem), "--bogus");
    }
}

HCS_TEST(hcsport_cli_accepts_documented_argument_forms)
{
    {
        const char* argv[] = {"hcsport", "--scan", "a.cu", "--json"};
        hcs::cli::PortOptions options;
        CHECK_EQ(hcs::cli::parsePortArgs(4, argv, &options), hcs::cli::ParseResult::Ok);
        CHECK_EQ(std::string(options.input), "a.cu");
        CHECK(options.scan && options.json && !options.convert && !options.inspect);
    }
    {
        const char* argv[] = {"hcsport", "--convert", "a.cu", "--output", "out.hcsir",
                              "--report", "report.json"};
        hcs::cli::PortOptions options;
        CHECK_EQ(hcs::cli::parsePortArgs(7, argv, &options), hcs::cli::ParseResult::Ok);
        CHECK_EQ(std::string(options.output), "out.hcsir");
        CHECK_EQ(std::string(options.report), "report.json");
    }
    {
        const char* argv[] = {"hcscc", "--input", "a.hcsir", "--output", "a.comp", "--stats"};
        hcs::cli::CompilerOptions options;
        CHECK_EQ(hcs::cli::parseCompilerArgs(6, argv, &options), hcs::cli::ParseResult::Ok);
        CHECK(options.stats);
        CHECK_EQ(std::string(options.input), "a.hcsir");
        CHECK_EQ(std::string(options.output), "a.comp");
    }
    {
        const char* argv[] = {"hcsport", "--help"};
        hcs::cli::PortOptions options;
        CHECK_EQ(hcs::cli::parsePortArgs(2, argv, &options), hcs::cli::ParseResult::Help);
    }
}

HCS_TEST(hcsdoctor_cli_rejects_unknown_flags)
{
    {
        const char* argv[] = {"hcsdoctor", "--bogus"};
        hcs::cli::DoctorOptions options;
        CHECK_EQ(hcs::cli::parseDoctorArgs(2, argv, &options),
                 hcs::cli::ParseResult::UnknownArgument);
        CHECK_EQ(std::string(options.problem), "--bogus");
    }
    {
        const char* argv[] = {"hcsdoctor", "--json"};
        hcs::cli::DoctorOptions options;
        CHECK_EQ(hcs::cli::parseDoctorArgs(2, argv, &options), hcs::cli::ParseResult::Ok);
        CHECK(options.json);
    }
    {
        const char* argv[] = {"hcsdoctor", "--help"};
        hcs::cli::DoctorOptions options;
        CHECK_EQ(hcs::cli::parseDoctorArgs(2, argv, &options), hcs::cli::ParseResult::Help);
    }
}

HCS_TEST(hcsport_scan_ignores_keywords_in_comments_and_strings)
{
    const char* source = R"(
// cudaMalloc atomicAdd __global__ <<<
/* __global__ cudaMalloc atomicAdd */
const char* text = "cudaMalloc atomicAdd __global__ <<<";
int main() { return 0; }
)";
    hcs::cudascan::Report report;
    HCS_REQUIRE_OK(scanText(source, &report));
    CHECK_EQ(report.findings.size(), std::size_t{0});
    CHECK_EQ(report.unsupportedCount, 0u);
    CHECK_EQ(report.manualCount, 0u);
    CHECK_MSG(hcs::cudascan::toJson(report).find("\"translated\":0") != std::string::npos,
              "scan must never claim translations");
}

HCS_TEST(hcsport_scan_counts_real_code_after_comments)
{
    const std::string source = "// atomicAdd in a comment\r\n  atomicAdd(&x, 1.0f);\r\n";
    hcs::cudascan::Report report;
    HCS_REQUIRE_OK(hcs::cudascan::scan(source.data(), source.size(), &report));
    CHECK_EQ(report.findings.size(), std::size_t{1});
    CHECK_EQ(report.unsupportedCount, 1u);
    CHECK_EQ(report.findings[0].line, 2u);
    CHECK_EQ(report.findings[0].column, 3u);
}

HCS_TEST(hcsport_scan_json_stays_ascii_with_control_bytes)
{
    std::string source = "int x;\n";
    source.push_back(static_cast<char>(0x01));
    source += "\n// atomicAdd\n";
    hcs::cudascan::Report report;
    HCS_REQUIRE_OK(hcs::cudascan::scan(source.data(), source.size(), &report));
    const std::string json = hcs::cudascan::toJson(report);
    for (char c : json) {
        const unsigned char u = static_cast<unsigned char>(c);
        CHECK_MSG(u >= 0x20 && u < 0x7f, "scanner JSON contains a non-printable byte");
    }
}

HCS_TEST(hcsgguf_cli_rejects_missing_extra_and_conflicting_arguments)
{
    {
        const char* argv[] = {"hcsgguf", "--dir"};
        hcs::cli::GgufOptions options;
        CHECK_EQ(hcs::cli::parseGgufArgs(2, argv, &options),
                 hcs::cli::ParseResult::MissingValue);
        CHECK_EQ(std::string(options.problem), "--dir");
    }
    {
        const char* argv[] = {"hcsgguf"};
        hcs::cli::GgufOptions options;
        CHECK_EQ(hcs::cli::parseGgufArgs(1, argv, &options),
                 hcs::cli::ParseResult::MissingValue);
    }
    {
        const char* argv[] = {"hcsgguf", "--bogus"};
        hcs::cli::GgufOptions options;
        CHECK_EQ(hcs::cli::parseGgufArgs(2, argv, &options),
                 hcs::cli::ParseResult::UnknownArgument);
        CHECK_EQ(std::string(options.problem), "--bogus");
    }
    {
        const char* argv[] = {"hcsgguf", "a.gguf", "b.gguf"};
        hcs::cli::GgufOptions options;
        CHECK_EQ(hcs::cli::parseGgufArgs(3, argv, &options),
                 hcs::cli::ParseResult::UnknownArgument);
        CHECK_EQ(std::string(options.problem), "b.gguf");
    }
    {
        const char* argv[] = {"hcsgguf", "a.gguf", "--dir", "models"};
        hcs::cli::GgufOptions options;
        CHECK_EQ(hcs::cli::parseGgufArgs(4, argv, &options),
                 hcs::cli::ParseResult::ConflictingModes);
    }
}

HCS_TEST(hcsgguf_cli_accepts_documented_forms)
{
    {
        const char* argv[] = {"hcsgguf", "a.gguf"};
        hcs::cli::GgufOptions options;
        CHECK_EQ(hcs::cli::parseGgufArgs(2, argv, &options), hcs::cli::ParseResult::Ok);
        CHECK_EQ(std::string(options.model), "a.gguf");
        CHECK(options.dir == nullptr);
    }
    {
        const char* argv[] = {"hcsgguf", "--dir", "models"};
        hcs::cli::GgufOptions options;
        CHECK_EQ(hcs::cli::parseGgufArgs(3, argv, &options), hcs::cli::ParseResult::Ok);
        CHECK_EQ(std::string(options.dir), "models");
        CHECK(options.model == nullptr);
    }
    {
        const char* argv[] = {"hcsgguf", "--help"};
        hcs::cli::GgufOptions options;
        CHECK_EQ(hcs::cli::parseGgufArgs(2, argv, &options), hcs::cli::ParseResult::Help);
    }
}

HCS_TEST(hcs_cli_json_escape_is_ascii_safe)
{
    std::string input = "a\"b\\c";
    input.push_back(static_cast<char>(0x01));
    input.push_back(static_cast<char>(0x7f));
    input.push_back(static_cast<char>(0x80));
    const std::string escaped = hcs::cli::escapeJsonAscii(input);
    CHECK_MSG(escaped.find("a\\\"b\\\\c") != std::string::npos, escaped);
    CHECK_MSG(escaped.find("\\u0001") != std::string::npos, escaped);
    CHECK_MSG(escaped.find("\\u007f") != std::string::npos, escaped);
    CHECK_MSG(escaped.find("\\u0080") != std::string::npos, escaped);
    for (char c : escaped) {
        const unsigned char u = static_cast<unsigned char>(c);
        CHECK_MSG(u >= 0x20 && u < 0x7f, "escaped report contains a non-printable byte");
    }
}
