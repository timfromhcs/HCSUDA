#include "test_framework.h"
#include "test_helpers.h"

#include "api/mcp/mcp_server.h"

#include <string>

namespace {

std::string call(const std::string& method)
{
    return hcs::mcp::handle("{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"" + method + "\"}");
}

template <typename F>
bool withSession(F&& fn)
{
    testutil::DeviceSession session;
    if (!session.open(HCS_BACKEND_CPU)) {
        hcstest::reportSkip("no CPU device available");
        return true;
    }
    fn();
    return true;
}

} // namespace

HCS_TEST(mcp_initialize_negotiates_protocol)
{
    const std::string answer = call("initialize");
    CHECK_MSG(answer.find("\"jsonrpc\":\"2.0\"") != std::string::npos, answer);
    CHECK_MSG(answer.find("\"id\":7") != std::string::npos, answer);
    CHECK_MSG(answer.find(std::string("\"protocolVersion\":\"") + hcs::mcp::kProtocolVersion) !=
                  std::string::npos,
              answer);
    CHECK_MSG(answer.find("\"capabilities\":{\"tools\":{}}") != std::string::npos, answer);
}

HCS_TEST(mcp_notification_has_no_reply)
{
    CHECK(hcs::mcp::handle("{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}")
              .empty());
}

HCS_TEST(mcp_tools_list_exposes_only_safe_read_only_tools)
{
    const std::string answer = call("tools/list");
    CHECK_MSG(answer.find("hcsuda_status") != std::string::npos, answer);
    CHECK_MSG(answer.find("hcsuda_list_devices") != std::string::npos, answer);
    CHECK_MSG(answer.find("hcsuda_get_memory_budget") != std::string::npos, answer);
    CHECK_MSG(answer.find("hcsuda_get_diagnostics") != std::string::npos, answer);
    CHECK_MSG(answer.find("hcsuda_list_models") != std::string::npos, answer);
    CHECK_MSG(answer.find("hcsuda_get_compatibility_report") != std::string::npos, answer);
    CHECK_MSG(answer.find("hcsuda_inspect_model") != std::string::npos, answer);
    CHECK_MSG(answer.find("run_command") == std::string::npos, "no shell tool allowed");
    CHECK_MSG(answer.find("read_file") == std::string::npos, "no arbitrary file read");
    CHECK_MSG(answer.find("download") == std::string::npos, "no download tool");
}

HCS_TEST(mcp_tools_call_returns_real_runtime_data)
{
    withSession([]() {
        const std::string answer = hcs::mcp::handle(
            "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/call\",\"params\":"
            "{\"name\":\"hcsuda_status\",\"arguments\":{}}}");
        CHECK_MSG(answer.find("\"isError\":false") != std::string::npos, answer);
        CHECK_MSG(answer.find(HCS_PRODUCT_NAME) != std::string::npos, answer);
        CHECK_MSG(answer.find("device_count") != std::string::npos, answer);

        const std::string devices = hcs::mcp::handle(
            "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/call\",\"params\":"
            "{\"name\":\"hcsuda_list_devices\",\"arguments\":{}}}");
        CHECK_MSG(devices.find("CPU") != std::string::npos, devices);

        const std::string budgets = hcs::mcp::handle(
            "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\",\"params\":"
            "{\"name\":\"hcsuda_get_memory_budget\",\"arguments\":{}}}");
        CHECK_MSG(budgets.find("heap_bytes") != std::string::npos, budgets);
    });
}

HCS_TEST(mcp_compatibility_report_is_static_and_safe)
{
    const std::string answer = hcs::mcp::handle(
        "{\"jsonrpc\":\"2.0\",\"id\":5,\"method\":\"tools/call\",\"params\":"
        "{\"name\":\"hcsuda_get_compatibility_report\",\"arguments\":{}}}");
    CHECK_MSG(answer.find("\"isError\":false") != std::string::npos, answer);
    CHECK_MSG(answer.find("supported_subset") != std::string::npos, answer);
    CHECK_MSG(answer.find("shapes\\\":13") != std::string::npos,
              "the reported shape count must match the 13 documented CUDA-source shapes");
    CHECK_MSG(answer.find("cubin_sass_execution") != std::string::npos, answer);
    CHECK_MSG(answer.find("not NVIDIA CUDA") != std::string::npos, answer);
    CHECK_MSG(answer.find("\"code\":-32601") == std::string::npos,
              "tool must be registered, not rejected");
}

