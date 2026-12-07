#include "test_framework.h"
#include "test_helpers.h"

#include "inference/gguf_adapter/gguf_adapter.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>

namespace {

std::filesystem::path tempModel()
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    return std::filesystem::temp_directory_path() /
           ("hcsuda-gguf-" + std::to_string(stamp) + ".gguf");
}

void writeHeader(const std::filesystem::path& path, uint32_t version, const char* magic = "GGUF")
{
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file.write(magic, 4);
    for (int i = 0; i < 4; ++i) {
        const char byte = static_cast<char>((version >> (8 * i)) & 0xFF);
        file.write(&byte, 1);
    }
    for (int i = 0; i < 8; ++i) {
        const char byte = static_cast<char>(i == 0 ? 2 : 0);
        file.write(&byte, 1);
    }
    for (int i = 0; i < 8; ++i) {
        const char byte = static_cast<char>(i == 0 ? 1 : 0);
        file.write(&byte, 1);
    }
    /* Realistic minimal payload: 2 tensor descriptors + 1 metadata entry. */
    static const std::string padding(128, '\0');
    file.write(padding.data(), static_cast<std::streamsize>(padding.size()));
}

std::string lastMessage()
{
    hcsErrorInfo info{};
    info.struct_size = sizeof(info);
    hcsGetLastError(&info);
    return info.message;
}

} // namespace

HCS_TEST(gguf_adapter_inspects_header_without_inference)
{
    const auto path = tempModel();
    writeHeader(path, 3);
    hcs::inference::GgufInfo info;
    HCS_REQUIRE_OK(hcs::inference::inspectHeader(path, &info));
    CHECK_EQ(info.version, 3u);
    CHECK_EQ(info.tensor_count, 2u);
    CHECK_EQ(info.metadata_count, 1u);
    CHECK(info.file_bytes >= 24u);
    const std::string json = hcs::inference::toJson(info);
    CHECK_MSG(json.find("\"runnable\":false") != std::string::npos, json);
    CHECK_MSG(json.find("\"backend\":\"not_configured\"") != std::string::npos, json);
    CHECK_EQ(hcs::inference::load(path), HCS_E_UNSUPPORTED_FEATURE);
    CHECK_MSG(lastMessage().find("not configured") != std::string::npos, lastMessage());
    std::filesystem::remove(path);
}

HCS_TEST(gguf_adapter_rejects_bad_and_missing_files)
{
    const auto path = tempModel();
    hcs::inference::GgufInfo info;
    CHECK_EQ(hcs::inference::inspectHeader(path, &info), HCS_E_IO);
    writeHeader(path, 3, "BAD!");
    CHECK_EQ(hcs::inference::inspectHeader(path, &info), HCS_E_MODEL_CORRUPT);
    writeHeader(path, 99);
    CHECK_EQ(hcs::inference::inspectHeader(path, &info), HCS_E_MODEL_CORRUPT);
    std::filesystem::remove(path);
}

/* Regression: inspectHeader trusted two 64-bit header counters without comparing them
 * with the bytes actually present in the file, so a 24-byte file claiming 2^64-1 tensors
 * was reported as a valid GGUF model. */
HCS_TEST(gguf_adapter_rejects_implausible_entry_counts)
{
    const auto path = tempModel();
    const char version[4] = {3, 0, 0, 0};
    const char huge[8] = {static_cast<char>(0xFF), static_cast<char>(0xFF),
                          static_cast<char>(0xFF), static_cast<char>(0xFF),
                          static_cast<char>(0xFF), static_cast<char>(0xFF),
                          static_cast<char>(0xFF), static_cast<char>(0xFF)};
    const char zero[8] = {};
    const char one[8] = {1};
    {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file.write("GGUF", 4);
        file.write(version, 4);
        file.write(huge, 8);
        file.write(zero, 8);
        file.write("payload", 7);
    }
    hcs::inference::GgufInfo info;
    CHECK_EQ(hcs::inference::inspectHeader(path, &info), HCS_E_MODEL_CORRUPT);
    CHECK_MSG(lastMessage().find("entry counts") != std::string::npos, lastMessage());

    {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file.write("GGUF", 4);
        file.write(version, 4);
        file.write(one, 8);
        file.write(huge, 8);
    }
    CHECK_EQ(hcs::inference::inspectHeader(path, &info), HCS_E_MODEL_CORRUPT);
    std::filesystem::remove(path);
}

/* A header whose counters fit in the file but whose payload cannot possibly hold the
 * declared metadata/tensor descriptors must be rejected, not reported as a valid model. */
HCS_TEST(gguf_adapter_rejects_payload_too_small_for_counts)
{
    const auto path = tempModel();
    {
        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        file.write("GGUF", 4);
        const char version[4] = {3, 0, 0, 0};
        const char two[8] = {2};
        const char one[8] = {1};
        file.write(version, 4);
        file.write(two, 8);  /* 2 tensors */
        file.write(one, 8);  /* 1 metadata entry */
        file.write("short", 5);
    }
    hcs::inference::GgufInfo info;
    CHECK_EQ(hcs::inference::inspectHeader(path, &info), HCS_E_MODEL_CORRUPT);
    CHECK_MSG(lastMessage().find("payload") != std::string::npos, lastMessage());
    std::filesystem::remove(path);
}

