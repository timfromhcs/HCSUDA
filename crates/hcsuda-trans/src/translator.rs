//! CUDA-source translator — Rust mirror of `src/translation/cuda_source/translator.cpp`.
//!
//! Accepts the same six documented elementwise families plus canonical 1-D and
//! row-major 2-D index forms and the four scalar-broadcast forms. Every check,
//! every fail-closed message and the emitted HCSIR text are copied 1:1 so the
//! differential harness can require byte-identical outputs against the C++
//! translator for both accepted and rejected inputs.

use super::scanner;
use std::fmt::Write as _;

pub const MAX_KERNEL_BYTES: u32 = 64 << 10;

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum TranslateError {
    InvalidArgument,
    Policy(&'static str),
    /// Mirrors HCS_E_TRANSLATION_UNSUPPORTED with the exact C++ detail string.
    Unsupported(String),
}

impl std::fmt::Display for TranslateError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            TranslateError::InvalidArgument => write!(f, "source and output are required"),
            TranslateError::Policy(msg) => write!(f, "{msg}"),
            TranslateError::Unsupported(detail) => write!(f, "{detail}"),
        }
    }
}

fn strip_comments(source: &str) -> String {
    let chars: Vec<char> = source.chars().collect();
    let mut out = String::with_capacity(source.len());
    let mut line_comment = false;
    let mut block_comment = false;
    let mut i = 0usize;
    while i < chars.len() {
        let c = chars[i];
        if line_comment {
            if c == '\n' {
                line_comment = false;
                out.push(c);
            }
            i += 1;
            continue;
        }
        if block_comment {
            if c == '*' && i + 1 < chars.len() && chars[i + 1] == '/' {
                block_comment = false;
                i += 1;
            }
            i += 1;
            continue;
        }
        if c == '/' && i + 1 < chars.len() && chars[i + 1] == '/' {
            line_comment = true;
            i += 1;
            continue;
        }
        if c == '/' && i + 1 < chars.len() && chars[i + 1] == '*' {
            block_comment = true;
            i += 1;
            continue;
        }
        out.push(c);
        i += 1;
    }
    out
}

fn no_spaces(text: &str) -> String {
    text.chars().filter(|c| !c.is_whitespace()).collect()
}

fn last_identifier(text: &str) -> String {
    let chars: Vec<char> = text.chars().collect();
    let mut end = chars.len();
    while end > 0 && !(chars[end - 1].is_ascii_alphanumeric() || chars[end - 1] == '_') {
        end -= 1;
    }
    let mut start = end;
    while start > 0 && (chars[start - 1].is_ascii_alphanumeric() || chars[start - 1] == '_') {
        start -= 1;
    }
    chars[start..end].iter().collect()
}

fn extract_block(source: &str, begin: usize) -> Option<(String, String)> {
    let chars: Vec<char> = source.chars().collect();
    let open_paren = (begin..chars.len()).find(|&i| chars[i] == '(')?;
    if open_paren - begin > 128 {
        return None;
    }
    let mut depth = 0i32;
    let close_paren = (open_paren..chars.len()).find(|&i| {
        if chars[i] == '(' {
            depth += 1;
        } else if chars[i] == ')' {
            depth -= 1;
            return depth == 0;
        }
        false
    })?;
    let open_brace = (close_paren + 1..chars.len()).find(|&i| chars[i] == '{')?;
    if open_brace - close_paren > 64 {
        return None;
    }
    depth = 0;
    let close_brace = (open_brace..chars.len()).find(|&i| {
        if chars[i] == '{' {
            depth += 1;
        } else if chars[i] == '}' {
            depth -= 1;
            return depth == 0;
        }
        false
    })?;
    if close_brace - open_brace > MAX_KERNEL_BYTES as usize {
        return None;
    }
    let signature: String = chars[begin..=close_paren].iter().collect();
    let body: String = chars[open_brace + 1..close_brace].iter().collect();
    Some((signature, body))
}

