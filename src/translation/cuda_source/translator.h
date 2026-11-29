#pragma once

#include "hcsuda/hcsuda.h"

#include <cstddef>
#include <string>

namespace hcs::cudatranslate {

constexpr uint32_t kMaxKernelBytes = 64u << 10;

/*
 * Deliberately narrow source translator. It accepts five documented CUDA C++ __global__
 * elementwise shapes: vecadd, vecsub, vecmul, vecscale and alpha*vec+vec FMA. Everything else
 * fails closed with HCS_E_TRANSLATION_UNSUPPORTED; no "best effort" code is emitted. This is
 * not a C++ compiler and not a general CUDA translator.
 */
hcsResult translate(const char* source, size_t size, std::string* outHcsir,
                    std::string* outReportJson);

} // namespace hcs::cudatranslate
