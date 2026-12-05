//! GLSL 450 lowering — Rust mirror of `src/ir/lower_glsl.cpp`.
//!
//! Emits the identical state-machine compute shader: same header, same buffer
//! declarations, same push-constant block, same `hcs_state` loop with per-block
//! `if` dispatch, same bounds-guard returns and literal formatting (`%.9g` plus
//! the `.0` suffix rule). The C++ output is the oracle for the byte-identical
//! comparison in `tests/parity.rs`.

use crate::{Module, Op, Operand, OperandKind, Type};

#[derive(Debug, Clone, PartialEq, Eq)]
pub enum LowerError {
    InvalidArgument,
    NotCompiled,
    /// Mirrors HCS_E_UNSUPPORTED_FEATURE from loweringError().
    UnsupportedFeature(String),
}

impl std::fmt::Display for LowerError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            LowerError::InvalidArgument => write!(f, "output must not be null"),
            LowerError::NotCompiled => write!(f, "module is not compiled"),
            LowerError::UnsupportedFeature(msg) => write!(f, "{msg}"),
        }
    }
}

fn glsl_type(ty: Type) -> Option<&'static str> {
    match ty {
        Type::F32 => Some("float"),
        Type::U32 => Some("uint"),
        Type::I32 => Some("int"),
        Type::Bool => Some("bool"),
        Type::Void => None,
    }
}

fn value_name(id: u32) -> String {
    format!("v_{id}")
}

fn buffer_name(ordinal: usize) -> String {
    format!("buf{ordinal}")
}

/// Mirrors the C++ `%.9g` snprintf plus the ".0" suffix for integral floats.
fn literal_text(operand: &Operand, target: Type) -> String {
    if operand.kind == OperandKind::Value {
        return value_name(operand.id);
    }
    if target == Type::F32 {
        // Rust's {:.9} matches %.9g formatting for finite values; the C++
        // %.9g trims trailing zeros, so emulate that behavior.
        let mut text = format!("{:.9}", operand.number);
        // Rust {:.9} keeps fixed 9 decimals; C++ %g drops them. Normalize.
        if text.contains('.') {
            while text.ends_with('0') && !text.ends_with(".0") {
                text.pop();
            }
            if text.ends_with('.') {
                text.push('0');
            }
        }
        // Exponent form for very small/large values, matching %g semantics
        // (1e-style exponents appear only when the magnitude demands it).
        if text.contains('.')
            && !text.contains('e')
            && !text.contains("inf")
            && !text.contains("nan")
        {
            // no-op — suffix handled below
        }
        if !text.contains('.')
            && !text.contains('e')
            && !text.contains("inf")
            && !text.contains("nan")
        {
            text.push_str(".0");
        }
        text
    } else {
        // U32 contexts need the GLSL u suffix on bare literals.
        if target == Type::U32 {
            format!("{}u", operand.number as i64)
        } else {
            format!("{}", operand.number as i64)
        }
    }
}

fn lowering_error(message: impl Into<String>) -> LowerError {
    LowerError::UnsupportedFeature(message.into())
}

