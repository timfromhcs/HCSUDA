#include "test_framework.h"
#include "test_helpers.h"

#include "api/rest/rest_server.h"
#include "service/download_jobs.h"

#include <chrono>
#include <cstdlib>
#include <fstream>
#include <filesystem>
#include <string>

namespace {

hcs::rest::RestConfig configWithToken(const std::string& token)
{
    hcs::rest::RestConfig config;
    config.token = token;
    return config;
}

std::string authHeader(const std::string& token)
{
    return "Authorization: Bearer " + token + "\r\n";
}

bool statusIs(const std::string& response, int code)
{
    return response.rfind("HTTP/1.1 " + std::to_string(code) + " ", 0) == 0;
}

} // namespace

HCS_TEST(rest_health_is_public_and_local_only)
{
    const auto config = configWithToken("secret");
    const std::string answer =
        hcs::rest::handleRequest("GET", "/api/v1/health", "", "", config);
    CHECK(statusIs(answer, 200));
    CHECK_MSG(answer.find("\"local_only\":true") != std::string::npos, answer);
    CHECK_MSG(answer.find("X-Content-Type-Options: nosniff") != std::string::npos, answer);
}

HCS_TEST(rest_requires_random_bearer_token)
{
    const std::string token = hcs::rest::generateToken();
    CHECK_EQ(token.size(), std::size_t{64});
    CHECK_MSG(token != hcs::rest::generateToken(), "tokens must be unique per process");
    CHECK(hcs::rest::constantTimeEquals(token, token));
    CHECK(!hcs::rest::constantTimeEquals(token, token.substr(1)));
    std::string mutated = token;
    mutated[0] = mutated[0] == '0' ? '1' : '0';
    CHECK(!hcs::rest::constantTimeEquals(token, mutated));

    const auto config = configWithToken(token);
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version", "", "", config), 401));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            authHeader(token.substr(0, 63)) + "X", "", config),
                   401));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version", authHeader(token), "",
                                            config),
                   200));
}

HCS_TEST(rest_scoped_bearer_roles)
{
    const auto config = configWithToken("secret");
    CHECK_EQ(hcs::rest::tokenRoleRank("Bearer read:secret", "secret"), 0);
    CHECK_EQ(hcs::rest::tokenRoleRank("Bearer inference:secret", "secret"), 1);
    CHECK_EQ(hcs::rest::tokenRoleRank("Bearer admin:secret", "secret"), 2);
    CHECK_EQ(hcs::rest::tokenRoleRank("Bearer secret", "secret"), 2);
    CHECK_EQ(hcs::rest::tokenRoleRank("Bearer read:wrong", "secret"), -1);
    CHECK_EQ(hcs::rest::tokenRoleRank("Bearer unknown:secret", "secret"), -1);
    CHECK_EQ(hcs::rest::tokenRoleRank("Bearer read:secret:extra", "secret"), -1);

    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            authHeader("read:secret"), "", config),
                   200));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/version",
                                            authHeader("read:secret"), "{}", config),
                   403));
    CHECK(!statusIs(hcs::rest::handleRequest("POST", "/api/v1/version",
                                             authHeader("inference:secret"), "{}", config),
                    403));
    CHECK(statusIs(hcs::rest::handleRequest("DELETE", "/api/v1/version",
                                            authHeader("inference:secret"), "", config),
                   403));
}

HCS_TEST(rest_dllm_canvas_is_same_origin_and_synthetic)
{
    const auto config = configWithToken("secret");
    const auto frames = hcs::rest::handleRequest("GET", "/api/v1/dllm/frames",
                                                  authHeader("read:secret"), "", config);
    CHECK(statusIs(frames, 200));
    CHECK(frames.find("\"synthetic\":true") != std::string::npos);
    CHECK(frames.find("\"step\":8") != std::string::npos);
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/dllm/frames", "", "", config),
                   401));

    const auto page = hcs::rest::handleRequest("GET", "/ui/canvas", "", "", config);
    CHECK(statusIs(page, 200));
    CHECK(page.find("/api/v1/dllm/frames") != std::string::npos);
    CHECK(page.find("secret") != std::string::npos);
    CHECK(page.find("synthetic") != std::string::npos);
    CHECK(page.find("http://") == std::string::npos);
    CHECK(page.find("https://") == std::string::npos);
}

HCS_TEST(rest_rejects_cross_origin_oversized_and_traversal)
{
    const auto config = configWithToken("token");
    const std::string tokenHeader = authHeader("token");
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            tokenHeader + "Origin: http://evil.example\r\n", "",
                                            config),
                   403));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            tokenHeader + "Origin: http://localhost:3000\r\n", "",
                                            config),
                   200));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/version", tokenHeader,
                                            std::string(hcs::rest::kMaxRequestBytes + 1, 'x'),
                                            config),
                   413));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/../secret", tokenHeader, "",
                                            config),
                   400));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version\\evil", tokenHeader, "",
                                            config),
                   400));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/nope", tokenHeader, "", config),
                   404));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/jobs/compute", tokenHeader, "{}",
                                            config),
                   404));
}

/* HTTP header field names are case-insensitive (RFC 9110). A case-sensitive lookup let a
 * lowercase "origin:" slip past the cross-origin guard and rejected a valid uppercase
 * "AUTHORIZATION:" header. */
HCS_TEST(rest_header_names_are_case_insensitive_for_security_checks)
{
    const auto config = configWithToken("token");
    const std::string tokenHeader = authHeader("token");
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            tokenHeader + "origin: http://evil.example\r\n", "",
                                            config),
                   403));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            tokenHeader + "ORIGIN: http://evil.example\r\n", "",
                                            config),
                   403));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            "AUTHORIZATION: Bearer token\r\n", "", config),
                   200));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            "authorization: Bearer token\r\n", "", config),
                   200));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            tokenHeader + "origin: http://localhost:3000\r\n", "",
                                            config),
                   200));
}

/* The Origin guard is defense against browser-driven localhost attacks. A prefix-only
 * comparison accepted userinfo tricks and non-numeric/out-of-range ports, and rejected a
 * valid uppercase scheme. */
