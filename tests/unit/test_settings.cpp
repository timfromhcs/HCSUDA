#include "test_framework.h"

#include "service/settings.h"

#include <filesystem>
#include <fstream>
#include <string>

namespace fs = std::filesystem;

namespace {

fs::path testDir(const char* name)
{
    return fs::temp_directory_path() / "hcsuda-settings-tests" / name;
}

} // namespace

HCS_TEST(settings_defaults_are_safe)
{
    const fs::path dir = testDir("defaults");
    fs::remove_all(dir);
    hcs::service::SettingsStore store(dir);
    HCS_REQUIRE_OK(store.load());
    CHECK_EQ(store.get().backendPolicy, 0u);
    CHECK_EQ(store.get().memoryCapMiB, 0u);
    CHECK_EQ(store.get().cpuThreads, 0u);
    CHECK_EQ(store.get().apiPort, 8710u);
    CHECK(store.get().modelDir.empty());
    CHECK_EQ(store.get().prefetchPolicy, std::string("off"));
    CHECK_EQ(store.get().theme, std::string("dark"));
    CHECK(!store.get().startWithWindows);
    CHECK(!store.get().updateCheck);
}

HCS_TEST(settings_persist_and_reset)
{
    const fs::path dir = testDir("persist");
    fs::remove_all(dir);
    hcs::service::SettingsStore store(dir);
    HCS_REQUIRE_OK(store.load());
    HCS_REQUIRE_OK(store.updateFromJson(
        "{\"backend_policy\":\"cpu\",\"memory_cap_mib\":4096,\"cpu_threads\":4,"
        "\"api_port\":18712,\"theme\":\"light\",\"start_with_windows\":false,"
        "\"update_check\":true,\"prefetch_policy\":\"conservative\"}"));
    CHECK_EQ(store.get().backendPolicy, 2u);
    CHECK_EQ(store.get().memoryCapMiB, 4096u);
    CHECK_EQ(store.get().prefetchPolicy, std::string("conservative"));
    CHECK(store.get().updateCheck);

    hcs::service::SettingsStore reopened(dir);
    HCS_REQUIRE_OK(reopened.load());
    CHECK_EQ(reopened.get().apiPort, 18712u);
    CHECK_EQ(reopened.get().theme, std::string("light"));
    HCS_REQUIRE_OK(reopened.reset());
    CHECK_EQ(reopened.get().apiPort, 8710u);
    CHECK_EQ(reopened.get().backendPolicy, 0u);
}

