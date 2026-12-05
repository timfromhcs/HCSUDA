//! Experimental textual PTX importer — Rust mirror of
//! `src/translation/ptx_experimental/ptx_import.cpp`, **extended** with three
//! integer opcodes (V19-003 scope): `add.s32`, `mul.lo.s32`, `mad.lo.s32`.
//!
//! Everything else stays 1:1: directive handling, version bounds table
//! (3.2/4.3/5.0/6.3/7.8/8.8), target allowlist, register validation, mov-as-bit-copy
//! aliasing, the `pN`/`vN` naming scheme and the report JSON.

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum ImportError {
    InvalidArgument,
    Policy(&'static str),
    /// Mirrors HCS_E_TRANSLATION_UNSUPPORTED with the exact C++ detail string.
    Unsupported(String),
}

impl std::fmt::Display for ImportError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            ImportError::InvalidArgument => write!(f, "output is required"),
            ImportError::Policy(msg) => write!(f, "{msg}"),
            ImportError::Unsupported(detail) => write!(f, "{detail}"),
        }
    }
}

pub const MAX_PTX_BYTES: usize = 64 << 10;

fn trim(text: &str) -> &str {
    text.trim()
}

fn is_register(token: &str) -> bool {
    let chars: Vec<char> = token.chars().collect();
    if chars.len() < 2 || chars[0] != '%' {
        return false;
    }
    if !chars[1].is_ascii_alphanumeric() {
        return false;
    }
    /* Accept only plain %-register names. Anything else (a stray ';' from a doubled
     * terminator, '@', '.' in a special register, a literal, ...) must fail closed
     * instead of being silently treated as an input parameter. */
    chars[1..]
        .iter()
        .all(|&c| c.is_ascii_alphanumeric() || c == '_')
}

fn tokens(line: &str) -> Vec<String> {
    let mut copy = line.replace(',', " ");
    if copy.ends_with(';') {
        copy.pop();
    }
    copy.split_whitespace().map(|s| s.to_string()).collect()
}

fn escape(text: &str) -> String {
    let mut out = String::with_capacity(text.len());
    for c in text.chars() {
        if c == '"' || c == '\\' {
            out.push('\\');
        }
        out.push(c);
    }
    out
}

struct Instruction {
    op: String,
    args: Vec<String>,
}

/// Version bounds per major, mirrored from the C++ switch.
fn max_minor_for(major: i32) -> i32 {
    match major {
        3 => 2,
        4 => 3,
        5 => 0,
        6 => 3,
        7 => 8,
        8 => 8,
        _ => -1,
    }
}

/// Parses `major.minor` with no trailing characters — mirrors the exact sscanf
/// `%d.%d%c` contract where a trailing byte means failure.
fn parse_version(version: &str) -> Option<(i32, i32)> {
    let (major_str, rest) = version.split_once('.')?;
    let (minor_str, trailing) = match rest.find('.') {
        Some(_) => return None, // sscanf %d stops before a second dot; %c then matches '.', failing == 2
        None => match rest.split_once(|c: char| !c.is_ascii_digit()) {
            Some((m, t)) => (m, Some(t)),
            None => (rest, None),
        },
    };
    if trailing.is_some() {
        // sscanf == 2 requires the %c NOT to match anything: a trailing char fails.
        return None;
    }
    let major: i32 = major_str.parse().ok()?;
    let minor: i32 = minor_str.parse().ok()?;
    Some((major, minor))
}