HCS_TEST(rest_origin_requires_well_formed_local_url)
{
    const auto config = configWithToken("token");
    const std::string tokenHeader = authHeader("token");
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            tokenHeader + "Origin: http://localhost:80@evil.example\r\n",
                                            "", config), 403));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            tokenHeader + "Origin: http://127.0.0.1:1@evil.example\r\n",
                                            "", config), 403));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            tokenHeader + "Origin: http://localhost:notaport\r\n",
                                            "", config), 403));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            tokenHeader + "Origin: http://localhost:99999\r\n",
                                            "", config), 403));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            tokenHeader + "Origin: http://localhost:3000\r\n",
                                            "", config), 200));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version",
                                            tokenHeader + "HTTP://LOCALHOST:3000\r\n",
                                            "", config), 200));
}

HCS_TEST(rest_rejects_oversized_request_target)
{
    const auto config = configWithToken("token");
    const std::string longTarget = "/api/v1/version?" + std::string(9000, 'a');
    CHECK(statusIs(hcs::rest::handleRequest("GET", longTarget, authHeader("token"), "", config),
                   400));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/version", authHeader("token"), "",
                                           config), 200));
}

/* A malformed JSON body must be rejected before settings are partially applied. */
HCS_TEST(rest_rejects_malformed_settings_json)
{
    const auto config = configWithToken("token");
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/settings", authHeader("token"),
                                            "{\"theme\":\"dark\"", config), 400));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/settings", authHeader("token"),
                                            "{\"theme\":\"dark\",\"api_port\":8711}", config),
                   200));
}

HCS_TEST(rest_returns_real_runtime_data)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_CPU)) {
        hcstest::reportSkip("no CPU device available");
        return;
    }
    const auto config = configWithToken("token");
    const std::string headers = authHeader("token");
    const std::string devices =
        hcs::rest::handleRequest("GET", "/api/v1/devices", headers, "", config);
    CHECK(statusIs(devices, 200));
    CHECK_MSG(devices.find("\"devices\":[") != std::string::npos, devices);
    CHECK_MSG(devices.find("CPU") != std::string::npos, devices);

    const std::string budget =
        hcs::rest::handleRequest("GET", "/api/v1/memory/budget", headers, "", config);
    CHECK(statusIs(budget, 200));
    CHECK_MSG(budget.find("heap_bytes") != std::string::npos, budget);
}

HCS_TEST(rest_compatibility_endpoint_is_authenticated_and_static)
{
    const auto config = configWithToken("token");
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/compatibility", "", "", config),
                   401));
    const std::string answer = hcs::rest::handleRequest(
        "GET", "/api/v1/compatibility", authHeader("token"), "", config);
    CHECK(statusIs(answer, 200));
    CHECK_MSG(answer.find("supported_subset") != std::string::npos, answer);
    CHECK_MSG(answer.find("cubin_sass_execution") != std::string::npos, answer);
    CHECK_MSG(answer.find("not NVIDIA CUDA") != std::string::npos, answer);
}

HCS_TEST(rest_translation_scan_is_authenticated_and_memory_only)
{
    const auto config = configWithToken("secret");
    const std::string source = "#include <cuda_runtime.h>\n"
                               "__global__ void k(float* a) { atomicAdd(&a[0], 1.0f); }\n";
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/translation/scan", "", source, config),
                   401));
    const std::string answer = hcs::rest::handleRequest(
        "POST", "/api/v1/translation/scan", authHeader("secret"), source, config);
    CHECK(statusIs(answer, 200));
    CHECK_MSG(answer.find("\"classification\":\"unsupported\"") != std::string::npos, answer);
    CHECK_MSG(answer.find("\"translated\":0") != std::string::npos, answer);
    const std::string empty =
        hcs::rest::handleRequest("POST", "/api/v1/translation/scan", authHeader("secret"), "",
                                 config);
    CHECK(statusIs(empty, 400));
}

/* The scan endpoint must keep the shared guards: no path traversal in the target, no
 * cross-origin browser call and no oversized body can reach the scanner. */
HCS_TEST(rest_translation_scan_keeps_shared_security_guards)
{
    const auto config = configWithToken("secret");
    const std::string source = "__global__ void k(float* a) { a[0] = 1.0f; }\n";

    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/translation/../scan",
                                           authHeader("secret"), source, config),
                   400));
    CHECK(statusIs(hcs::rest::handleRequest(
                       "POST", "/api/v1/translation/scan",
                       authHeader("secret") + "Origin: http://evil.example\r\n", source, config),
                   403));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/translation/scan",
                                           authHeader("secret"),
                                           std::string(64 * 1024 + 1, 'a'), config),
                   413));
}

HCS_TEST(rest_serves_self_contained_local_ui)
{
    hcs::rest::RestConfig config;
    config.token = "ui-token";
    const std::string page =
        hcs::rest::handleRequest("GET", "/ui/", "", "", config);
    CHECK(page.rfind("HTTP/1.1 200 ", 0) == 0);
    CHECK_MSG(page.find("Content-Type: text/html") != std::string::npos, page);
    CHECK_MSG(page.find("HCSUDA") != std::string::npos, page);
    CHECK_MSG(page.find("ui-token") != std::string::npos, "token must be embedded for same-origin use");
    CHECK_MSG(page.find("http://") == std::string::npos, "no remote resources");
    CHECK_MSG(page.find("Not exposed by this driver/API") != std::string::npos,
              "unavailable metrics must be marked explicitly");
    CHECK_MSG(page.find("Models (local catalog)") != std::string::npos, page);
    CHECK_MSG(page.find("/api/v1/models") != std::string::npos,
              "model section must call the real endpoint");
    CHECK_MSG(page.find("function esc(") != std::string::npos,
              "catalog values must be HTML-escaped before insertion");
    CHECK_MSG(page.find("<h2>About</h2>") != std::string::npos, page);
    CHECK_MSG(page.find("not affiliated with") != std::string::npos, page);
}

