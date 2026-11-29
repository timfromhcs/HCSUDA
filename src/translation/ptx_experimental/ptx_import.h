#pragma once

#include "hcsuda/hcsuda.h"

#include <cstddef>
#include <string>

namespace hcs::ptx {

constexpr size_t kMaxPtxBytes = 64u << 10;

/*
 * Experimental textual PTX importer. Accepts only a small documented subset of scalar FP32
 * instructions (.version/.target headers plus add/sub/mul/div.approx/mov on %-registers) and lowers
 * them to verified HCSIR v1. Anything else fails closed with HCS_E_TRANSLATION_UNSUPPORTED.
 * This is NOT a CUBIN/SASS decoder and NOT a generic PTX compiler.
 */
hcsResult importText(const char* text, size_t size, std::string* outHcsir,
                     std::string* outReport);

} // namespace hcs::ptx