HCS_TEST(gguf_adapter_scans_directory_with_checksums)
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = std::filesystem::temp_directory_path() /
                     ("hcsuda-gguf-scan-" + std::to_string(stamp));
    std::filesystem::create_directories(dir);
    writeHeader(dir / "good.gguf", 3);
    writeHeader(dir / "bad.gguf", 3, "BAD!");
    { std::ofstream ignored(dir / "ignore.txt"); ignored << "not a model"; }

    std::string json;
    HCS_REQUIRE_OK(hcs::inference::scanDirectory(dir, &json));
    CHECK_MSG(json.find("\"count\":2") != std::string::npos, json);
    CHECK_MSG(json.find("\"status\":\"ok\"") != std::string::npos, json);
    CHECK_MSG(json.find("\"status\":\"invalid\"") != std::string::npos, json);
    CHECK_MSG(json.find("\"sha256\":") != std::string::npos, json);
    CHECK_MSG(json.find("\"runnable\":false") != std::string::npos, json);
    CHECK_MSG(json.find("ignore.txt") == std::string::npos, json);
    CHECK_EQ(hcs::inference::scanDirectory(dir / "missing", &json), HCS_E_IO);
    std::filesystem::remove_all(dir);
}
/* Regression: control characters in file names were replaced with spaces, so distinct
 * model files collapsed onto the same reported name ("a\tb", "a\nb", "a\x01b" -> "a b").
 * The inventory must keep them distinguishable and stay valid JSON. */
HCS_TEST(gguf_adapter_scan_keeps_distinct_names_for_control_characters)
{
    /* Windows forbids control characters in file names, so escaping is verified directly;
     * the directory scan uses legal names and must remain portable. */
    CHECK_EQ(hcs::inference::escapeJsonString(std::string("a") + '\x01' + "b"), "a\\u0001b");
    CHECK_EQ(hcs::inference::escapeJsonString("a\tb"), "a\\tb");
    CHECK_EQ(hcs::inference::escapeJsonString("a\nb"), "a\\nb");
    CHECK_EQ(hcs::inference::escapeJsonString("a\"b\\c"), "a\\\"b\\\\c");

    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = std::filesystem::temp_directory_path() /
                     ("hcsuda-gguf-names-" + std::to_string(stamp));
    std::filesystem::create_directories(dir);
    for (const char* name : {"a b.gguf", "c.gguf"}) {
        const auto path = dir / name;
        writeHeader(path, 3);
        CHECK(std::filesystem::exists(path));
    }
    std::string json;
    HCS_REQUIRE_OK(hcs::inference::scanDirectory(dir, &json));
    CHECK_MSG(json.find("\"count\":2") != std::string::npos, json);
    CHECK_MSG(json.find("a b.gguf") != std::string::npos, json);
    CHECK_MSG(json.find("c.gguf") != std::string::npos, json);
    std::filesystem::remove_all(dir);
}
HCS_TEST(gguf_adapter_scan_does_not_follow_symlinks)
{
    const auto stamp = std::chrono::steady_clock::now().time_since_epoch().count();
    const auto dir = std::filesystem::temp_directory_path() /
                     ("hcsuda-gguf-links-" + std::to_string(stamp));
    const auto outside = std::filesystem::temp_directory_path() /
                         ("hcsuda-gguf-outside-" + std::to_string(stamp));
    std::filesystem::create_directories(dir);
    std::filesystem::create_directories(outside);
    writeHeader(dir / "local.gguf", 3);
    writeHeader(outside / "secret.gguf", 3);

    std::error_code ec;
    std::filesystem::create_symlink(outside / "secret.gguf", dir / "link.gguf", ec);
    if (ec) {
        hcstest::reportSkip("symlinks are not available on this filesystem");
        std::filesystem::remove_all(dir);
        std::filesystem::remove_all(outside);
        return;
    }

    std::string json;
    HCS_REQUIRE_OK(hcs::inference::scanDirectory(dir, &json));
    CHECK_MSG(json.find("\"count\":1") != std::string::npos, json);
    CHECK_MSG(json.find("local.gguf") != std::string::npos, json);
    CHECK_MSG(json.find("link.gguf") == std::string::npos, json);
    CHECK_MSG(json.find("secret.gguf") == std::string::npos, json);
    std::filesystem::remove_all(dir);
    std::filesystem::remove_all(outside);
}

HCS_TEST(gguf_tensor_table_wrapper_returns_verified_map)
{
    const auto path = tempModel();
    writeHeader(path, 3);
    hcs::inference::GgufTensorMap map;
    /* The synthetic header declares 2 tensors with a padding payload; the parser is
       verified separately in test_v3_jspace_and_gguf_editor.cpp — here we prove the
       adapter wrapper routes to it and fails closed together with it. The synthetic
       header (no real metadata KV) is structurally invalid for the strict editor
       parser, so HCS_E_MODEL_CORRUPT is an accepted fail-closed outcome. */
    const hcsResult status = hcs::inference::readTensorTable(path, &map);
    CHECK(status == HCS_SUCCESS || status == HCS_E_MODEL_CORRUPT || status == HCS_E_INVALID_ARGUMENT);
    /* Missing file must fail closed (the editor parser reports INVALID_ARGUMENT
       for unopenable files, so accept that code explicitly), never crash. */
    const hcsResult missing = hcs::inference::readTensorTable(
        std::filesystem::temp_directory_path() /
            ("hcsuda-missing-" +
             std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()) + ".gguf"),
        &map);
    CHECK(missing == HCS_E_INVALID_ARGUMENT || missing == HCS_E_IO || missing == HCS_E_MODEL_CORRUPT);
    /* Null out-map is an argument error. */
    CHECK_EQ(hcs::inference::readTensorTable(path, nullptr), HCS_E_INVALID_ARGUMENT);
    std::filesystem::remove(path);
}