HCS_TEST(mcp_inspect_model_never_exposes_paths)
{
    const std::string answer = hcs::mcp::handle(
        "{\"jsonrpc\":\"2.0\",\"id\":6,\"method\":\"tools/call\",\"params\":"
        "{\"name\":\"hcsuda_inspect_model\",\"arguments\":{\"model_id\":\"missing\"}}}");
    CHECK_MSG(answer.find("\"isError\":false") != std::string::npos, answer);
    CHECK_MSG(answer.find("\\\"found\\\":false") != std::string::npos, answer);
    CHECK_MSG(answer.find("\"code\":-32601") == std::string::npos,
              "tool must be registered, not rejected");
    CHECK_MSG(answer.find(":\\\\") == std::string::npos, "no filesystem paths must be exposed");
}

HCS_TEST(mcp_list_models_returns_safe_metadata_only)
{
    const std::string answer = hcs::mcp::handle(
        "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"tools/call\",\"params\":"
        "{\"name\":\"hcsuda_list_models\",\"arguments\":{}}}");
    CHECK_MSG(answer.find("\"isError\":false") != std::string::npos, answer);
    CHECK_MSG(answer.find("configured") != std::string::npos, answer);
    CHECK_MSG(answer.find("models") != std::string::npos, answer);
    CHECK_MSG(answer.find("path") == std::string::npos, "no filesystem paths must be exposed");
    CHECK_MSG(answer.find("\"code\":-32601") == std::string::npos,
              "tool must be registered, not rejected");
}

/* A JSON-RPC 2.0 message must be a single JSON object carrying "jsonrpc":"2.0".
 * Without this guard a batch was silently dispatched as its first member and requests
 * with a missing/unknown version were accepted. */
HCS_TEST(mcp_rejects_batches_and_invalid_jsonrpc_version)
{
    const std::string batch = "[{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\"}]";
    const std::string answer = hcs::mcp::handle(batch);
    CHECK_MSG(answer.find("\"code\":-32600") != std::string::npos, answer);
    CHECK_MSG(answer.find("protocolVersion") == std::string::npos,
              "a batch must not be dispatched as a single request");

    const std::string missing = "{\"id\":7,\"method\":\"initialize\"}";
    CHECK_MSG(hcs::mcp::handle(missing).find("\"code\":-32600") != std::string::npos,
              "missing jsonrpc version must be rejected");
    const std::string wrong = "{\"jsonrpc\":\"1.0\",\"id\":7,\"method\":\"initialize\"}";
    CHECK_MSG(hcs::mcp::handle(wrong).find("\"code\":-32600") != std::string::npos,
              "wrong jsonrpc version must be rejected");
    const std::string trailing =
        "{\"jsonrpc\":\"2.0\",\"id\":7,\"method\":\"initialize\"} trailing";
    const std::string trailingReply = hcs::mcp::handle(trailing);
    CHECK_MSG(trailingReply.find("\"code\":-32600") != std::string::npos ||
                  trailingReply.find("\"code\":-32700") != std::string::npos,
              "trailing data must be rejected");
    CHECK_MSG(call("initialize").find("protocolVersion") != std::string::npos,
              "well-formed requests still work");
}

/* A malformed numeric id used to be echoed verbatim, producing a syntactically invalid
 * JSON reply ("id":-, "id":01, "id":1-2). Fail closed with a null id instead. */
HCS_TEST(mcp_rejects_malformed_request_ids)
{
    for (const char* rawId : {"-", "01", "1-2", "- 7"}) {
        const std::string request = std::string("{\"jsonrpc\":\"2.0\",\"id\":") + rawId +
                                    ",\"method\":\"initialize\"}";
        const std::string answer = hcs::mcp::handle(request);
        CHECK_MSG(answer.find("\"id\":null") != std::string::npos, answer);
    }
    CHECK_MSG(hcs::mcp::handle("{\"jsonrpc\":\"2.0\",\"id\":-7,\"method\":\"initialize\"}")
                  .find("\"id\":-7") != std::string::npos,
              "negative integer ids must still be echoed");
    CHECK_MSG(hcs::mcp::handle("{\"jsonrpc\":\"2.0\",\"id\":0,\"method\":\"initialize\"}")
                  .find("\"id\":0") != std::string::npos,
              "zero must still be echoed");
    const auto escaped = hcs::mcp::handle(
        R"({"jsonrpc":"2.0","id":"caf\u00e9","method":"initialize"})");
    CHECK_MSG(escaped.find(R"("id":"caf\u00e9")") != std::string::npos, escaped);
}