fn contains(haystack: &str, needle: &str) -> bool {
    haystack.contains(needle)
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
enum Op {
    Unknown,
    Add,
    Sub,
    Mul,
    Div,
    Min,
    Max,
    Fma,
    Scale,
    Axpby,
    ScalarAdd,
    ScalarSub,
    ScalarMul,
    ScalarDiv,
}

/// Translates a supported CUDA elementwise kernel to HCSIR v1 text.
/// Returns `(hcsir, report_json)` on success (mirrors `hcs::cudatranslate::translate`).
pub fn translate(source: &str) -> Result<(String, String), TranslateError> {
    if source.is_empty() || source.len() > 4 << 20 {
        return Err(TranslateError::Policy("source size is out of range"));
    }
    let clean = strip_comments(source);
    let compact_source = no_spaces(&clean);
    for token in ["__device__", "template<", "__constant__"] {
        if compact_source.contains(token) {
            return Err(TranslateError::Unsupported(format!(
                "unsupported construct outside kernel: {token}"
            )));
        }
    }
    let Some(global) = clean.find("__global__") else {
        return Err(TranslateError::Unsupported(
            "no __global__ kernel found".into(),
        ));
    };
    let void_search_start = (global + 10).min(clean.len());
    let Some(void_pos) = clean[void_search_start..]
        .find("void")
        .map(|off| off + void_search_start)
    else {
        return Err(TranslateError::Unsupported(
            "only '__global__ void <name>(...)' kernels are supported".into(),
        ));
    };
    if void_pos - global > 64 {
        return Err(TranslateError::Unsupported(
            "only '__global__ void <name>(...)' kernels are supported".into(),
        ));
    }
    let chars: Vec<char> = clean.chars().collect();
    let void_char_pos = clean[..void_pos].chars().count();
    let mut name_start = void_char_pos + 4;
    while name_start < chars.len() && chars[name_start].is_whitespace() {
        name_start += 1;
    }
    let mut name_end = name_start;
    while name_end < chars.len()
        && (chars[name_end].is_ascii_alphanumeric() || chars[name_end] == '_')
    {
        name_end += 1;
    }
    if name_end == name_start {
        return Err(TranslateError::Unsupported("kernel name is missing".into()));
    }
    let kernel_name: String = chars[name_start..name_end].iter().collect();

    let byte_end_of_name = clean
        .char_indices()
        .nth(name_end)
        .map(|(b, _)| b)
        .unwrap_or(clean.len());
    let Some((signature, body)) = extract_block(&clean, byte_end_of_name) else {
        return Err(TranslateError::Unsupported(
            "kernel signature or body could not be parsed".into(),
        ));
    };

    let Some(params_open) = signature.find('(') else {
        return Err(TranslateError::Unsupported(
            "kernel signature or body could not be parsed".into(),
        ));
    };
    let mut params: String = signature[params_open + 1..].to_string();
    params.retain(|c| c != ')');

    let mut pointer_names: Vec<String> = Vec::new();
    let mut alpha_name = String::new();
    let mut beta_name = String::new();
    let mut count_name = String::new();
    let mut int_names: Vec<String> = Vec::new();

    let mut start = 0usize;
    loop {
        let part = if let Some(comma) = params[start..].find(',') {
            let at = start + comma;
            let p = params[start..at].to_string();
            start = at + 1;
            p
        } else {
            let p = params[start..].to_string();
            start = params.len() + 1;
            p
        };
        let compact = no_spaces(&part);
        if !compact.is_empty() {
            let star = compact.rfind('*');
            let identifier = last_identifier(&compact);
            if let Some(_s) = star {
                if !identifier.is_empty() {
                    if !compact.contains("float") {
                        return Err(TranslateError::Unsupported(
                            "only float* storage buffers are supported".into(),
                        ));
                    }
                    pointer_names.push(identifier);
                }
            } else if compact.starts_with("float") && compact.len() > 5 {
                if alpha_name.is_empty() {
                    alpha_name = compact[5..].to_string(); // "floatalpha" -> "alpha"
                } else {
                    beta_name = compact[5..].to_string();
                }
            } else if !identifier.is_empty() {
                let int_name = if let Some(rest) = compact.strip_prefix("int") {
                    rest.to_string()
                } else if let Some(rest) = compact.strip_prefix("size_t") {
                    rest.to_string()
                } else {
                    identifier.clone()
                };
                int_names.push(int_name.clone());
                count_name = int_name;
            }
        }
        if start > params.len() {
            break;
        }
    }
    if count_name.is_empty() {
        return Err(TranslateError::Unsupported(
            "expected one integer element-count parameter".into(),
        ));
    }
    {
        // Duplicate names would emit two HCSIR buffers with the same identifier.
        let mut all_names = pointer_names.clone();
        if !alpha_name.is_empty() {
            all_names.push(alpha_name.clone());
        }
        if !beta_name.is_empty() {
            all_names.push(beta_name.clone());
        }
        all_names.extend(int_names.iter().cloned());
        for i in 0..all_names.len() {
            for j in (i + 1)..all_names.len() {
                if all_names[i] == all_names[j] {
                    return Err(TranslateError::Unsupported(format!(
                        "duplicate parameter name: {}",
                        all_names[i]
                    )));
                }
            }
        }
    }

    let mut flat = no_spaces(&body);
    for token in [
        "atomic",
        "cuda",
        "__shared__",
        "cublas",
        "cudnn",
        "__syncthreads",
        "while",
        "for(",
        "malloc",
        "new",
    ] {
        if flat.contains(token) {
            return Err(TranslateError::Unsupported(format!(
                "unsupported construct in kernel body: {token}"
            )));
        }
    }

    let two_d = contains(&flat, "row=blockIdx.y*blockDim.y+threadIdx.y")
        && contains(&flat, "col=blockIdx.x*blockDim.x+threadIdx.x");
    let mut rows_name = String::new();
    let mut cols_name = String::new();
    if two_d {
        if int_names.len() < 2 {
            return Err(TranslateError::Unsupported(
                "row-major 2-D kernels need separate rows and cols parameters".into(),
            ));
        }
        // Names must come from the expression and guard, not from parameter order.
        if let Some(index) = flat.find("i=row*") {
            if let Some(plus) = flat[index + 6..].find("+col") {
                let start = index + 6;
                cols_name = flat[start..start + plus].to_string();
            }
        }
        if cols_name.is_empty() || !int_names.iter().any(|n| n == &cols_name) {
            return Err(TranslateError::Unsupported(
                "row-major 2-D kernels must define i = row * cols + col".into(),
            ));
        }
        let row_guard = flat.find("if(row<");
        if let Some(row_guard) = row_guard {
            let mut end = row_guard + 7;
            while end < flat.len()
                && (flat[end..]
                    .chars()
                    .next()
                    .map(|c| c.is_ascii_alphanumeric() || c == '_')
                    .unwrap_or(false))
            {
                end += 1;
            }
            rows_name = flat[row_guard + 7..end].to_string();
        }
        if rows_name.is_empty() {
            // `if (col < cols && row < rows)` is equally valid; derive rows from the
            // remaining integer parameter and let the guard check below verify it.
            if let Some(col_guard) = flat.find("if(col<") {
                let mut end = col_guard + 7;
                while end < flat.len()
                    && (flat[end..]
                        .chars()
                        .next()
                        .map(|c| c.is_ascii_alphanumeric() || c == '_')
                        .unwrap_or(false))
                {
                    end += 1;
                }
                if flat[col_guard + 7..end] != cols_name {
                    return Err(TranslateError::Unsupported(
                        "row-major 2-D kernels must define i = row * cols + col".into(),
                    ));
                }
                for name in &int_names {
                    if name != &cols_name {
                        rows_name = name.clone();
                        break;
                    }
                }
            }
        }
        if rows_name.is_empty()
            || !int_names.iter().any(|n| n == &rows_name)
            || rows_name == cols_name
        {
            return Err(TranslateError::Unsupported(
                "row-major 2-D kernels need separate rows and cols parameters".into(),
            ));
        }
    } else if !contains(&flat, "blockIdx.x*blockDim.x+threadIdx.x") {
        return Err(TranslateError::Unsupported(
            "only canonical 1-D or row-major 2-D index expressions are supported".into(),
        ));
    }

    // Any controlling condition other than the documented bounds guard is rejected.
    {
        let mut scan_pos = 0usize;
        while let Some(at) = flat[scan_pos..].find("if(") {
            let at = scan_pos + at;
            let Some(close_rel) = flat[at..].find(')') else {
                return Err(TranslateError::Unsupported(
                    "malformed condition in kernel body".into(),
                ));
            };
            let close = at + close_rel;
            let condition = &flat[at + 3..close];
            let bounds_guard = if two_d {
                condition == format!("row<{rows_name}&&col<{cols_name}")
                    || condition == format!("col<{cols_name}&&row<{rows_name}")
            } else {
                condition == format!("i<{count_name}")
            };
            if !bounds_guard {
                return Err(TranslateError::Unsupported(format!(
                    "unsupported kernel condition: if({condition})"
                )));
            }
            scan_pos = close + 1;
        }
    }
    if two_d {
        let pattern = format!("row*{cols_name}+col");
        flat = flat.replace(&pattern, "i");
    }

    // Identify the destination buffer, then match exactly one supported statement.
    let mut out_name = String::new();
    for name in &pointer_names {
        let pattern = format!("{name}[i]=");
        if flat.contains(&pattern) {
            out_name = name.clone();
            break;
        }
    }
    if out_name.is_empty() {
        return Err(TranslateError::Unsupported(
            "kernel body does not write to a float* buffer".into(),
        ));
    }
    let inputs: Vec<&String> = pointer_names.iter().filter(|n| *n != &out_name).collect();
    let lhs: &str = inputs.first().map(|s| s.as_str()).unwrap_or("");
    let rhs: &str = inputs.get(1).map(|s| s.as_str()).unwrap_or("");
    let assign = format!("{out_name}[i]=");

    let mut op = Op::Unknown;
    let mut op_name = "unknown";
    let t2 = !alpha_name.is_empty() && !beta_name.is_empty() && !lhs.is_empty() && !rhs.is_empty();
    if t2
        && contains(
            &flat,
            &format!("{assign}{}*{lhs}[i]+{}*{rhs}[i];", alpha_name, beta_name),
        )
    {
        op = Op::Axpby;
        op_name = "axpby";
    } else if !alpha_name.is_empty()
        && !lhs.is_empty()
        && rhs.is_empty()
        && contains(&flat, &format!("{assign}{}*{lhs}[i];", alpha_name))
    {
        op = Op::Scale;
        op_name = "vecscale";
    } else if !alpha_name.is_empty() && !lhs.is_empty() && rhs.is_empty()
        // Both documented scalar-add spellings (`a[i] + alpha` and the reversed
        // `alpha + a[i]`) map to the same operation — combined to keep one block.
        && (contains(&flat, &format!("{assign}{lhs}[i]+{alpha_name};"))
            || contains(&flat, &format!("{assign}{}+{lhs}[i];", alpha_name)))
    {
        op = Op::ScalarAdd;
        op_name = "vecadd_scalar";
    } else if !alpha_name.is_empty()
        && !lhs.is_empty()
        && rhs.is_empty()
        && contains(&flat, &format!("{assign}{lhs}[i]-{alpha_name};"))
    {
        op = Op::ScalarSub;
        op_name = "vecsub_scalar";
    } else if !alpha_name.is_empty()
        && !lhs.is_empty()
        && rhs.is_empty()
        && contains(&flat, &format!("{assign}{lhs}[i]*{alpha_name};"))
    {
        op = Op::ScalarMul;
        op_name = "vecmul_scalar";
    } else if !alpha_name.is_empty()
        && !lhs.is_empty()
        && rhs.is_empty()
        && contains(&flat, &format!("{assign}{lhs}[i]/{alpha_name};"))
    {
        op = Op::ScalarDiv;
        op_name = "vecdiv_scalar";
    } else if !alpha_name.is_empty()
        && !lhs.is_empty()
        && !rhs.is_empty()
        && contains(&flat, &format!("{assign}{}*{rhs}[i]+{lhs}[i];", alpha_name))
    {
        op = Op::Fma;
        op_name = "fma";
    } else if !lhs.is_empty()
        && !rhs.is_empty()
        && contains(&flat, &format!("{assign}{lhs}[i]+{rhs}[i];"))
    {
        op = Op::Add;
        op_name = "vecadd";
    } else if !lhs.is_empty()
        && !rhs.is_empty()
        && contains(&flat, &format!("{assign}{lhs}[i]-{rhs}[i];"))
    {
        op = Op::Sub;
        op_name = "vecsub";
    } else if !lhs.is_empty()
        && !rhs.is_empty()
        && contains(&flat, &format!("{assign}{lhs}[i]*{rhs}[i];"))
    {
        op = Op::Mul;
        op_name = "vecmul";
    } else if !lhs.is_empty()
        && !rhs.is_empty()
        && contains(&flat, &format!("{assign}{lhs}[i]/{rhs}[i];"))
    {
        op = Op::Div;
        op_name = "vecdiv";
    } else if !lhs.is_empty()
        && !rhs.is_empty()
        && contains(&flat, &format!("{assign}min({lhs}[i],{rhs}[i]);"))
    {
        op = Op::Min;
        op_name = "vecmin";
    } else if !lhs.is_empty()
        && !rhs.is_empty()
        && contains(&flat, &format!("{assign}max({lhs}[i],{rhs}[i]);"))
    {
        op = Op::Max;
        op_name = "vecmax";
    }
    if op == Op::Unknown {
        return Err(TranslateError::Unsupported(
            "kernel body is not a supported elementwise or scalar-broadcast statement".into(),
        ));
    }

    // Fail closed on silent semantic drift: exactly one buffer write, no extra statements.
    let mut writes = 0usize;
    for name in &pointer_names {
        let write = format!("{name}[i]=");
        let mut position = 0usize;
        while let Some(found) = flat[position..].find(&write) {
            writes += 1;
            position += found + write.len();
        }
    }
    if writes != 1 {
        return Err(TranslateError::Unsupported(
            "kernel body must contain exactly one buffer write".into(),
        ));
    }
    let Some(statement_begin) = flat.find(&assign) else {
        return Err(TranslateError::Unsupported(
            "supported assignment is not terminated".into(),
        ));
    };
    let Some(statement_end_rel) = flat[statement_begin..].find(';') else {
        return Err(TranslateError::Unsupported(
            "supported assignment is not terminated".into(),
        ));
    };
    let statement_end = statement_begin + statement_end_rel;
    let suffix = &flat[statement_end + 1..];
    if suffix.chars().count() > 2 {
        return Err(TranslateError::Unsupported(
            "trailing tokens after supported assignment".into(),
        ));
    }
    for c in suffix.chars() {
        if c != '}' && c != ';' {
            return Err(TranslateError::Unsupported(
                "trailing tokens after supported assignment".into(),
            ));
        }
    }
    let allowed_semicolons = if two_d { 4 } else { 2 };
    if flat.matches(';').count() > allowed_semicolons {
        return Err(TranslateError::Unsupported(
            "extra statements in kernel body".into(),
        ));
    }

    let scalar_op = matches!(
        op,
        Op::Scale | Op::ScalarAdd | Op::ScalarSub | Op::ScalarMul | Op::ScalarDiv
    );
    let expected_pointers = if scalar_op { 2 } else { 3 };
    if pointer_names.len() != expected_pointers {
        return Err(TranslateError::Unsupported(format!(
            "expected {expected_pointers} float* buffers for {op_name}"
        )));
    }

    let mut hcsir = format!("hcsir 1\nkernel {kernel_name}\n");
    let _ = writeln!(hcsir, "buffer 0 {} : f32", pointer_names[0]);
    let _ = writeln!(hcsir, "buffer 1 {} : f32", pointer_names[1]);
    if !scalar_op {
        let _ = writeln!(hcsir, "buffer 2 {} : f32", pointer_names[2]);
    }
    if alpha_name.is_empty() {
        hcsir.push_str("const alpha : f32 = 1.0\n");
    } else {
        let _ = writeln!(hcsir, "param {alpha_name} : f32");
    }
    if !beta_name.is_empty() {
        let _ = writeln!(hcsir, "param {beta_name} : f32");
    }
    hcsir.push_str("local_size 64\n\nentry:\n");
    hcsir.push_str("  i = invocation\n");
    let _ = writeln!(hcsir, "  va = load {}, i", pointer_names[0]);
    if !scalar_op {
        let _ = writeln!(hcsir, "  vb = load {}, i", pointer_names[1]);
    }
    match op {
        Op::Add => hcsir.push_str("  sum = add va, vb\n"),
        Op::Sub => hcsir.push_str("  sum = sub va, vb\n"),
        Op::Mul => hcsir.push_str("  sum = mul va, vb\n"),
        Op::Div => hcsir.push_str("  sum = div va, vb\n"),
        Op::Min => hcsir.push_str("  sum = min va, vb\n"),
        Op::Max => hcsir.push_str("  sum = max va, vb\n"),
        Op::Fma => {
            let _ = writeln!(hcsir, "  sum = fma {alpha_name}, vb, va");
        }
        Op::Scale => {
            let _ = writeln!(hcsir, "  sum = mul {alpha_name}, va");
        }
        Op::ScalarAdd => {
            let _ = writeln!(hcsir, "  sum = add va, {alpha_name}");
        }
        Op::ScalarSub => {
            let _ = writeln!(hcsir, "  sum = sub va, {alpha_name}");
        }
        Op::ScalarMul => {
            let _ = writeln!(hcsir, "  sum = mul va, {alpha_name}");
        }
        Op::ScalarDiv => {
            let _ = writeln!(hcsir, "  sum = div va, {alpha_name}");
        }
        Op::Axpby => {
            let _ = writeln!(hcsir, "  ta = mul {alpha_name}, va");
            let _ = writeln!(hcsir, "  tb = mul {beta_name}, vb");
            hcsir.push_str("  sum = add ta, tb\n");
        }
        Op::Unknown => {}
    }
    let _ = writeln!(hcsir, "  store {out_name}, i, sum");
    hcsir.push_str("  ret\n");

    // Report includes the host-code scan of the *original* source.
    let scan_report = scanner::scan(source).ok();
    let (host_manual, host_unsupported) = match &scan_report {
        Some(report) => (report.manual_count, report.unsupported_count),
        None => (0, 0),
    };
    let index_model = if two_d { "2d_row_major" } else { "1d_flat" };
    let mut json = String::with_capacity(256);
    let _ = write!(
        json,
        "{{\"translator\":\"hcsport/1\",\"translated\":1,\"translated_construct\":\"{kernel_name}\",\"operation\":\"{op_name}\",\"index_model\":\"{index_model}\",\"host_manual\":{host_manual},\"host_unsupported\":{host_unsupported},\"note\":\"manual review required for host code and for the i<n guard; dispatch group count must be ceil(n/64)\"}}"
    );

    Ok((hcsir, json))
}