HCS_TEST(rest_model_inspect_is_authenticated_and_path_scoped)
{
    hcs::rest::RestConfig config;
    config.token = "token";
    const auto settingsDir = std::filesystem::temp_directory_path() / "hcsuda-rest-inspect-settings";
    const auto modelDir = std::filesystem::temp_directory_path() / "hcsuda-rest-inspect-models";
    std::filesystem::remove_all(settingsDir);
    std::filesystem::remove_all(modelDir);
    std::filesystem::create_directories(modelDir);
    config.settingsDir = settingsDir.string();
    const std::string headers = authHeader("token") + "Content-Type: application/json\r\n";

    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/models/inspect", "", "", config), 401));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/models/inspect", authHeader("token"), "",
                                            config), 409));
    const std::string set = hcs::rest::handleRequest(
        "POST", "/api/v1/settings", headers,
        "{\"model_dir\":\"" + modelDir.generic_string() + "\"}", config);
    CHECK(statusIs(set, 200));

    const char ggufHeader[24] = {'G','G','U','F', 3,0,0,0, 0,0,0,0,0,0,0,0,
                                 0,0,0,0,0,0,0,0};
    { std::ofstream file(modelDir / "test.gguf", std::ios::binary);
      file.write(ggufHeader, sizeof(ggufHeader)); }
    const std::string answer =
        hcs::rest::handleRequest("GET", "/api/v1/models/inspect", authHeader("token"), "", config);
    CHECK(statusIs(answer, 200));
    CHECK_MSG(answer.find("\"count\":1") != std::string::npos, answer);
    CHECK_MSG(answer.find("\"status\":\"ok\"") != std::string::npos, answer);
    CHECK_MSG(answer.find("\"runnable\":false") != std::string::npos, answer);
    std::filesystem::remove_all(settingsDir);
    std::filesystem::remove_all(modelDir);
}
HCS_TEST(rest_settings_roundtrip_and_validation)
{
    hcs::rest::RestConfig config;
    config.token = "token";
    config.settingsDir = (std::filesystem::temp_directory_path() / "hcsuda-rest-settings-test").string();
    std::filesystem::remove_all(config.settingsDir);
    const std::string headers = authHeader("token") + "Content-Type: application/json\r\n";

    const std::string initial = hcs::rest::handleRequest("GET", "/api/v1/settings", headers, "", config);
    CHECK(statusIs(initial, 200));
    CHECK_MSG(initial.find("\"api_port\":8710") != std::string::npos, initial);

    const std::string update = hcs::rest::handleRequest(
        "POST", "/api/v1/settings", headers, "{\"theme\":\"light\",\"cpu_threads\":6}", config);
    CHECK(statusIs(update, 200));
    CHECK_MSG(update.find("\"theme\":\"light\"") != std::string::npos, update);
    CHECK_MSG(update.find("\"cpu_threads\":6") != std::string::npos, update);

    const std::string bad = hcs::rest::handleRequest(
        "POST", "/api/v1/settings", headers, "{\"api_port\":80}", config);
    CHECK(statusIs(bad, 400));

    const std::string reset = hcs::rest::handleRequest(
        "POST", "/api/v1/settings/reset", headers, "", config);
    CHECK(statusIs(reset, 200));
    CHECK_MSG(reset.find("\"theme\":\"dark\"") != std::string::npos, reset);
}

HCS_TEST(rest_setup_status_and_run)
{
    hcs::rest::RestConfig config;
    config.token = "token";
    config.settingsDir = (std::filesystem::temp_directory_path() / "hcsuda-rest-setup-test").string();
    std::filesystem::remove_all(config.settingsDir);
    const std::string headers = authHeader("token") + "Content-Type: application/json\r\n";

    /* Status reports real component state, never a hardcoded ok. */
    const std::string status = hcs::rest::handleRequest(
        "GET", "/api/v1/setup/status", headers, "", config);
    CHECK(statusIs(status, 200));
    CHECK_MSG(status.find("\"settings_ok\":true") != std::string::npos, status);
    CHECK_MSG(status.find("\"runtime_ok\":") != std::string::npos, status);
    CHECK_MSG(status.find("\"reasons\":[") != std::string::npos, status);
    /* A fresh store has no model dir configured, so the reason list is non-empty. */
    CHECK_MSG(status.find("\"model_dir_configured\":false") != std::string::npos, status);
    CHECK_MSG(status.find("\"ok\":false") != std::string::npos, status);

    /* Run performs the safe repair path and reports its actions. */
    const std::string run = hcs::rest::handleRequest(
        "POST", "/api/v1/setup/run", headers, "{}", config);
    CHECK(statusIs(run, 200));
    CHECK_MSG(run.find("\"ok\":true") != std::string::npos, run);
    CHECK_MSG(run.find("\"directories_created\":") != std::string::npos, run);

    /* Wrong method and malformed body fail closed. */
    const std::string wrongMethod = hcs::rest::handleRequest(
        "GET", "/api/v1/setup/run", headers, "", config);
    CHECK(statusIs(wrongMethod, 404));
    const std::string badBody = hcs::rest::handleRequest(
        "POST", "/api/v1/setup/run", headers, "[1,2]", config);
    CHECK(statusIs(badBody, 400));
    CHECK_MSG(badBody.find("invalid_json") != std::string::npos, badBody);

    /* Without a token the status endpoint is not exposed. */
    const std::string unauthorized = hcs::rest::handleRequest(
        "GET", "/api/v1/setup/status", "", "", config);
    CHECK(statusIs(unauthorized, 401));
}

