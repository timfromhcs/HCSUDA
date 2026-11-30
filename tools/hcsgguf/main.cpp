/*
 * HCSGGUF — bounded GGUF header inspection and directory inventory.
 * Read-only: never loads weights, allocates GPU memory or runs inference.
 */
#include "cli/args.h"
#include "inference/gguf_adapter/gguf_adapter.h"
#include "inference/gguf_editor/gguf_editor.h"

#include <cstdio>
#include <cstring>
#include <string>

namespace {

void printError(hcsResult result)
{
    hcsErrorInfo error{};
    error.struct_size = sizeof(error);
    hcsGetLastError(&error);
    std::fprintf(stderr, "hcsgguf failed (%d): %s\n", static_cast<int>(result), error.message);
}

} // namespace

int main(int argc, char** argv)
{
    if (argc >= 3 && std::strcmp(argv[1], "--tensors") == 0) {
        hcs::inference::GgufTensorMap map;
        const hcsResult r = hcs::inference::inspectGgufTensors(argv[2], &map);
        if (r != HCS_SUCCESS) {
            printError(r);
            return 1;
        }
        std::printf("%s\n", hcs::inference::tensorsToJson(map).c_str());
        return 0;
    }

    hcs::cli::GgufOptions options;
    const hcs::cli::ParseResult parsed = hcs::cli::parseGgufArgs(argc, argv, &options);
    if (parsed == hcs::cli::ParseResult::Help) {
        std::printf("usage: hcsgguf <model.gguf> | hcsgguf --dir <model-directory>\n"
                    "header-only inspection; no inference adapter is configured\n");
        return 0;
    }
    if (parsed != hcs::cli::ParseResult::Ok) {
        if (parsed == hcs::cli::ParseResult::MissingValue) {
            std::fprintf(stderr, "missing value for %s\n", options.problem);
        } else if (parsed == hcs::cli::ParseResult::ConflictingModes) {
            std::fprintf(stderr, "conflicting arguments; use a model path or --dir, not both\n");
        } else {
            std::fprintf(stderr, "unknown argument: %s\n", options.problem);
        }
        return 2;
    }
    if (options.dir) {
        std::string json;
        const hcsResult result = hcs::inference::scanDirectory(options.dir, &json);
        if (result != HCS_SUCCESS) {
            printError(result);
            return 1;
        }
        std::printf("%s\n", json.c_str());
        return 0;
    }
    hcs::inference::GgufInfo info;
    const hcsResult result = hcs::inference::inspectHeader(options.model, &info);
    if (result != HCS_SUCCESS) {
        printError(result);
        return 1;
    }
    std::printf("%s\n", hcs::inference::toJson(info).c_str());
    std::fprintf(stderr,
                 "hcsgguf: header only; no inference adapter is configured and no weights were loaded.\n");
    return 0;
}