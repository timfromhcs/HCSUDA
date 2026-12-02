#include "test_framework.h"

#include "model_store/model_vault.h"
#include "model_store/sha256.h"

#include <chrono>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

fs::path testRoot(const char* name)
{
    const fs::path base = fs::temp_directory_path() / "hcsuda_model_tests";
    fs::create_directories(base);
    return base / name;
}

void writeFile(const fs::path& path, const std::string& bytes)
{
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
}

std::string lastMessage()
{
    hcsErrorInfo info{};
    info.struct_size = sizeof(info);
    hcsGetLastError(&info);
    return info.message;
}

std::string makeGguf(uint32_t version)
{
    std::string data = "GGUF";
    for (int i = 0; i < 4; ++i) {
        data.push_back(static_cast<char>((version >> (i * 8)) & 0xFF));
    }
    data.append(24, '\0'); /* counts/header padding for this fixture */
    return data;
}

} // namespace

HCS_TEST(sha256_matches_known_vectors)
{
    using hcs::models::Sha256;
    CHECK_EQ(Sha256().finish(),
             std::string("e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855"));
    Sha256 abc;
    abc.update("abc", 3);
    CHECK_EQ(abc.finish(),
             std::string("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
    Sha256 split;
    split.update("a", 1);
    split.update("bc", 2);
    CHECK_EQ(split.finish(),
             std::string("ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad"));
}

HCS_TEST(model_vault_imports_and_persists_gguf)
{
    const fs::path root = testRoot("import_persist");
    fs::remove_all(root);
    fs::create_directories(root);
    const fs::path model = root / "tinyllama-q4_k_m.gguf";
    const std::string bytes = makeGguf(3);
    writeFile(model, bytes);

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    hcs::models::ModelEntry entry;
    HCS_REQUIRE_OK(vault.add(model.string(), &entry));
    CHECK_EQ(entry.format, std::string("gguf"));
    CHECK_EQ(entry.quantization, std::string("q4_k_m"));
    CHECK_EQ(entry.size_bytes, static_cast<uint64_t>(bytes.size()));
    CHECK(entry.hash_verified);
    CHECK(!entry.runnable); /* no adapter in V1 */
    CHECK_MSG(entry.sha256.size() == 64, "SHA-256 must be lowercase hex");

    hcs::models::ModelVault reopened(root);
    HCS_REQUIRE_OK(reopened.initialize());
    std::vector<hcs::models::ModelEntry> listed;
    HCS_REQUIRE_OK(reopened.list(&listed));
    CHECK_EQ(listed.size(), std::size_t{1});
    CHECK_EQ(listed[0].id, entry.id);
    CHECK_EQ(listed[0].sha256, entry.sha256);
    CHECK_EQ(listed[0].size_bytes, entry.size_bytes);
    HCS_REQUIRE_OK(reopened.remove(entry.id));
    HCS_REQUIRE_OK(reopened.list(&listed));
    CHECK(listed.empty());
}

HCS_TEST(model_vault_rejects_unsafe_and_corrupt_inputs)
{
    const fs::path root = testRoot("safety");
    fs::remove_all(root);
    fs::create_directories(root);
    const fs::path outside = testRoot("outside.gguf");
    writeFile(outside, makeGguf(3));

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    hcs::models::ModelEntry entry;
    CHECK_EQ(vault.add(outside.string(), &entry), HCS_E_SECURITY_POLICY);
    CHECK_MSG(lastMessage().find("outside") != std::string::npos, lastMessage());
    CHECK_EQ(vault.add((root / "missing.gguf").string(), &entry), HCS_E_IO);
    CHECK_EQ(vault.add("", &entry), HCS_E_INVALID_ARGUMENT);

    const fs::path corrupt = root / "corrupt.gguf";
    writeFile(corrupt, std::string("NOT-GGUF-payload"));
    HCS_REQUIRE_OK(vault.add(corrupt.string(), &entry));
    CHECK_EQ(entry.format, std::string("unknown"));
    CHECK_EQ(entry.runnable, false);

    const fs::path badVersion = root / "bad-version.gguf";
    writeFile(badVersion, makeGguf(99));
    HCS_REQUIRE_OK(vault.add(badVersion.string(), &entry));
    CHECK_MSG(entry.note.find("unsupported") != std::string::npos, entry.note);
}

/* A hand-edited catalog.jsonl must not be able to make the vault hash or expose a file
 * outside the configured model directory. The catalog lives inside the writable model
 * folder, so it is untrusted input. */
/* A missing/unavailable file must not keep advertising a verified checksum. */
/* Size alone cannot detect a same-size rewrite; scan must notice the changed mtime. */
/* Re-adding an updated file at the same path must replace the catalog entry, not leave a
 * second stale entry with a different hash id. */
/* Identical content at two different paths is two catalogued files; the hash id alone
 * must not make one replace the other. */
/* Duplicate-content entries share a hash id; removing one id must remove one entry, not
 * silently wipe every copy at once. */
HCS_TEST(model_vault_remove_deletes_one_entry_per_call)
{
    const fs::path root = testRoot("remove-one");
    fs::remove_all(root);
    fs::create_directories(root);
    const std::string bytes = makeGguf(3);
    writeFile(root / "a.gguf", bytes);
    writeFile(root / "b.gguf", bytes);

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    hcs::models::ModelEntry entry;
    HCS_REQUIRE_OK(vault.add((root / "a.gguf").string(), &entry));
    HCS_REQUIRE_OK(vault.add((root / "b.gguf").string(), &entry));
    const std::string id = entry.id;

    HCS_REQUIRE_OK(vault.remove(id));
    std::vector<hcs::models::ModelEntry> listed;
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK_EQ(listed.size(), std::size_t{1});
    HCS_REQUIRE_OK(vault.remove(id));
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK(listed.empty());
    fs::remove_all(root);
}

HCS_TEST(model_vault_keeps_duplicate_content_at_distinct_paths)
{
    const fs::path root = testRoot("duplicate-content");
    fs::remove_all(root);
    fs::create_directories(root);
    const std::string bytes = makeGguf(3);
    writeFile(root / "a.gguf", bytes);
    writeFile(root / "b.gguf", bytes);

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    hcs::models::ModelEntry entry;
    HCS_REQUIRE_OK(vault.add((root / "a.gguf").string(), &entry));
    HCS_REQUIRE_OK(vault.add((root / "b.gguf").string(), &entry));

    std::vector<hcs::models::ModelEntry> listed;
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK_EQ(listed.size(), std::size_t{2});
    fs::remove_all(root);
}

HCS_TEST(model_vault_readd_replaces_same_path_entry)
{
    const fs::path root = testRoot("readd-same-path");
    fs::remove_all(root);
    fs::create_directories(root);
    const fs::path model = root / "model.gguf";
    writeFile(model, makeGguf(3));

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    hcs::models::ModelEntry entry;
    HCS_REQUIRE_OK(vault.add(model.string(), &entry));

    std::string changed = makeGguf(3);
    changed[4] = 2;
    writeFile(model, changed);
    HCS_REQUIRE_OK(vault.add(model.string(), &entry));

    std::vector<hcs::models::ModelEntry> listed;
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK_EQ(listed.size(), std::size_t{1});
    CHECK_EQ(listed[0].sha256, entry.sha256);
    fs::remove_all(root);
}

HCS_TEST(model_vault_scan_rehashes_same_size_content_change)
{
    const fs::path root = testRoot("same-size-change");
    fs::remove_all(root);
    fs::create_directories(root);
    const fs::path model = root / "model.gguf";
    writeFile(model, makeGguf(3));

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    hcs::models::ModelEntry entry;
    HCS_REQUIRE_OK(vault.add(model.string(), &entry));
    const std::string original = entry.sha256;

    std::string changed = makeGguf(3);
    changed[4] = 2; /* different version byte, identical file size */
    writeFile(model, changed);
    const auto stamp = fs::last_write_time(model);
    fs::last_write_time(model, stamp + std::chrono::seconds(2));

    HCS_REQUIRE_OK(vault.scan());
    std::vector<hcs::models::ModelEntry> listed;
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK_EQ(listed.size(), std::size_t{1});
    CHECK_MSG(listed[0].sha256 != original, "same-size rewrite must refresh the checksum");
    CHECK(listed[0].hash_verified);
    fs::remove_all(root);
}

HCS_TEST(model_vault_scan_clears_hash_flag_for_missing_file)
{
    const fs::path root = testRoot("missing-hash");
    fs::remove_all(root);
    fs::create_directories(root);
    const fs::path model = root / "model.gguf";
    writeFile(model, makeGguf(3));

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    hcs::models::ModelEntry entry;
    HCS_REQUIRE_OK(vault.add(model.string(), &entry));
    CHECK(entry.hash_verified);

    fs::remove(model);
    HCS_REQUIRE_OK(vault.scan());
    std::vector<hcs::models::ModelEntry> listed;
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK_EQ(listed.size(), std::size_t{1});
    CHECK(!listed[0].hash_verified);
    fs::remove_all(root);
}

HCS_TEST(model_vault_catalog_cannot_escape_root)
{
    const fs::path root = testRoot("catalog_escape");
    const fs::path outside = testRoot("catalog_escape_secret.gguf");
    fs::remove_all(root);
    fs::create_directories(root);
    writeFile(outside, makeGguf(3));

    const std::string forged =
        "{\"id\":\"aaaaaaaaaaaaaaaa\",\"path\":\"" + outside.generic_string() +
        "\",\"name\":\"stolen\",\"format\":\"gguf\",\"quantization\":\"\","
        "\"sha256\":\"0000000000000000000000000000000000000000000000000000000000000000\","
        "\"size_bytes\":\"32\",\"hash_verified\":false,\"runnable\":false,"
        "\"note\":\"forged\"}";
    writeFile(root / "catalog.jsonl", forged + "\n");

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    std::vector<hcs::models::ModelEntry> listed;
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK_MSG(listed.empty(), "an out-of-root catalog entry must be dropped on load");
    HCS_REQUIRE_OK(vault.scan());
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK_MSG(listed.empty(), "an out-of-root entry must never be hashed by scan()");
    fs::remove_all(root);
    fs::remove(outside);
}

/* The catalog is writable by the user and therefore untrusted. An unbounded line would let a
 * crafted catalog exhaust memory during initialize(). */
HCS_TEST(model_vault_rejects_oversized_catalog_line)
{
    const fs::path root = testRoot("catalog_oversize");
    fs::remove_all(root);
    fs::create_directories(root);
    writeFile(root / "catalog.jsonl",
              "{\"id\":\"" + std::string(128u << 10, 'a') + "\",\"path\":\"x\"}\n");

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    std::vector<hcs::models::ModelEntry> listed;
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK_MSG(listed.empty(), "an oversized catalog line must not be loaded");
    fs::remove_all(root);
}

/* A model file replaced by a symlink after import must not turn scan() into a reader of
 * arbitrary files outside the vault. */
/* Only the exact "." / ".." names are traversal risks. A literal ".." inside a filename
 * (e.g. "model..v3.gguf") is a normal name and must not be rejected. */
HCS_TEST(model_vault_accepts_dots_inside_filename)
{
    const fs::path root = testRoot("dots-in-name");
    fs::remove_all(root);
    fs::create_directories(root);
    const fs::path model = root / "model..v3.gguf";
    writeFile(model, makeGguf(3));

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    hcs::models::ModelEntry entry;
    HCS_REQUIRE_OK(vault.add(model.string(), &entry));
    CHECK_EQ(entry.name, std::string("model..v3.gguf"));
    fs::remove_all(root);
}

HCS_TEST(model_vault_scan_refuses_symlinked_model)
{
    const fs::path root = testRoot("scan_symlink");
    const fs::path outside = testRoot("scan_symlink_secret.gguf");
    fs::remove_all(root);
    fs::create_directories(root);
    const fs::path model = root / "model.gguf";
    writeFile(model, makeGguf(3));
    writeFile(outside, makeGguf(3) + "outside-extra");

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    hcs::models::ModelEntry entry;
    HCS_REQUIRE_OK(vault.add(model.string(), &entry));
    const std::string originalHash = entry.sha256;

    fs::remove(model);
    std::error_code ec;
    fs::create_symlink(outside, model, ec);
    if (ec) {
        hcstest::reportSkip("symlinks are not available on this filesystem");
        fs::remove_all(root);
        fs::remove(outside);
        return;
    }
    HCS_REQUIRE_OK(vault.scan());
    std::vector<hcs::models::ModelEntry> listed;
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK_EQ(listed.size(), std::size_t{1});
    CHECK_MSG(listed[0].note.find("symbolic link") != std::string::npos, listed[0].note);
    CHECK_EQ(listed[0].sha256, originalHash);
    fs::remove_all(root);
    fs::remove(outside);
}

HCS_TEST(model_vault_scan_detects_changes)
{
    const fs::path root = testRoot("rescan");
    fs::remove_all(root);
    fs::create_directories(root);
    const fs::path model = root / "model-f16.gguf";
    writeFile(model, makeGguf(2));

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    hcs::models::ModelEntry entry;
    HCS_REQUIRE_OK(vault.add(model.string(), &entry));
    const std::string oldHash = entry.sha256;
    writeFile(model, makeGguf(2) + "extra bytes");
    HCS_REQUIRE_OK(vault.scan());
    std::vector<hcs::models::ModelEntry> listed;
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK_EQ(listed.size(), std::size_t{1});
    CHECK_MSG(listed[0].sha256 != oldHash, "checksum must be refreshed on change");
    CHECK_MSG(listed[0].note.find("changed") != std::string::npos, listed[0].note);
}

HCS_TEST(model_vault_add_rejects_symlink_outside_root)
{
    const fs::path root = testRoot("add_symlink");
    const fs::path outside = testRoot("add_symlink_secret.gguf");
    fs::remove_all(root);
    fs::remove(outside);
    fs::create_directories(root);
    writeFile(outside, makeGguf(3));

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    const fs::path link = root / "linked.gguf";
    std::error_code error;
    fs::create_symlink(outside, link, error);
    if (error) {
        hcstest::reportSkip("symlinks are not available on this filesystem");
        fs::remove_all(root);
        fs::remove(outside);
        return;
    }

    hcs::models::ModelEntry entry;
    CHECK_EQ(vault.add(link.string(), &entry), HCS_E_SECURITY_POLICY);
    std::vector<hcs::models::ModelEntry> listed;
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK(listed.empty());
    CHECK(fs::exists(outside));
    CHECK_EQ(vault.remove("does-not-exist"), HCS_E_INVALID_ARGUMENT);
    CHECK_MSG(lastMessage().find("unknown model id") != std::string::npos, lastMessage());

    fs::remove(link);
    fs::remove_all(root);
    fs::remove(outside);
}

HCS_TEST(model_vault_catalog_rejects_dotdot_with_verified_flag)
{
    const fs::path root = testRoot("catalog_dotdot");
    const fs::path outside = testRoot("catalog_dotdot_secret.gguf");
    fs::remove_all(root);
    fs::remove(outside);
    fs::create_directories(root);
    writeFile(outside, makeGguf(3));

    const std::string escapedPath =
        (root / ".." / outside.filename()).generic_string();
    const std::string forged =
        "{\"id\":\"bbbbbbbbbbbbbbbb\",\"path\":\"" + escapedPath +
        "\",\"name\":\"stolen\",\"format\":\"gguf\",\"quantization\":\"\","
        "\"sha256\":\"1111111111111111111111111111111111111111111111111111111111111111\","
        "\"size_bytes\":\"32\",\"hash_verified\":true,\"runnable\":true,"
        "\"note\":\"forged dotdot\"}";
    writeFile(root / "catalog.jsonl", forged + "\n");

    hcs::models::ModelVault vault(root);
    HCS_REQUIRE_OK(vault.initialize());
    std::vector<hcs::models::ModelEntry> listed;
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK(listed.empty());
    HCS_REQUIRE_OK(vault.scan());
    HCS_REQUIRE_OK(vault.list(&listed));
    CHECK(listed.empty());
    CHECK(fs::exists(outside));
    CHECK_EQ(vault.remove("bbbbbbbbbbbbbbbb"), HCS_E_INVALID_ARGUMENT);
    CHECK(fs::exists(outside));

    fs::remove_all(root);
    fs::remove(outside);
}