HCS_TEST(rest_hf_catalog_fail_closed)
{
    hcs::rest::RestConfig config;
    config.token = "token";
    const std::string headers = authHeader("token") + "Content-Type: application/json\r\n";

    /* Search without a query is a client error, not a network attempt. */
    const std::string noQuery = hcs::rest::handleRequest(
        "GET", "/api/v1/models/hf/search", headers, "", config);
    CHECK(statusIs(noQuery, 400));
    CHECK_MSG(noQuery.find("missing_query") != std::string::npos, noQuery);

    /* Tree without a repo is a client error. */
    const std::string noRepo = hcs::rest::handleRequest(
        "GET", "/api/v1/models/hf/tree", headers, "", config);
    CHECK(statusIs(noRepo, 400));
    CHECK_MSG(noRepo.find("missing_repo") != std::string::npos, noRepo);

    /* Resolve without any selector is a client error. */
    const std::string noSelector = hcs::rest::handleRequest(
        "POST", "/api/v1/models/hf/resolve", headers, "{\"repo\":\"a/b\"}", config);
    CHECK(statusIs(noSelector, 502));
    CHECK_MSG(noSelector.find("selector") != std::string::npos ||
                  noSelector.find("catalog") != std::string::npos,
              noSelector);

    /* Resolve with two selectors is a client error. */
    const std::string twoSelectors = hcs::rest::handleRequest(
        "POST", "/api/v1/models/hf/resolve", headers,
        "{\"repo\":\"a/b\",\"quant\":\"Q4_K_M\",\"all\":true}", config);
    CHECK(statusIs(twoSelectors, 502));

    /* Non-object body fails closed before any network access. */
    const std::string badBody = hcs::rest::handleRequest(
        "POST", "/api/v1/models/hf/resolve", headers, "[1,2]", config);
    CHECK(statusIs(badBody, 400));

    /* Without a token none of the catalog endpoints is exposed. */
    const std::string unauthorized = hcs::rest::handleRequest(
        "GET", "/api/v1/models/hf/search?q=x", "", "", config);
    CHECK(statusIs(unauthorized, 401));
}

HCS_TEST(rest_download_jobs_fail_closed)
{
    hcs::rest::RestConfig config;
    config.token = "token";
    const std::string headers = authHeader("token") + "Content-Type: application/json\r\n";

    /* Without a configured job queue the endpoints stay hidden. */
    const std::string noQueue = hcs::rest::handleRequest(
        "POST", "/api/v1/models/hf/download", headers,
        "{\"repo\":\"a/b\",\"file\":\"m.gguf\",\"confirm\":true}", config);
    CHECK(statusIs(noQueue, 404));

    /* Missing confirm is rejected before any queue interaction. */
    hcs::service::DownloadJobs jobs;
    hcs::service::DownloadJobs::StartConfig dc;
    dc.pythonExe = "python";
    dc.helperScript = "scripts/hcs_hf_download.py";
    dc.modelDir = std::filesystem::temp_directory_path().string();
    jobs.configure(dc);
    config.downloadJobs = &jobs;

    const std::string noConfirm = hcs::rest::handleRequest(
        "POST", "/api/v1/models/hf/download", headers,
        "{\"repo\":\"a/b\",\"file\":\"m.gguf\"}", config);
    CHECK(statusIs(noConfirm, 400));
    CHECK_MSG(noConfirm.find("confirm_required") != std::string::npos, noConfirm);

    /* Path traversal in file or repo fails closed. */
    const std::string traversal = hcs::rest::handleRequest(
        "POST", "/api/v1/models/hf/download", headers,
        "{\"repo\":\"a/b\",\"file\":\"../escape.gguf\",\"confirm\":true}", config);
    CHECK(statusIs(traversal, 400));

    /* Oversized expected bytes fail closed. */
    const std::string oversized = hcs::rest::handleRequest(
        "POST", "/api/v1/models/hf/download", headers,
        "{\"repo\":\"a/b\",\"file\":\"m.gguf\",\"confirm\":true,\"bytes\":9000000000000000}",
        config);
    CHECK(statusIs(oversized, 400));

    /* V29-006: revision and SHA-256 are fail-closed validated. */
    const std::string badRevision = hcs::rest::handleRequest(
        "POST", "/api/v1/models/hf/download", headers,
        "{\"repo\":\"a/b\",\"file\":\"m.gguf\",\"confirm\":true,\"revision\":\"../bad\"}", config);
    CHECK(statusIs(badRevision, 400));
    const std::string badSha = hcs::rest::handleRequest(
        "POST", "/api/v1/models/hf/download", headers,
        "{\"repo\":\"a/b\",\"file\":\"m.gguf\",\"confirm\":true,\"sha256\":\"nope\"}", config);
    CHECK(statusIs(badSha, 400));

    /* Valid submission is accepted (202) and the job stays queued without
       network progress because the repo/file reference is synthetic. */
    const std::string ok = hcs::rest::handleRequest(
        "POST", "/api/v1/models/hf/download", headers,
        "{\"repo\":\"local/synthetic\",\"file\":\"never-downloaded.gguf\",\"confirm\":true,\"bytes\":1048576,\"revision\":\"abc123\",\"sha256\":\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\"}",
        config);
    CHECK(statusIs(ok, 202));
    const size_t idPos = ok.find("\"id\":");
    CHECK_MSG(idPos != std::string::npos, ok.c_str());
    const uint64_t jobId = std::strtoull(ok.c_str() + idPos + 5, nullptr, 10);
    CHECK(jobId > 0);
    const std::string status = hcs::rest::handleRequest(
        "GET", "/api/v1/models/hf/download/" + std::to_string(jobId), headers, "", config);
    CHECK(statusIs(status, 200));
    CHECK_MSG(status.find("\"repo\":\"local/synthetic\"") != std::string::npos, status.c_str());
    CHECK_MSG(status.find("\"revision\":\"abc123\"") != std::string::npos, status.c_str());
    CHECK_MSG(status.find("\"sha256\":\"aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\"") !=
              std::string::npos, status.c_str());

    /* Cancel is accepted for a queued/running job; second cancel is terminal.
       On non-Windows the worker fails unsupported jobs immediately, so the
       first cancel may legitimately race to terminal (409) — accept either,
       but the second cancel is always terminal. */
    const std::string cancelled = hcs::rest::handleRequest(
        "DELETE", "/api/v1/models/hf/download/" + std::to_string(jobId), headers, "", config);
    CHECK(statusIs(cancelled, 202) || statusIs(cancelled, 409));
    const std::string cancelledAgain = hcs::rest::handleRequest(
        "DELETE", "/api/v1/models/hf/download/" + std::to_string(jobId), headers, "", config);
    CHECK(statusIs(cancelledAgain, 409));

    /* Unknown id is 404; malformed id is 400. */
    const std::string unknown = hcs::rest::handleRequest(
        "GET", "/api/v1/models/hf/download/999999", headers, "", config);
    CHECK(statusIs(unknown, 404));
    const std::string malformed = hcs::rest::handleRequest(
        "GET", "/api/v1/models/hf/download/abc", headers, "", config);
    CHECK(statusIs(malformed, 400));

    /* Unauthenticated access stays blocked. */
    const std::string unauthorized = hcs::rest::handleRequest(
        "GET", "/api/v1/models/hf/download/1", "", "", config);
    CHECK(statusIs(unauthorized, 401));
}

