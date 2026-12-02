#pragma once

/* Shared, bounded CLI argument parsing for the HCSUDA command-line tools.
 * Header-only so no build target changes are required. The parser performs no
 * filesystem access; it only validates the argument vector. */

#include <cstring>

namespace hcs::cli {

enum class ParseResult { Ok, Help, MissingValue, UnknownArgument, ConflictingModes };

struct PortOptions {
    const char* input = nullptr;
    const char* output = nullptr;
    const char* report = nullptr;
    bool help = false;
    bool json = false;
    bool scan = false;
    bool convert = false;
    bool inspect = false;
    /* Flag responsible for a parse error, used for an actionable diagnostic. */
    const char* problem = nullptr;
};

struct CompilerOptions {
    const char* input = nullptr;
    const char* output = nullptr;
    bool help = false;
    bool stats = false;
    const char* problem = nullptr;
};

struct DoctorOptions {
    bool json = false;
    bool help = false;
    const char* problem = nullptr;
};

struct GgufOptions {
    const char* model = nullptr;
    const char* dir = nullptr;
    bool help = false;
    const char* problem = nullptr;
};

namespace detail {

inline bool matches(const char* arg, const char* name)
{
    return std::strcmp(arg, name) == 0;
}

} // namespace detail

inline ParseResult parsePortArgs(int argc, const char* const* argv, PortOptions* out)
{
    if (!out) return ParseResult::UnknownArgument;
    *out = PortOptions{};
    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        if (detail::matches(arg, "--help")) {
            out->help = true;
            return ParseResult::Help;
        } else if (detail::matches(arg, "--json")) {
            out->json = true;
        } else if (detail::matches(arg, "--scan") || detail::matches(arg, "--convert") ||
                   detail::matches(arg, "--inspect")) {
            if (i + 1 >= argc) {
                out->problem = arg;
                return ParseResult::MissingValue;
            }
            const bool scan = detail::matches(arg, "--scan");
            const bool convert = detail::matches(arg, "--convert");
            out->input = argv[++i];
            out->scan = out->scan || scan;
            out->convert = out->convert || convert;
            out->inspect = out->inspect || (!scan && !convert);
        } else if (detail::matches(arg, "--output") || detail::matches(arg, "--report")) {
            if (i + 1 >= argc) {
                out->problem = arg;
                return ParseResult::MissingValue;
            }
            const bool report = detail::matches(arg, "--report");
            if (report) {
                out->report = argv[++i];
            } else {
                out->output = argv[++i];
            }
        } else {
            out->problem = arg;
            return ParseResult::UnknownArgument;
        }
    }
    const int modes = (out->scan ? 1 : 0) + (out->convert ? 1 : 0) + (out->inspect ? 1 : 0);
    if (modes > 1) {
        return ParseResult::ConflictingModes;
    }
    return ParseResult::Ok;
}

inline ParseResult parseCompilerArgs(int argc, const char* const* argv, CompilerOptions* out)
{
    if (!out) return ParseResult::UnknownArgument;
    *out = CompilerOptions{};
    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        if (detail::matches(arg, "--help")) {
            out->help = true;
            return ParseResult::Help;
        } else if (detail::matches(arg, "--stats")) {
            out->stats = true;
        } else if (detail::matches(arg, "--input") || detail::matches(arg, "--output")) {
            if (i + 1 >= argc) {
                out->problem = arg;
                return ParseResult::MissingValue;
            }
            const bool input = detail::matches(arg, "--input");
            if (input) {
                out->input = argv[++i];
            } else {
                out->output = argv[++i];
            }
        } else {
            out->problem = arg;
            return ParseResult::UnknownArgument;
        }
    }
    return ParseResult::Ok;
}

inline ParseResult parseGgufArgs(int argc, const char* const* argv, GgufOptions* out)
{
    if (!out) return ParseResult::UnknownArgument;
    *out = GgufOptions{};
    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        if (detail::matches(arg, "--help")) {
            out->help = true;
            return ParseResult::Help;
        } else if (detail::matches(arg, "--dir")) {
            if (i + 1 >= argc) {
                out->problem = arg;
                return ParseResult::MissingValue;
            }
            out->dir = argv[++i];
        } else if (arg[0] == '-') {
            out->problem = arg;
            return ParseResult::UnknownArgument;
        } else if (!out->model && !out->dir) {
            out->model = arg;
        } else {
            out->problem = arg;
            return ParseResult::UnknownArgument;
        }
    }
    if (out->model && out->dir) {
        return ParseResult::ConflictingModes;
    }
    if (!out->model && !out->dir) {
        out->problem = "<model.gguf>";
        return ParseResult::MissingValue;
    }
    return ParseResult::Ok;
}

inline ParseResult parseDoctorArgs(int argc, const char* const* argv, DoctorOptions* out)
{
    if (!out) return ParseResult::UnknownArgument;
    *out = DoctorOptions{};
    for (int i = 1; i < argc; ++i) {
        const char* arg = argv[i];
        if (detail::matches(arg, "--help")) {
            out->help = true;
            return ParseResult::Help;
        } else if (detail::matches(arg, "--json")) {
            out->json = true;
        } else {
            out->problem = arg;
            return ParseResult::UnknownArgument;
        }
    }
    return ParseResult::Ok;
}

} // namespace hcs::cli