HCS_TEST(mcp_tools_call_validates_name_and_arguments_types)
{
    const std::string prefix = "{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\","
                               "\"params\":{\"name\":\"hcsuda_status\",";
    CHECK_MSG(hcs::mcp::handle(prefix + "\"arguments\":42}}")
                  .find("\"code\":-32602") != std::string::npos,
              "non-object arguments must be invalid params");
    CHECK_MSG(hcs::mcp::handle(prefix + "\"arguments\":[]}}")
                  .find("\"code\":-32602") != std::string::npos,
              "array arguments must be invalid params");
    CHECK_MSG(hcs::mcp::handle("{\"jsonrpc\":\"2.0\",\"id\":3,\"method\":\"tools/call\","
                               "\"params\":{\"name\":7,\"arguments\":{}}}")
                  .find("\"code\":-32602") != std::string::npos,
              "non-string tool name must be invalid params");
    CHECK_MSG(hcs::mcp::handle(prefix + "\"arguments\":{}}}")
                  .find("\"isError\":false") != std::string::npos,
              "a valid call must still succeed");
}

/* Keys inside params/arguments must not shadow top-level JSON-RPC fields or the tool name. */
HCS_TEST(mcp_ignores_nested_keys_outside_their_scope)
{
    const std::string nestedTool =
        "{\"jsonrpc\":\"2.0\",\"id\":4,\"method\":\"tools/call\",\"params\":"
        "{\"arguments\":{\"name\":\"hcsuda_get_compatibility_report\"},"
        "\"name\":\"hcsuda_status\"}}";
    const std::string toolAnswer = hcs::mcp::handle(nestedTool);
    CHECK_MSG(toolAnswer.find("device_count") != std::string::npos, toolAnswer);
    CHECK_MSG(toolAnswer.find("translation") == std::string::npos, toolAnswer);

    const std::string nestedMethod =
        "{\"jsonrpc\":\"2.0\",\"id\":5,\"params\":{\"arguments\":{\"method\":\"tools/list\"}},"
        "\"method\":\"initialize\"}";
    const std::string methodAnswer = hcs::mcp::handle(nestedMethod);
    CHECK_MSG(methodAnswer.find("protocolVersion") != std::string::npos, methodAnswer);
    CHECK_MSG(methodAnswer.find("\"tools\":[") == std::string::npos, methodAnswer);

    const std::string nestedId =
        "{\"jsonrpc\":\"2.0\",\"params\":{\"id\":\"spoof\"},\"id\":9,\"method\":\"initialize\"}";
    CHECK_MSG(hcs::mcp::handle(nestedId).find("\"id\":9") != std::string::npos,
              "a nested id must not replace the top-level request id");

    const std::string unrelatedObject =
        "{\"jsonrpc\":\"2.0\",\"id\":10,\"method\":\"tools/call\","
        "\"context\":{\"name\":\"hcsuda_get_compatibility_report\",\"arguments\":[]},"
        "\"params\":{\"name\":\"hcsuda_status\",\"arguments\":{}}}";
    const std::string scopedAnswer = hcs::mcp::handle(unrelatedObject);
    CHECK_MSG(scopedAnswer.find("device_count") != std::string::npos, scopedAnswer);

    const std::string inspect =
        "{\"jsonrpc\":\"2.0\",\"id\":11,\"method\":\"tools/call\","
        "\"context\":{\"model_id\":\"outside\"},"
        "\"params\":{\"name\":\"hcsuda_inspect_model\",\"arguments\":{}}}";
    const std::string inspectAnswer = hcs::mcp::handle(inspect);
    CHECK_MSG(inspectAnswer.find("model_id is required") != std::string::npos, inspectAnswer);
    CHECK_MSG(inspectAnswer.find("outside") == std::string::npos, inspectAnswer);
}