HCS_TEST(rest_rate_limits_requests_per_process)
{
    hcs::rest::RateLimitState state;
    const auto now = std::chrono::steady_clock::now();
    for (uint32_t i = 0; i < hcs::rest::kRateLimitMaxRequests; ++i) {
        CHECK(hcs::rest::rateLimitAllows(&state, now));
    }
    CHECK(!hcs::rest::rateLimitAllows(&state, now));
    CHECK(hcs::rest::rateLimitAllows(
        &state, now + std::chrono::seconds(hcs::rest::kRateLimitWindowSeconds)));
    CHECK(hcs::rest::rateLimitAllows(nullptr, now)); /* pure callers stay unlimited */

    hcs::rest::RateLimitState exhausted;
    for (uint32_t i = 0; i < hcs::rest::kRateLimitMaxRequests; ++i) {
        (void)hcs::rest::rateLimitAllows(&exhausted, now);
    }
    const auto config = configWithToken("token");
    const std::string limited = hcs::rest::handleRequest(
        "GET", "/api/v1/version", authHeader("token"), "", config, &exhausted);
    CHECK(statusIs(limited, 429));
    CHECK_MSG(limited.find("rate_limited") != std::string::npos, limited);

    const std::string health =
        hcs::rest::handleRequest("GET", "/api/v1/health", "", "", config, &exhausted);
    CHECK(statusIs(health, 200)); /* monitoring stays available */
}

HCS_TEST(rest_models_endpoint_returns_safe_metadata)
{
    auto config = configWithToken("token");
    const auto unique = std::chrono::steady_clock::now().time_since_epoch().count();
    config.settingsDir = (std::filesystem::temp_directory_path() /
                          ("hcsuda-rest-models-" + std::to_string(unique)))
                             .string();
    const std::string answer =
        hcs::rest::handleRequest("GET", "/api/v1/models", authHeader("token"), "", config);
    CHECK(statusIs(answer, 200));
    CHECK_MSG(answer.find("\"configured\":false") != std::string::npos, answer);
    CHECK_MSG(answer.find("\"models\":[]") != std::string::npos, answer);
    CHECK_MSG(answer.find("path") == std::string::npos, "no filesystem paths must be exposed");
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/models", "", "", config), 401));
}

/* Fail-closed contract: an unconfigured (empty) token must never expose authenticated
 * endpoints. Before this guard, `if (!config.token.empty())` skipped authentication
 * entirely and every protected route answered 200 without a bearer token. */
HCS_TEST(rest_empty_token_fails_closed)
{
    hcs::rest::RestConfig config;   /* token intentionally left empty */
    const std::string noAuth =
        hcs::rest::handleRequest("GET", "/api/v1/devices", "", "", config);
    CHECK(statusIs(noAuth, 401));
    const std::string bearer =
        hcs::rest::handleRequest("GET", "/api/v1/devices", authHeader(""), "", config);
    CHECK(statusIs(bearer, 401));
    /* Health stays reachable before the auth gate so monitoring still works. */
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/health", "", "", config), 200));
}

HCS_TEST(rest_studio_tts_validates_auth_and_allowlist)
{
    const auto config = configWithToken("token");
    const std::string auth = authHeader("token");
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/studio/tts", "",
                                            "{\"text\":\"hi\"}", config),
                   401));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/studio/tts", auth,
                                            "{broken", config),
                   400));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/studio/tts", auth,
                                            "{\"voice\":\"../evil\"}", config),
                   400));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/studio/tts", auth,
                                            "{\"text\":\"\"}", config),
                   400));
}

HCS_TEST(rest_visuals_frame_renders_live_compute_pixels)
{
    const auto config = configWithToken("token");
    const std::string auth = authHeader("token");
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/visuals/frame", "",
                                            "{\"width\":64,\"height\":64}", config),
                   401));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/visuals/frame", auth,
                                            "{\"width\":4096,\"height\":64}", config),
                   400));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/visuals/frame", auth,
                                            "{\"width\":64,\"height\":64,\"backend\":\"bogus\"}", config),
                   400));

    HCS_REQUIRE_OK(hcsInit(nullptr));
    const std::string ok = hcs::rest::handleRequest(
        "POST", "/api/v1/visuals/frame", auth,
        "{\"width\":64,\"height\":48,\"time\":1.5,\"mode\":1,\"backend\":\"cpu\"}", config);
    CHECK(statusIs(ok, 200));
    CHECK_MSG(ok.find("\"backend\":\"cpu\"") != std::string::npos, ok);
    CHECK_MSG(ok.find("\"rgba_base64\":\"") != std::string::npos, ok);
    CHECK_MSG(ok.find("\"mpixels_per_sec\":") != std::string::npos, ok);
    hcsShutdown();
}

