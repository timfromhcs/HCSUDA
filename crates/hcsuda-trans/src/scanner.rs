//! CUDA-source scanner — Rust mirror of `src/translation/cuda_source/scanner.cpp`.
//!
//! Rule table, comment/string masking with column preservation, finding caps and
//! the JSON shape are copied 1:1 so the differential harness can compare scanner
//! reports byte-for-byte between the C++ and Rust implementations.

use std::fmt::Write as _;

pub const MAX_SOURCE_BYTES: u32 = 4 << 20;
pub const MAX_FINDINGS: u32 = 4096;
pub const MAX_LINE_BYTES: u32 = 16 << 10;

/// V1 scanner only. No construct is claimed as translated.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum Classification {
    HostUnchanged,
    ManualPort,
    Unsupported,
}

impl Classification {
    /// Exact C++ `classificationName` spelling.
    pub fn name(self) -> &'static str {
        match self {
            Classification::HostUnchanged => "host_unchanged",
            Classification::ManualPort => "manual_port_required",
            Classification::Unsupported => "unsupported",
        }
    }
}

struct Rule {
    token: &'static str,
    classification: Classification,
    detail: &'static str,
}

const RULES: &[Rule] = &[
    Rule {
        token: "<<<",
        classification: Classification::ManualPort,
        detail: "kernel launch syntax must become an explicit hcsKernelCreate/hcsDispatch pair",
    },
    Rule {
        token: "__global__",
        classification: Classification::ManualPort,
        detail: "device entry point must be lowered to HCSIR/HKL and compiled by hcscc",
    },
    Rule {
        token: "__device__",
        classification: Classification::ManualPort,
        detail: "device function requires manual HCSIR lowering",
    },
    Rule {
        token: "__shared__",
        classification: Classification::ManualPort,
        detail:
            "shared memory maps to HCSIR workgroup scratch, which has no source-level syntax yet",
    },
    Rule {
        token: "threadIdx",
        classification: Classification::ManualPort,
        detail: "HCS exposes invocation/workgroup ids through HCSIR, not CUDA built-ins",
    },
    Rule {
        token: "blockIdx",
        classification: Classification::ManualPort,
        detail: "map to HCSIR workgroup id",
    },
    Rule {
        token: "blockDim",
        classification: Classification::ManualPort,
        detail: "map to HCSIR local size / workgroup dimensions",
    },
    Rule {
        token: "gridDim",
        classification: Classification::ManualPort,
        detail: "map to dispatch group counts",
    },
    Rule {
        token: "cudaMalloc",
        classification: Classification::ManualPort,
        detail: "use hcsBufferCreate with an explicit memory cap",
    },
    Rule {
        token: "cudaFree",
        classification: Classification::ManualPort,
        detail: "use hcsBufferDestroy",
    },
    Rule {
        token: "cudaMemcpy",
        classification: Classification::ManualPort,
        detail: "use hcsBufferUpload/Download; host-visible buffers in V1",
    },
    Rule {
        token: "cudaDeviceSynchronize",
        classification: Classification::ManualPort,
        detail: "use hcsFlowSynchronize",
    },
    Rule {
        token: "cudaStreamCreate",
        classification: Classification::ManualPort,
        detail: "use hcsFlowCreate",
    },
    Rule {
        token: "cudaEventCreate",
        classification: Classification::ManualPort,
        detail: "use hcsEventCreate",
    },
    Rule {
        token: "__syncthreads",
        classification: Classification::ManualPort,
        detail: "workgroup barrier is expressible only inside a generated shader",
    },
    Rule {
        token: "#include <cuda",
        classification: Classification::ManualPort,
        detail: "CUDA headers are proprietary/foreign; do not bundle them",
    },
    Rule {
        token: "atomicAdd",
        classification: Classification::Unsupported,
        detail: "HCS atomics are not implemented in V1",
    },
    Rule {
        token: "atomicCAS",
        classification: Classification::Unsupported,
        detail: "HCS atomics are not implemented in V1",
    },
    Rule {
        token: "atomicMin",
        classification: Classification::Unsupported,
        detail: "HCS atomics are not implemented in V1",
    },
    Rule {
        token: "atomicMax",
        classification: Classification::Unsupported,
        detail: "HCS atomics are not implemented in V1",
    },
    Rule {
        token: "cublas",
        classification: Classification::Unsupported,
        detail: "cuBLAS ABI compatibility is not provided",
    },
    Rule {
        token: "cudnn",
        classification: Classification::Unsupported,
        detail: "cuDNN ABI compatibility is not provided",
    },
    Rule {
        token: "nvrtc",
        classification: Classification::Unsupported,
        detail: "runtime CUDA compilation is not provided",
    },
    Rule {
        token: "cudaGraphics",
        classification: Classification::Unsupported,
        detail: "graphics interop is not part of the V1 compute runtime",
    },
];

#[derive(Debug, Clone)]
pub struct Finding {
    pub line: u32,
    pub column: u32,
    pub construct: String,
    pub detail: String,
    pub classification: Classification,
}

