#pragma once

#include "hcsuda/hcsuda.h"

#include <cstddef>
#include <string>

namespace hcs::cudabinary {

enum class Kind { Unknown, ElfCubin, Fatbin, PtxText };

struct Report {
    Kind kind = Kind::Unknown;
    uint32_t ptxVersion = 0;       /* from textual PTX header when present */
    std::string target;            /* e.g. sm_80, only when readable */
    std::string reason;            /* why migration is or is not possible */
    uint32_t embeddedElf = 0;      /* bounded count of embedded ELF/CUBIN headers */
    uint32_t embeddedPtx = 0;      /* bounded count of embedded textual PTX headers */
    uint32_t elfClass = 0;         /* 1 = ELF32, 2 = ELF64, 0 = not read */
    uint16_t elfMachine = 0;       /* ELF e_machine when readable */
    std::string smTarget;          /* first sm_XX token found, if any */
    bool executable = false;       /* always false for CUBIN/SASS in V1 */
};

/* Bounded inspection of a user-provided CUDA binary/text buffer.
 * Never executes, loads, decompiles or mutates the input. */
hcsResult inspect(const void* data, size_t size, Report* out);

/* JSON report for CLI/API use, bounded and escaped. */
std::string toJson(const Report& report);

const char* kindName(Kind kind);

} // namespace hcs::cudabinary
