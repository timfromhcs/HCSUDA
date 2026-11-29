/*
 * HCSGGUF — bounded GGUF header inspection and directory inventory.
 * Read-only: never loads weights, allocates GPU memory or runs inference.
 */
#include "inference/gguf_adapter/gguf_adapter.h"

#include <cstdio>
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
    if (argc != 2 && argc != 3) {
        std::fprintf(stderr,
                     "usage: hcsgguf <model.gguf> | hcsgguf --dir <model-directory>\n"
                     "header-only inspection; no inference adapter is configured\n");
        return 2;
    }
    const std::string arg = argv[1];
    if (arg == "--dir") {
        if (argc != 3) {
            std::fprintf(stderr, "usage: hcsgguf --dir <model-directory>\n");
            return 2;
        }
        std::string json;
        const hcsResult result = hcs::inference::scanDirectory(argv[2], &json);
        if (result != HCS_SUCCESS) {
            printError(result);
            return 1;
        }
        std::printf("%s\n", json.c_str());
        return 0;
    }
    hcs::inference::GgufInfo info;
    const hcsResult result = hcs::inference::inspectHeader(arg, &info);
    if (result != HCS_SUCCESS) {
        printError(result);
        return 1;
    }
    std::printf("%s\n", hcs::inference::toJson(info).c_str());
    std::fprintf(stderr,
                 "hcsgguf: header only; no inference adapter is configured and no weights were loaded.\n");
    return 0;
}