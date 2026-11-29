/*
 * HCSGGUF — bounded GGUF header inspection. Read-only; never loads weights or runs inference.
 */
#include "inference/gguf_adapter/gguf_adapter.h"

#include <cstdio>

int main(int argc, char** argv)
{
    if (argc != 2) {
        std::fprintf(stderr, "usage: hcsgguf <model.gguf>\n");
        return 2;
    }
    hcs::inference::GgufInfo info;
    const hcsResult result = hcs::inference::inspectHeader(argv[1], &info);
    if (result != HCS_SUCCESS) {
        hcsErrorInfo error{};
        error.struct_size = sizeof(error);
        hcsGetLastError(&error);
        std::fprintf(stderr, "hcsgguf failed (%d): %s\n", static_cast<int>(result), error.message);
        return 1;
    }
    std::printf("%s\n", hcs::inference::toJson(info).c_str());
    std::fprintf(stderr,
                 "hcsgguf: header only; no inference adapter is configured and no weights were loaded.\n");
    return 0;
}