/// Imports a supported textual PTX subset to HCSIR v1 text.
/// Returns `(hcsir, report_json)` (mirrors `hcs::ptx::importText`).
pub fn import_text(text: &str) -> Result<(String, String), ImportError> {
    if text.is_empty() {
        return Err(ImportError::Unsupported("empty PTX input".into()));
    }
    if text.len() > MAX_PTX_BYTES {
        return Err(ImportError::Policy("PTX input exceeds 64 KiB"));
    }
    for &c in text.as_bytes() {
        if c == 0 || c < 0x09 || (c > 0x0d && c < 0x20) {
            return Err(ImportError::Unsupported(
                "binary or control character in PTX input".into(),
            ));
        }
    }

    let mut version = String::new();
    let mut target = String::new();
    let mut instructions: Vec<Instruction> = Vec::new();

    let mut seen_version = false;
    let mut seen_target = false;
    for raw in text.lines() {
        if raw.len() > 256 {
            return Err(ImportError::Unsupported(
                "PTX line exceeds 256 bytes".into(),
            ));
        }
        let line = trim(raw);
        if line.is_empty() || line.starts_with("//") {
            continue;
        }
        if line.starts_with(".version") {
            if seen_version {
                return Err(ImportError::Unsupported(
                    "duplicate .version directive".into(),
                ));
            }
            seen_version = true;
            let parts = tokens(line);
            if parts.len() != 2 {
                return Err(ImportError::Unsupported(
                    "malformed .version directive".into(),
                ));
            }
            version = parts[1].clone();
            continue;
        }
        if line.starts_with(".target") {
            if seen_target {
                return Err(ImportError::Unsupported(
                    "duplicate .target directive".into(),
                ));
            }
            seen_target = true;
            let parts = tokens(line);
            if parts.len() != 2 {
                return Err(ImportError::Unsupported(
                    "malformed .target directive".into(),
                ));
            }
            target = parts[1].clone();
            continue;
        }
        if line == "{"
            || line == "}"
            || line == "("
            || line == ")"
            || line.starts_with(".visible")
            || line.starts_with(".entry")
        {
            continue; // declarative kernel framing, not an instruction
        }
        if line.starts_with('.') {
            return Err(ImportError::Unsupported(format!(
                "unsupported PTX directive: {line}"
            )));
        }
        if !line.ends_with(';') {
            return Err(ImportError::Unsupported(
                "PTX instruction is missing a terminator".into(),
            ));
        }
        let parts = tokens(line);
        if parts.is_empty() {
            continue;
        }
        let inst = Instruction {
            op: parts[0].clone(),
            args: parts[1..].to_vec(),
        };
        for arg in &inst.args {
            if !is_register(arg) {
                return Err(ImportError::Unsupported(
                    "only %-registers are supported".into(),
                ));
            }
        }
        instructions.push(inst);
        if instructions.len() > 64 {
            return Err(ImportError::Unsupported(
                "PTX instruction limit is 64".into(),
            ));
        }
    }

    if version.is_empty() {
        return Err(ImportError::Unsupported(
            "missing .version directive".into(),
        ));
    }
    let (major, minor) = parse_version(&version)
        .ok_or_else(|| ImportError::Unsupported(format!("unsupported PTX version: {version}")))?;
    let max_minor = max_minor_for(major);
    if !(0..=max_minor).contains(&minor) {
        return Err(ImportError::Unsupported(format!(
            "unsupported PTX version: {version}"
        )));
    }
    if !target.is_empty()
        && target != "sm_70"
        && target != "sm_75"
        && target != "sm_80"
        && target != "sm_86"
        && target != "sm_90"
    {
        return Err(ImportError::Unsupported(format!(
            "unsupported PTX target: {target}"
        )));
    }

    // Register aliasing: ptx reg -> HCSIR name (vN values, pN params).
    let mut values: std::collections::HashMap<String, String> = std::collections::HashMap::new();
    let mut params: Vec<String> = Vec::new();
    fn resolve(
        reg: &str,
        values: &mut std::collections::HashMap<String, String>,
        params: &mut Vec<String>,
    ) -> String {
        if let Some(found) = values.get(reg) {
            return found.clone();
        }
        let name = format!("p{}", params.len());
        params.push(name.clone());
        values.insert(reg.to_string(), name.clone());
        name
    }

    let mut body = String::new();
    let mut value_count = 0usize;
    let mut op_count = 0usize;
    for inst in &instructions {
        let op = inst.op.as_str();
        let mapped: String = match op {
            "add.f32" | "sub.f32" | "mul.f32" | "min.f32" | "max.f32" => {
                if inst.args.len() != 3 {
                    return Err(ImportError::Unsupported(format!(
                        "wrong operand count for {op}"
                    )));
                }
                op.split('.').next().unwrap_or(op).to_string()
            }
            "div.approx.f32" => {
                if inst.args.len() != 3 {
                    return Err(ImportError::Unsupported(
                        "wrong operand count for div.approx.f32".into(),
                    ));
                }
                "div".to_string()
            }
            "fma.rn.f32" => {
                if inst.args.len() != 4 {
                    return Err(ImportError::Unsupported(
                        "wrong operand count for fma.rn.f32".into(),
                    ));
                }
                "fma".to_string()
            }
            "mov.f32" => {
                if inst.args.len() != 2 {
                    return Err(ImportError::Unsupported(
                        "wrong operand count for mov.f32".into(),
                    ));
                }
                "mov".to_string()
            }
            // V19-003 extension: strict integer subset on I32 semantics.
            "add.s32" => {
                if inst.args.len() != 3 {
                    return Err(ImportError::Unsupported(format!(
                        "wrong operand count for {op}"
                    )));
                }
                "add_i32".to_string()
            }
            "mul.lo.s32" => {
                if inst.args.len() != 3 {
                    return Err(ImportError::Unsupported(format!(
                        "wrong operand count for {op}"
                    )));
                }
                "mul_i32".to_string()
            }
            "mad.lo.s32" => {
                if inst.args.len() != 4 {
                    return Err(ImportError::Unsupported(
                        "wrong operand count for mad.lo.s32".into(),
                    ));
                }
                "fma_i32".to_string()
            }
            _ => {
                return Err(ImportError::Unsupported(format!(
                    "unsupported PTX opcode: {op}"
                )));
            }
        };
        let dst = format!("v{value_count}");
        if mapped == "mov" {
            /* PTX mov.f32 is a bit copy. `add x, zero` is not equivalent for -0.0
             * (-0.0 + 0.0 == +0.0) so the value is aliased instead of recomputed. */
            let resolved = resolve(&inst.args[1], &mut values, &mut params);
            values.insert(inst.args[0].clone(), resolved);
            continue; // value_count not consumed (C++ does ++then --; same net effect)
        }
        value_count += 1;
        if mapped == "fma" {
            body.push_str(&format!(
                "  {dst} = fma {}, {}, {}\n",
                resolve(&inst.args[1], &mut values, &mut params),
                resolve(&inst.args[2], &mut values, &mut params),
                resolve(&inst.args[3], &mut values, &mut params)
            ));
        } else if mapped == "add_i32" || mapped == "mul_i32" {
            body.push_str(&format!(
                "  {dst} = {} {}, {}\n",
                mapped.trim_end_matches("_i32"),
                resolve(&inst.args[1], &mut values, &mut params),
                resolve(&inst.args[2], &mut values, &mut params)
            ));
        } else if mapped == "fma_i32" {
            body.push_str(&format!(
                "  {dst} = fma {}, {}, {}\n",
                resolve(&inst.args[1], &mut values, &mut params),
                resolve(&inst.args[2], &mut values, &mut params),
                resolve(&inst.args[3], &mut values, &mut params)
            ));
        } else {
            body.push_str(&format!(
                "  {dst} = {mapped} {}, {}\n",
                resolve(&inst.args[1], &mut values, &mut params),
                resolve(&inst.args[2], &mut values, &mut params)
            ));
        }
        values.insert(inst.args[0].clone(), dst);
        op_count += 1;
    }
    if instructions.is_empty() {
        return Err(ImportError::Unsupported(
            "PTX contains no supported instructions".into(),
        ));
    }

    // Prepend declarations now that all input registers are known.
    let mut result = String::new();
    result.push_str("hcsir 1\nkernel ptx_import\n");
    for name in &params {
        result.push_str(&format!("param {name} : f32\n"));
    }
    result.push_str("const zero : f32 = 0.0\nlocal_size 64\n\nentry:\n");
    result.push_str(&body);
    result.push_str("  ret\n");

    let report = format!(
        "{{\"importer\":\"hcsptx/1\",\"version\":\"{}\",\"target\":\"{}\",\"operations\":{},\"note\":\"experimental scalar FP32 subset; no CUBIN/SASS execution\"}}",
        escape(&version),
        escape(&target),
        op_count
    );
    Ok((result, report))
}