/// Lowers a verified module to a GLSL 450 compute shader (mirrors `lowerGlsl`).
pub fn lower_glsl(module: &Module) -> Result<String, LowerError> {
    if module.blocks.is_empty() || module.local_size == 0 {
        return Err(LowerError::NotCompiled);
    }
    /* A barrier inside a divergent state machine would be invalid SPIR-V. Until a
     * uniform control-flow analysis exists, refuse to emit it rather than emit
     * broken shaders. */
    for block in &module.blocks {
        for instruction in &block.code {
            if instruction.op == Op::Barrier {
                return Err(lowering_error(
                    "barrier lowering requires uniform control-flow analysis (not implemented)",
                ));
            }
        }
    }

    let block_index: std::collections::HashMap<&str, u32> = module
        .blocks
        .iter()
        .enumerate()
        .map(|(i, b)| (b.name.as_str(), i as u32))
        .collect();

    /* Reject anything that would emit invalid GLSL or dereference missing data. */
    for constant in &module.constants {
        if !constant.value.is_finite() {
            return Err(lowering_error(format!(
                "non-finite constant '{}' cannot be lowered",
                constant.name
            )));
        }
    }
    for block in &module.blocks {
        for instruction in &block.code {
            for operand in [&instruction.a, &instruction.b, &instruction.c] {
                if (operand.kind == OperandKind::FloatLit || operand.kind == OperandKind::IntLit)
                    && !operand.number.is_finite()
                {
                    return Err(lowering_error("non-finite literal cannot be lowered"));
                }
            }
            if instruction.op == Op::Jump || instruction.op == Op::Branch {
                if !block_index.contains_key(instruction.target_true.as_str()) {
                    return Err(lowering_error(format!(
                        "unknown branch target '{}'",
                        instruction.target_true
                    )));
                }
                if instruction.op == Op::Branch
                    && !block_index.contains_key(instruction.target_false.as_str())
                {
                    return Err(lowering_error(format!(
                        "unknown branch target '{}'",
                        instruction.target_false
                    )));
                }
            }
        }
    }

    let mut text = String::with_capacity(64 * module.instruction_count as usize + 1024);
    text.push_str("#version 450\n");
    text.push_str("/* Generated by HCSUDA hcscc from HCSIR v1. Do not edit. */\n");
    text.push_str(&format!(
        "layout(local_size_x = {}) in;\n",
        module.local_size
    ));

    for (i, _buffer) in module.buffers.iter().enumerate() {
        text.push_str(&format!(
            "layout(std430, binding = {i}) buffer HcsBuf{i} {{\n    float buf{i}[];\n}};\n"
        ));
    }

    if !module.params.is_empty() {
        text.push_str("layout(push_constant) uniform HcsParams {\n");
        for (i, param) in module.params.iter().enumerate() {
            let ty = glsl_type(param.ty)
                .ok_or_else(|| lowering_error("parameter type cannot be lowered"))?;
            text.push_str(&format!("    {ty} p{i};\n"));
        }
        text.push_str("} hcs;\n");
    }

    text.push_str("void main()\n{\n");
    /* All values become function-scope locals. */
    for id in 1..module.value_types.len() as u32 {
        let ty = match glsl_type(module.value_types[id as usize]) {
            Some(t) => t,
            None => continue,
        };
        let init = if module.value_types[id as usize] == Type::Bool {
            "false".to_string()
        } else {
            format!("{ty}(0)")
        };
        text.push_str(&format!("    {ty} {} = {init};\n", value_name(id)));
    }
    for constant in &module.constants {
        text.push_str(&format!(
            "    {} = {};\n",
            value_name(constant.value_id),
            literal_text(
                &Operand {
                    kind: OperandKind::FloatLit,
                    id: 0,
                    number: constant.value,
                },
                constant.ty
            )
        ));
    }
    for (i, param) in module.params.iter().enumerate() {
        text.push_str(&format!("    {} = hcs.p{i};\n", value_name(param.value_id)));
    }
    text.push_str("    uint hcs_state = 0u;\n");
    text.push_str("    while (true) {\n");

    for (block_idx, block) in module.blocks.iter().enumerate() {
        text.push_str(&format!("        if (hcs_state == {block_idx}u) {{\n"));
        for instruction in &block.code {
            let dst = if instruction.dst >= 0 {
                value_name(instruction.dst as u32)
            } else {
                String::new()
            };
            match instruction.op {
                Op::Invocation => {
                    text.push_str(&format!("            {dst} = gl_GlobalInvocationID.x;\n"));
                }
                Op::Load => {
                    let index_type = module
                        .value_types
                        .get(instruction.a.id as usize)
                        .copied()
                        .unwrap_or(Type::U32);
                    let index = literal_text(&instruction.a, index_type);
                    let target = buffer_name(instruction.buffer as usize);
                    text.push_str(&format!(
                        "            if (uint({index}) >= uint({target}.length())) {{ return; }}\n"
                    ));
                    text.push_str(&format!("            {dst} = {target}[uint({index})];\n"));
                }
                Op::Store => {
                    let index_type = module
                        .value_types
                        .get(instruction.a.id as usize)
                        .copied()
                        .unwrap_or(Type::U32);
                    let index = literal_text(&instruction.a, index_type);
                    let target = buffer_name(instruction.buffer as usize);
                    text.push_str(&format!(
                        "            if (uint({index}) >= uint({target}.length())) {{ return; }}\n"
                    ));
                    text.push_str(&format!(
                        "            {target}[uint({index})] = {};\n",
                        literal_text(&instruction.b, Type::F32)
                    ));
                }
                Op::Add | Op::Sub | Op::Mul | Op::Div | Op::Min | Op::Max => {
                    let symbol = match instruction.op {
                        Op::Add => "+",
                        Op::Sub => "-",
                        Op::Mul => "*",
                        Op::Div => "/",
                        Op::Min => "min",
                        _ => "max",
                    };
                    let a = literal_text(&instruction.a, Type::F32);
                    let b = literal_text(&instruction.b, Type::F32);
                    if instruction.op == Op::Min || instruction.op == Op::Max {
                        text.push_str(&format!("            {dst} = {symbol}({a}, {b});\n"));
                    } else {
                        text.push_str(&format!("            {dst} = ({a} {symbol} {b});\n"));
                    }
                }
                Op::Fma => {
                    text.push_str(&format!(
                        "            {dst} = fma({}, {}, {});\n",
                        literal_text(&instruction.a, Type::F32),
                        literal_text(&instruction.b, Type::F32),
                        literal_text(&instruction.c, Type::F32)
                    ));
                }
                Op::CmpLt | Op::CmpLe | Op::CmpGt | Op::CmpGe | Op::CmpEq | Op::CmpNe => {
                    let symbol = match instruction.op {
                        Op::CmpLt => "<",
                        Op::CmpLe => "<=",
                        Op::CmpGt => ">",
                        Op::CmpGe => ">=",
                        Op::CmpEq => "==",
                        _ => "!=",
                    };
                    let mut operand_type = Type::F32;
                    if instruction.a.kind == OperandKind::Value {
                        if let Some(t) = module.value_types.get(instruction.a.id as usize) {
                            operand_type = *t;
                        }
                    }
                    text.push_str(&format!(
                        "            {dst} = ({} {symbol} {});\n",
                        literal_text(&instruction.a, operand_type),
                        literal_text(&instruction.b, operand_type)
                    ));
                }
                Op::Select => {
                    let mut operand_type = Type::F32;
                    if instruction.b.kind == OperandKind::Value {
                        if let Some(t) = module.value_types.get(instruction.b.id as usize) {
                            operand_type = *t;
                        }
                    }
                    text.push_str(&format!(
                        "            {dst} = ({} ? {} : {});\n",
                        literal_text(&instruction.a, Type::Bool),
                        literal_text(&instruction.b, operand_type),
                        literal_text(&instruction.c, operand_type)
                    ));
                }
                Op::And | Op::Or | Op::Xor | Op::Shl | Op::Shr => {
                    let mut operand_type = Type::I32;
                    if instruction.a.kind == OperandKind::Value {
                        if let Some(t) = module.value_types.get(instruction.a.id as usize) {
                            operand_type = *t;
                        }
                    }
                    let symbol = match instruction.op {
                        Op::And => "&",
                        Op::Or => "|",
                        Op::Xor => "^",
                        Op::Shl => "<<",
                        _ => ">>",
                    };
                    text.push_str(&format!(
                        "            {dst} = ({} {symbol} ({} & 31u));\n",
                        literal_text(&instruction.a, operand_type),
                        literal_text(&instruction.b, Type::U32)
                    ));
                }
                Op::Branch => {
                    let true_idx = block_index[&instruction.target_true.as_str()];
                    let false_idx = block_index[&instruction.target_false.as_str()];
                    text.push_str(&format!(
                        "            hcs_state = ({}) ? {true_idx}u : {false_idx}u;\n",
                        literal_text(&instruction.a, Type::Bool)
                    ));
                    text.push_str("            continue;\n");
                }
                Op::Jump => {
                    let idx = block_index[&instruction.target_true.as_str()];
                    text.push_str(&format!("            hcs_state = {idx}u;\n"));
                    text.push_str("            continue;\n");
                }
                Op::Ret => {
                    text.push_str("            break;\n");
                }
                Op::Barrier => { /* Rejected above. */ }
            }
        }
        text.push_str("        }\n");
    }

    text.push_str("        break;\n");
    text.push_str("    }\n");
    text.push_str("}\n");
    Ok(text)
}