#[derive(Debug, Clone, Default)]
pub struct Report {
    pub bytes: u64,
    pub lines: u32,
    pub manual_count: u32,
    pub unsupported_count: u32,
    pub findings: Vec<Finding>,
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum ScanError {
    /// Null text / null report — impossible in Rust's API, kept for parity mapping.
    InvalidArgument,
    /// Empty, oversized or NUL-containing input (mirrors HCS_E_SECURITY_POLICY and
    /// HCS_E_INVALID_ARGUMENT from the C++ entry point).
    Policy(&'static str),
}

impl std::fmt::Display for ScanError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            ScanError::InvalidArgument => write!(f, "text and report must not be null"),
            ScanError::Policy(msg) => write!(f, "{msg}"),
        }
    }
}

/// Blank out comments and quoted literals while preserving column positions.
fn sanitize_line(line: &str, in_block_comment: &mut bool) -> String {
    let chars: Vec<char> = line.chars().collect();
    let mut out: Vec<char> = chars.clone();
    let mut in_string = false;
    let mut in_char = false;
    let mut escape_next = false;
    let mut i = 0usize;
    while i < chars.len() {
        let c = chars[i];
        let next = if i + 1 < chars.len() {
            chars[i + 1]
        } else {
            '\0'
        };
        if *in_block_comment {
            out[i] = ' ';
            if c == '*' && next == '/' {
                out[i + 1] = ' ';
                i += 1;
                *in_block_comment = false;
            }
            i += 1;
            continue;
        }
        if escape_next {
            out[i] = ' ';
            escape_next = false;
            i += 1;
            continue;
        }
        if in_string || in_char {
            out[i] = ' ';
            if c == '\\' {
                escape_next = true;
            } else if in_string && c == '"' {
                in_string = false;
            } else if in_char && c == '\'' {
                in_char = false;
            }
            i += 1;
            continue;
        }
        if c == '/' && next == '/' {
            for slot in out.iter_mut().skip(i) {
                *slot = ' ';
            }
            break;
        }
        if c == '/' && next == '*' {
            out[i] = ' ';
            out[i + 1] = ' ';
            i += 1;
            *in_block_comment = true;
            i += 1;
            continue;
        }
        if c == '"' {
            out[i] = ' ';
            in_string = true;
        } else if c == '\'' {
            out[i] = ' ';
            in_char = true;
        }
        i += 1;
    }
    out.into_iter().collect()
}

fn escape_json(text: &str) -> String {
    let mut out = String::with_capacity(text.len());
    for c in text.chars() {
        if c == '"' || c == '\\' {
            out.push('\\');
            out.push(c);
        } else if (c as u32) < 0x20 {
            out.push(' ');
        } else {
            out.push(c);
        }
    }
    out
}

fn add_finding(report: &mut Report, line: u32, column: u32, rule: &Rule) {
    if report.findings.len() >= MAX_FINDINGS as usize {
        return;
    }
    if rule.classification == Classification::Unsupported {
        report.unsupported_count += 1;
    } else {
        report.manual_count += 1;
    }
    report.findings.push(Finding {
        line,
        column,
        construct: rule.token.to_string(),
        detail: rule.detail.to_string(),
        classification: rule.classification,
    });
}

/// Scans CUDA source and returns the report (mirrors `hcs::cudascan::scan`).
pub fn scan(text: &str) -> Result<Report, ScanError> {
    let bytes = text.len();
    if bytes == 0 || bytes > MAX_SOURCE_BYTES as usize {
        return Err(ScanError::Policy(
            "source size must be between 1 byte and 4 MiB",
        ));
    }
    if text.bytes().any(|b| b == 0) {
        return Err(ScanError::Policy(
            "source contains NUL bytes; binary input is not accepted",
        ));
    }

    let mut report = Report {
        bytes: bytes as u64,
        ..Report::default()
    };
    let mut in_block_comment = false;
    let mut start = 0usize;
    while start < bytes {
        // Bounded even without a newline, exactly like the C++ scan loop.
        let mut end = (start + MAX_LINE_BYTES as usize).min(bytes);
        let newline = text[start..].find('\n').map(|off| start + off);
        if let Some(nl) = newline {
            if nl < end {
                end = nl;
            }
        }
        let line = sanitize_line(&text[start..end], &mut in_block_comment);
        report.lines += 1;
        let current_line = report.lines;
        for rule in RULES {
            let mut position = 0usize;
            while let Some(found) = line[position..].find(rule.token) {
                let at = position + found;
                add_finding(&mut report, current_line, (at + 1) as u32, rule);
                position = at + rule.token.len().max(1);
            }
        }
        if end == bytes {
            break;
        }
        start = end + 1;
    }
    Ok(report)
}

/// Exact C++ `toJson` shape (mirrors the field order and spellings).
pub fn to_json(report: &Report) -> String {
    let mut json = String::with_capacity(128 + report.findings.len() * 96);
    let _ = write!(
        json,
        "{{\"scanner\":\"hcsport/1\",\"translated\":0,\"host_unchanged\":0,\"manual_port_required\":{},\"unsupported\":{},\"lines\":{},\"bytes\":{},\"findings\":[",
        report.manual_count, report.unsupported_count, report.lines, report.bytes
    );
    for (i, finding) in report.findings.iter().enumerate() {
        if i > 0 {
            json.push(',');
        }
        let _ = write!(
            json,
            "{{\"line\":{},\"column\":{},\"construct\":\"{}\",\"classification\":\"{}\",\"detail\":\"{}\"}}",
            finding.line,
            finding.column,
            escape_json(&finding.construct),
            finding.classification.name(),
            escape_json(&finding.detail)
        );
    }
    json.push_str("]}");
    json
}