HCS_TEST(mcp_rejects_unknown_methods_and_tools)
{
    CHECK_MSG(call("no/such/method").find("\"code\":-32601") != std::string::npos,
              "unknown method must be -32601");
    const std::string unknownTool = hcs::mcp::handle(
        "{\"jsonrpc\":\"2.0\",\"id\":9,\"method\":\"tools/call\",\"params\":"
        "{\"name\":\"run_command\",\"arguments\":{}}}");
    CHECK_MSG(unknownTool.find("\"code\":-32601") != std::string::npos, unknownTool);
    CHECK_MSG(unknownTool.find("unknown tool") != std::string::npos, unknownTool);
}

HCS_TEST(mcp_rejects_malformed_and_oversized_messages)
{
    CHECK_MSG(hcs::mcp::handle("").find("\"code\":-32600") != std::string::npos,
              "empty request must be rejected");
    CHECK_MSG(hcs::mcp::handle("{}").find("\"code\":-32600") != std::string::npos,
              "missing method must be rejected");
    std::string deep = "{\"method\":\"";
    deep.append(64, 'x');
    deep += "\"}";
    std::string nested(128, '{');
    nested += deep;
    nested.append(128, '}');
    CHECK_MSG(hcs::mcp::handle(nested).find("-32600") != std::string::npos,
              "deep nesting must be rejected before dispatch");
    std::string huge(hcs::mcp::kMaxMessageBytes + 1, 'x');
    CHECK_MSG(hcs::mcp::handle(huge).find("-32600") != std::string::npos,
              "oversized message must be rejected");

    const std::string quotedBraces = "{\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"initialize\","
                                     "\"params\":{\"label\":\"\\\"" +
                                     std::string(40, '{') + "\"}}";
    CHECK_MSG(hcs::mcp::handle(quotedBraces).find("protocolVersion") != std::string::npos,
              "quoted braces and escaped quotes do not increase JSON nesting");
}

/* JSON-RPC 2.0 conformance: non-JSON input must be -32700 (parse error) and a structurally
 * valid request missing a required parameter must be -32602 (invalid params). The server
 * previously answered -32600/"missing method" and -32601/"unknown tool: " respectively. */
HCS_TEST(mcp_distinguishes_parse_error_and_invalid_params)
{
    const std::string garbage = hcs::mcp::handle("{{{not json at all");
    CHECK_MSG(garbage.find("-32700") != std::string::npos, garbage);
    const std::string truncated = hcs::mcp::handle("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":");
    CHECK_MSG(truncated.find("-32700") != std::string::npos, truncated);

    for (const char* invalid : {
             R"({"jsonrpc":"2.0" "id":1,"method":"initialize"})",
             R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{]})",
             R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":[1,]})",
             R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"bad":"\q"}})",
             R"({"jsonrpc":"2.0","id":1,"method":"initialize","params":{"bad":1e}})",
             "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"initialize\",\"params\":{\"bad\":\"\xc0\xaf\"}}",
         }) {
        const std::string rejected = hcs::mcp::handle(invalid);
        CHECK_MSG(rejected.find("-32700") != std::string::npos, rejected);
    }

    const std::string noName =
        hcs::mcp::handle("{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/call\"}");
    CHECK_MSG(noName.find("-32602") != std::string::npos, noName);

    /* Unknown-but-present tool names stay -32601, not -32602. */
    const std::string unknown = hcs::mcp::handle(
        "{\"jsonrpc\":\"2.0\",\"id\":1,\"method\":\"tools/call\",\"params\":{\"name\":\"nope\"}}");
    CHECK_MSG(unknown.find("-32601") != std::string::npos, unknown);

    /* Valid traffic still works, including surrounding whitespace and a notification. */
    const std::string list = hcs::mcp::handle("  {\"jsonrpc\":\"2.0\",\"id\":2,\"method\":\"tools/list\"}  ");
    CHECK_MSG(list.find("\"result\"") != std::string::npos, list);
    CHECK(hcs::mcp::handle("{\"jsonrpc\":\"2.0\",\"method\":\"notifications/initialized\"}").empty());
}