HCS_TEST(settings_reject_invalid_values)
{
    const fs::path dir = testDir("invalid");
    fs::remove_all(dir);
    hcs::service::SettingsStore store(dir);
    HCS_REQUIRE_OK(store.load());
    CHECK_EQ(store.updateFromJson("{\"backend_policy\":\"cuda\"}"), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(store.updateFromJson("{\"api_port\":80}"), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(store.updateFromJson("{\"cpu_threads\":4096}"), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(store.updateFromJson("{\"theme\":\"neon\"}"), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(store.updateFromJson("{\"prefetch_policy\":\"always\"}"), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(store.updateFromJson("{\"model_dir\":\"../escape\"}"), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(store.updateFromJson("{\"model_dir\":\"relative/path\"}"), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(store.get().apiPort, 8710u); /* failed updates leave state unchanged */
}

/* numberField returns uint32 but api_port is uint16. A value above 65535 used to be
 * silently truncated into a valid port (70000 -> 4464) instead of being rejected. */
/* A key inside a string value (escaped quotes) must not be parsed as a real setting. */
/* A directory whose component merely contains ".." (e.g. "v2..final") is not a traversal. */
HCS_TEST(settings_accept_dots_inside_directory_name)
{
    const fs::path dir = testDir("dir-dots");
    fs::remove_all(dir);
    hcs::service::SettingsStore store(dir);
    HCS_REQUIRE_OK(store.load());
    CHECK_EQ(store.load(), HCS_SUCCESS);
    const std::string directory = (fs::temp_directory_path() / "v2..final").string();
    std::string escaped;
    for (char c : directory) {
        if (c == '\\' || c == '"') escaped.push_back('\\');
        escaped.push_back(c);
    }
    CHECK_EQ(store.updateFromJson("{\"model_dir\":\"" + escaped + "\"}"), HCS_SUCCESS);
    CHECK_EQ(store.get().modelDir, directory);
    fs::remove_all(dir);
}

HCS_TEST(settings_ignore_keys_embedded_in_string_values)
{
    const fs::path dir = testDir("spoof");
    fs::remove_all(dir);
    hcs::service::SettingsStore store(dir);
    HCS_REQUIRE_OK(store.load());
    CHECK_EQ(store.get().startWithWindows, false);
    CHECK_EQ(store.updateFromJson("{\"model_dir\":\"C:\\\\x\"start_with_windows\":true\"}"),
             HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(store.get().startWithWindows, false);
    fs::remove_all(dir);
}

HCS_TEST(settings_reject_port_that_wraps_to_valid_uint16)
{
    const fs::path dir = testDir("port-wrap");
    fs::remove_all(dir);
    hcs::service::SettingsStore store(dir);
    HCS_REQUIRE_OK(store.load());
    CHECK_EQ(store.updateFromJson("{\"api_port\":70000}"), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(store.get().apiPort, 8710u);

    fs::create_directories(dir);
    {
        std::ofstream file(dir / "settings.json", std::ios::binary | std::ios::trunc);
        file << "{\"api_port\":70000}";
    }
    hcs::service::SettingsStore reopened(dir);
    CHECK_EQ(reopened.load(), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(reopened.get().apiPort, 8710u);
    fs::remove_all(dir);
}

/* Unknown keys were silently ignored, so a typo like "api_portt" returned 200 without
 * changing anything. Fail closed instead. */
HCS_TEST(settings_reject_unknown_keys)
{
    const fs::path dir = testDir("unknown-keys");
    fs::remove_all(dir);
    hcs::service::SettingsStore store(dir);
    HCS_REQUIRE_OK(store.load());
    CHECK_EQ(store.updateFromJson("{\"api_portt\":9999}"), HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(store.get().apiPort, 8710u);
    CHECK_EQ(store.updateFromJson("{\"theme\":\"dark\",\"api_port\":8711}"), HCS_SUCCESS);
    CHECK_EQ(store.get().apiPort, 8711u);
    fs::remove_all(dir);
}

HCS_TEST(settings_recover_from_corrupt_file)
{
    const fs::path dir = testDir("corrupt");
    fs::remove_all(dir);
    fs::create_directories(dir);
    std::ofstream file(dir / "settings.json", std::ios::binary | std::ios::trunc);
    file << "{\"backend_policy\":99,\"api_port\":1}";
    file.close();
    hcs::service::SettingsStore store(dir);
    const hcsResult result = store.load();
    CHECK_EQ(result, HCS_E_INVALID_ARGUMENT);
    CHECK_EQ(store.get().apiPort, 8710u);
}

/* Regression: save() removed the target file before renaming the temporary one, so a
 * failed rename could destroy the only copy of the settings. These two properties hold
 * for the atomic form and fail for the remove-then-rename form: (1) a successful save
 * leaves no .tmp behind, (2) repeated saves keep the file and the newest content. */
HCS_TEST(settings_save_is_atomic_and_keeps_previous_file_on_failure)
{
    const fs::path dir = testDir("atomic");
    hcs::service::SettingsStore store(dir);
    HCS_REQUIRE_OK(store.save());
    const fs::path file = dir / "settings.json";
    CHECK_MSG(fs::exists(file), "settings file must exist after save");
    CHECK_MSG(!fs::exists(dir / "settings.json.tmp"), "no temporary file may remain");

    HCS_REQUIRE_OK(store.updateFromJson("{\"theme\":\"light\"}"));
    HCS_REQUIRE_OK(store.save());
    CHECK_MSG(!fs::exists(dir / "settings.json.tmp"), "second save must not leave a temp file");
    hcs::service::SettingsStore reloaded(dir);
    HCS_REQUIRE_OK(reloaded.load());
    CHECK_MSG(reloaded.get().theme == "light", "the newest content must survive the replace");

    /* A directory in the target position makes the replace fail on every platform; the
     * stored file must still be there afterwards instead of being deleted first. */
    const fs::path blocked = testDir("atomic-blocked");
    hcs::service::SettingsStore blockedStore(blocked);
    HCS_REQUIRE_OK(blockedStore.save());
    const fs::path blockedFile = blocked / "settings.json";
    fs::remove(blockedFile);
    fs::create_directories(blockedFile);
    const hcsResult result = blockedStore.save();
    CHECK_MSG(result == HCS_E_IO, "save must report an IO error when it cannot replace the file");
    CHECK_MSG(fs::exists(blockedFile), "the existing target must not disappear on failure");
    fs::remove_all(dir);
    fs::remove_all(blocked);
}