HCS_TEST(rest_ide_jev_and_agent_stream_contract)
{
    const auto config = configWithToken("token");
    const std::string auth = authHeader("token");
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/ide/tree", "", "", config), 401));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/ide/tree", auth, "", config), 200));

    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/jev/triage", "",
                                            "{\"prompt\":\"hi\"}", config), 401));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/jev/triage", auth,
                                            "{bad", config), 400));
    const std::string jev = hcs::rest::handleRequest(
        "POST", "/api/v1/jev/triage", auth,
        "{\"prompt\":\"Build SHWTY Mobile Android APK over LAN\",\"mode\":\"choice\"}", config);
    CHECK(statusIs(jev, 200));
    CHECK_MSG(jev.find("shwty_mobile_lan_steering") != std::string::npos, jev);

    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/agent/stream", "",
                                            "{\"prompt\":\"hi\"}", config), 401));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/agent/stream", auth,
                                            "{\"prompt\":\"\"}", config), 400));
    HCS_REQUIRE_OK(hcsInit(nullptr));
    const std::string sse = hcs::rest::handleRequest(
        "POST", "/api/v1/agent/stream", auth,
        "{\"prompt\":\"dark cyberpunk glass rack\",\"mode\":\"prompter\",\"lang\":\"de\"}", config);
    CHECK(statusIs(sse, 200));
    CHECK_MSG(sse.find("Content-Type: text/event-stream") != std::string::npos, sse);
    CHECK_MSG(sse.find("event: jev") != std::string::npos, sse);
    CHECK_MSG(sse.find("event: thought") != std::string::npos, sse);
    CHECK_MSG(sse.find("event: tool_call") != std::string::npos, sse);
    CHECK_MSG(sse.find("event: token") != std::string::npos, sse);
    CHECK_MSG(sse.find("event: rsi") != std::string::npos, sse);
    CHECK_MSG(sse.find("event: done") != std::string::npos, sse);
    hcsShutdown();
}

HCS_TEST(rest_sd_turbo_vlm_sort_and_rsi_contract)
{
    const auto config = configWithToken("token");
    const std::string auth = authHeader("token");
    const std::string tp = hcs::rest::handleRequest(
        "POST", "/api/v1/studio/sd-turbo-prompt", auth,
        "{\"prompt\":\"minimalist desk workstation\"}", config);
    CHECK(statusIs(tp, 200));
    CHECK_MSG(tp.find("\"cfg_scale\":1.0") != std::string::npos, tp);

    const std::string vsAcc = hcs::rest::handleRequest(
        "POST", "/api/v1/vlm/sort", auth,
        "{\"prompt\":\"good\",\"sharpness\":0.92,\"alignment\":0.90,\"min_score\":0.70}", config);
    CHECK(statusIs(vsAcc, 200));
    CHECK_MSG(vsAcc.find("\"verdict\":\"accept\"") != std::string::npos, vsAcc);

    const std::string vsRej = hcs::rest::handleRequest(
        "POST", "/api/v1/vlm/sort", auth,
        "{\"prompt\":\"blurry\",\"sharpness\":0.20,\"alignment\":0.30,\"min_score\":0.70}", config);
    CHECK(statusIs(vsRej, 200));
    CHECK_MSG(vsRej.find("\"verdict\":\"reject\"") != std::string::npos, vsRej);

    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/rsi/cycle", auth,
                                            "{\"strategy\":\"bad\"}", config),
                   400));
    HCS_REQUIRE_OK(hcsInit(nullptr));
    const std::string rsi = hcs::rest::handleRequest(
        "POST", "/api/v1/rsi/cycle", auth, "{\"strategy\":\"ties\"}", config);
    CHECK(statusIs(rsi, 200));
    CHECK_MSG(rsi.find("\"merge_strategy\":\"ties\"") != std::string::npos, rsi);
    CHECK_MSG(rsi.find("\"scope\":\"bounded_synthetic_qlora_cycle\"") != std::string::npos, rsi);
    CHECK_MSG(rsi.find("\"promoted\":false") != std::string::npos, rsi);
    CHECK_MSG(rsi.find("\"promotion_reason\":\"synthetic_training_only\"") != std::string::npos, rsi);
    CHECK_MSG(rsi.find("\"initial_loss\":") != std::string::npos, rsi);
    CHECK_MSG(rsi.find("\"final_loss\":") != std::string::npos, rsi);
    CHECK_MSG(rsi.find("jev_score") == std::string::npos, rsi);
    hcsShutdown();
}

/* The Auto-RSI toggle must actually drive the agent stream, not merely persist. */
HCS_TEST(rest_auto_rsi_toggle_drives_agent_stream)
{
    const auto tmp = std::filesystem::temp_directory_path() /
                     ("hcs-rsi-settings-" + hcs::rest::generateToken().substr(0, 12));
    std::filesystem::create_directories(tmp);
    hcs::rest::RestConfig config;
    config.token = "token";
    config.settingsDir = tmp.string();
    const std::string auth = authHeader("token");

    HCS_REQUIRE_OK(hcsInit(nullptr));
    const std::string off = hcs::rest::handleRequest(
        "POST", "/api/v1/agent/stream", auth, "{\"prompt\":\"who are you\"}", config);
    CHECK(statusIs(off, 200));
    CHECK_MSG(off.find("event: rsi") != std::string::npos, off);
    CHECK_MSG(off.find("\"enabled\":false") != std::string::npos, off);

    const std::string saved = hcs::rest::handleRequest(
        "POST", "/api/v1/settings", auth, "{\"auto_rsi_after_task\":true}", config);
    CHECK(statusIs(saved, 200));
    const std::string on = hcs::rest::handleRequest(
        "POST", "/api/v1/agent/stream", auth, "{\"prompt\":\"who are you\"}", config);
    CHECK(statusIs(on, 200));
    CHECK_MSG(on.find("\"enabled\":true") != std::string::npos, on);
    CHECK_MSG(on.find("\"cycle_ok\":true") != std::string::npos, on);
    CHECK_MSG(on.find("\"promoted\":false") != std::string::npos, on);
    CHECK_MSG(on.find("\"promotion_reason\":\"synthetic_training_only\"") != std::string::npos, on);

    hcsShutdown();
    std::filesystem::remove_all(tmp);
}

/* LAN mode is opt-in, pairing is the only pre-auth endpoint, and it stays closed by default. */
HCS_TEST(rest_mobile_pairing_and_lan_status)
{
    const auto localConfig = configWithToken("token");
    const std::string auth = authHeader("token");

    // Loopback default: no pairing endpoint, and status still requires the bearer token.
    CHECK(statusIs(hcs::rest::handleRequest(
                       "POST", "/api/v1/mobile/pair", "", "{\"code\":\"123456\"}", localConfig), 404));
    CHECK(statusIs(hcs::rest::handleRequest(
                       "GET", "/api/v1/mobile/status", "", "", localConfig), 401));

    hcs::rest::RestConfig lanConfig;
    lanConfig.token = "token";
    lanConfig.lanEnabled = true;
    lanConfig.pairingCode = "123456";

    CHECK(statusIs(hcs::rest::handleRequest(
                       "POST", "/api/v1/mobile/pair", "", "{\"code\":\"000000\"}", lanConfig), 401));
    CHECK(statusIs(hcs::rest::handleRequest(
                       "POST", "/api/v1/mobile/pair", "", "not json", lanConfig), 400));
    const std::string paired = hcs::rest::handleRequest(
        "POST", "/api/v1/mobile/pair", "", "{\"code\":\"123456\"}", lanConfig);
    CHECK(statusIs(paired, 200));
    CHECK_MSG(paired.find("\"token\":\"token\"") != std::string::npos, paired);

    HCS_REQUIRE_OK(hcsInit(nullptr));
    CHECK(statusIs(hcs::rest::handleRequest(
                       "GET", "/api/v1/mobile/status", "", "", lanConfig), 401));
    const std::string status = hcs::rest::handleRequest(
        "GET", "/api/v1/mobile/status", auth, "", lanConfig);
    CHECK(statusIs(status, 200));
    CHECK_MSG(status.find("\"enabled\":true") != std::string::npos, status);
    CHECK_MSG(status.find("\"pairing_required\":true") != std::string::npos, status);
    CHECK_MSG(status.find("\"device_count\":") != std::string::npos, status);

    // mobile/screen reuses the authenticated live visuals frame (no duplicate implementation).
    CHECK(statusIs(hcs::rest::handleRequest(
                       "POST", "/api/v1/mobile/screen", "", "{}", lanConfig), 401));
    const std::string screen = hcs::rest::handleRequest(
        "POST", "/api/v1/mobile/screen", auth, "{\"width\":32,\"height\":32}", lanConfig);
    CHECK(statusIs(screen, 200));
    CHECK_MSG(screen.find("\"rgba_base64\":") != std::string::npos, screen);
    hcsShutdown();
}

/* New V9.5 endpoints must fail closed on wrong methods, bad input and oversized bodies. */
HCS_TEST(rest_mobile_and_rsi_negative_bounds)
{
    hcs::rest::RestConfig lan;
    lan.token = "token";
    lan.lanEnabled = true;
    lan.pairingCode = "135790";
    const std::string auth = authHeader("token");

    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/mobile/status", auth, "{}", lan), 404));
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/rsi/cycle", auth, "", lan), 404));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/mobile/screen", auth,
                                            "{\"width\":9999,\"height\":9999}", lan),
                   400));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/mobile/pair", "", "[]", lan), 400));
    const std::string huge(70000, 'a');
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/mobile/pair", "",
                                            "{\"code\":\"" + huge + "\"}", lan),
                   413));
}

/* Phone frames are validated, recorded in process memory, and reported by status. */
HCS_TEST(rest_mobile_vision_accepts_and_records_frames)
{
    hcs::rest::MobileSession session;
    hcs::rest::RestConfig config;
    config.token = "token";
    config.lanEnabled = true;
    config.pairingCode = "135790";
    config.mobileSession = &session;
    const std::string auth = authHeader("token");
    const std::string png =
        "iVBORw0KGgoAAAANSUhEUgAAAAEAAAABCAYAAAAfFcSJAAAAC0lEQVR42mP8z8BQDwAEhQGAhKmMIQAAAABJRU5ErkJggg==";

    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/mobile/vision", "",
                                            "{\"image_base64\":\"" + png + "\"}", config),
                   401));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/mobile/vision", auth,
                                            "{\"image_base64\":\"!!!\"}", config),
                   400));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/mobile/vision", auth,
                                            "{\"image_base64\":\"QUJD\"}", config),
                   400));
    const std::string accepted = hcs::rest::handleRequest(
        "POST", "/api/v1/mobile/vision", auth,
        "{\"image_base64\":\"" + png + "\",\"label\":\"phone\"}", config);
    CHECK(statusIs(accepted, 200));
    CHECK_MSG(accepted.find("\"format\":\"png\"") != std::string::npos, accepted);
    CHECK_MSG(accepted.find("\"stored\":true") != std::string::npos, accepted);
    CHECK(session.has_frame);
    CHECK_MSG(session.format == "png", session.format);

    const std::string status = hcs::rest::handleRequest("GET", "/api/v1/mobile/status", auth, "", config);
    CHECK_MSG(status.find("\"received\":true") != std::string::npos, status);
    CHECK_MSG(status.find("\"label\":\"phone\"") != std::string::npos, status);

    // Agent SSE stream with include_mobile_frame attaches the bounded in-memory frame context.
    const std::string pinnedSse = hcs::rest::handleRequest(
        "POST", "/api/v1/agent/stream", auth,
        "{\"prompt\":\"inspect phone frame\",\"include_mobile_frame\":true}", config);
    CHECK(statusIs(pinnedSse, 200));
    CHECK_MSG(pinnedSse.find("\"include_mobile_frame\":true") != std::string::npos, pinnedSse);
    CHECK_MSG(pinnedSse.find("\"mobile_frame_attached\":true") != std::string::npos, pinnedSse);
    CHECK_MSG(pinnedSse.find(session.frame_id) != std::string::npos, pinnedSse);

    // Optional VLM analysis returns bounded status cleanly (either ok or structured unavailable).
    const std::string analyzed = hcs::rest::handleRequest(
        "POST", "/api/v1/mobile/vision", auth,
        "{\"image_base64\":\"" + png + "\",\"label\":\"vlm-test\",\"analyze\":true,\"prompt\":\"What color is this pixel?\"}",
        config);
    CHECK(statusIs(analyzed, 200));
    CHECK_MSG(analyzed.find("\"vlm_status\":\"") != std::string::npos, analyzed);
    CHECK_MSG(analyzed.find("\"vlm_status\":\"not_requested\"") == std::string::npos, analyzed);

    hcs::rest::RestConfig plain;
    plain.token = "token";
    const std::string noSession = hcs::rest::handleRequest("GET", "/api/v1/mobile/status", auth, "", plain);
    CHECK_MSG(noSession.find("\"received\":false") != std::string::npos, noSession);
}

/* Push-to-talk voice intake validates RIFF/WAVE PCM16 headers and fails closed on bad inputs. */
HCS_TEST(rest_mobile_voice_validates_and_handles_stt)
{
    hcs::rest::RestConfig config;
    config.token = "token";
    const std::string auth = authHeader("token");
    // 44-byte header + 6400 zero PCM bytes (200 ms 16 kHz mono PCM16) -> base64: 56 hdr chars + 8536 'A's = 8592 chars.
    const std::string wav200ms =
        std::string("UklGRiQZAABXQVZFZm10IBAAAAABAAEAgD4AAAB9AAACABAAZGF0YQAZ") +
        std::string(8536, 'A');

    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/mobile/voice", "",
                                            "{\"audio_wav_base64\":\"" + wav200ms + "\"}", config),
                   401));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/mobile/voice", auth,
                                            "{\"audio_wav_base64\":\"!!!\"}", config),
                   400));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/mobile/voice", auth,
                                            "{\"audio_wav_base64\":\"QUJD\"}", config),
                   400));
    // 0-sample WAV (44 bytes) must also fail closed with 400.
    CHECK(statusIs(hcs::rest::handleRequest(
                       "POST", "/api/v1/mobile/voice", auth,
                       "{\"audio_wav_base64\":\"UklGRiQAAABXQVZFZm10IBAAAAABAAEAgD4AAAB9AAACABAAZGF0YQAAAAA=\"}",
                       config),
                   400));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/mobile/voice", auth,
                                            "{\"audio_wav_base64\":\"" + wav200ms + "\",\"language\":\"xx\"}",
                                            config),
                   400));
    const std::string res = hcs::rest::handleRequest(
        "POST", "/api/v1/mobile/voice", auth,
        "{\"audio_wav_base64\":\"" + wav200ms + "\",\"language\":\"en\"}", config);
    CHECK_MSG(statusIs(res, 200) || statusIs(res, 409), res);
}

HCS_TEST(rest_v11_inference_contract_is_truthful)
{
    const auto config = configWithToken("token");
    const std::string auth = authHeader("token");
    CHECK(statusIs(hcs::rest::handleRequest("GET", "/api/v1/inference/adapters", "", "", config), 401));

    const std::string adapters =
        hcs::rest::handleRequest("GET", "/api/v1/inference/adapters", auth, "", config);
    CHECK(statusIs(adapters, 200));
    CHECK_MSG(adapters.find("\"count\":7") != std::string::npos, adapters);
    CHECK_MSG(adapters.find("\"name\":\"llama\"") != std::string::npos, adapters);
    CHECK_MSG(adapters.find("\"capability_supported\":false,\"supported\":false") != std::string::npos, adapters);
    CHECK_MSG(adapters.find("\"name\":\"loopcd-looped\"") != std::string::npos, adapters);
    CHECK_MSG(adapters.find("\"capability_supported\":true,\"supported\":false") != std::string::npos, adapters);
    CHECK_MSG(adapters.find("\"loopcd_eligible\":[]") != std::string::npos, adapters);
    CHECK_MSG(adapters.find("\"resolved\":{\"kind\":\"") != std::string::npos, adapters);
    CHECK_MSG(adapters.find("\"version\":\"unverified\"") != std::string::npos, adapters);
    CHECK_MSG(adapters.find("model has no exposed recurrent loop states") != std::string::npos, adapters);

    const std::string loopcd =
        hcs::rest::handleRequest("GET", "/api/v1/inference/loopcd", auth, "", config);
    CHECK(statusIs(loopcd, 200));
    CHECK_MSG(loopcd.find("\"supported\":false") != std::string::npos, loopcd);
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/inference/loopcd", auth, "{}", config), 409));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/inference/loopcd", auth, "[]", config), 400));
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/inference/loopcd", "", "{}", config), 401));

    const std::string rsi =
        hcs::rest::handleRequest("GET", "/api/v1/rsi/status", auth, "", config);
    CHECK(statusIs(rsi, 200));
    CHECK_MSG(rsi.find("v11_integrity") != std::string::npos, rsi);
    CHECK(statusIs(hcs::rest::handleRequest("POST", "/api/v1/rsi/status", auth, "{}", config), 404));
}

HCS_TEST(rest_kernel_registry_is_authenticated_and_truthful)
{
    hcs::rest::RestConfig config;
    config.token = "token";
    const std::string headers = authHeader("token");

    const std::string unauthorized = hcs::rest::handleRequest(
        "GET", "/api/v1/kernels", "", "", config);
    CHECK(statusIs(unauthorized, 401));

    const std::string body = hcs::rest::handleRequest(
        "GET", "/api/v1/kernels", headers, "", config);
    CHECK(statusIs(body, 200));
    CHECK_MSG(body.find("\"count\":") != std::string::npos, body.c_str());
{
    const size_t pos = body.find("\"count\":") + 8;
    const int count = std::atoi(body.c_str() + pos);
    CHECK_MSG(count >= 30, body.c_str());
}
    CHECK_MSG(body.find("gemv_q8_0_f32") != std::string::npos, body.c_str());
    CHECK_MSG(body.find("dequant_f16_f32") != std::string::npos, body.c_str());
}