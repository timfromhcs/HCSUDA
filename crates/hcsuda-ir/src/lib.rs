//! hcsuda-ir — HCSIR v1 data model, verifier and deterministic CPU interpreter.
//!
//! Rust mirror of `src/ir/hcsir.{h,cpp}` (HCSUDA 10.x). The C++ interpreter is the
//! oracle; the differential harness (`tests/rust/ir_diff.py`) requires bit-equal
//! results for generated IR programs. Semantics intentionally copied 1:1:
//! all arithmetic is carried in f64, Load/Store indices are checked against the
//! element count, Branch/Jump resolve through a block-name map, and a bounded
//! step counter prevents runaway loops.

pub mod lower_glsl;
pub mod parser;

pub use lower_glsl::{lower_glsl, LowerError};
pub use parser::{compile, ParseError, ParseErrorKind};

/// Source/serialization bounds, mirrored from `hcsir.h`.
pub mod limits {
    pub const MAX_SOURCE_BYTES: u32 = 1 << 20;
    pub const MAX_INSTRUCTIONS: u32 = 4096;
    pub const MAX_VALUES: u32 = 256;
    pub const MAX_BLOCKS: u32 = 64;
    pub const MAX_BUFFERS: u32 = 8;
    pub const MAX_PARAMS: u32 = 16;
    pub const MAX_IDENTIFIER: u32 = 128;
    pub const MAX_STEPS_PER_INVOCATION: u32 = 100_000;
    pub const VERSION: u32 = 1;
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash, Default)]
pub enum Type {
    #[default]
    Void,
    F32,
    U32,
    I32,
    Bool,
}

impl Type {
    pub fn name(self) -> &'static str {
        match self {
            Type::Void => "void",
            Type::F32 => "f32",
            Type::U32 => "u32",
            Type::I32 => "i32",
            Type::Bool => "bool",
        }
    }

    pub fn from_name(name: &str) -> Option<Type> {
        match name {
            "void" => Some(Type::Void),
            "f32" => Some(Type::F32),
            "u32" => Some(Type::U32),
            "i32" => Some(Type::I32),
            "bool" => Some(Type::Bool),
            _ => None,
        }
    }
}

#[derive(Debug, Clone, Copy, PartialEq, Eq, Hash)]
pub enum Op {
    Invocation,
    Load,
    Store,
    Add,
    Sub,
    Mul,
    Div,
    Fma,
    Min,
    Max,
    CmpLt,
    CmpLe,
    CmpGt,
    CmpGe,
    CmpEq,
    CmpNe,
    Select,
    Branch,
    Jump,
    Barrier,
    Ret,
    /// V19-006 integer bitwise/shift ops (HCSIR v1 additive extension).
    And,
    Or,
    Xor,
    Shl,
    Shr,
}

pub const ALL_OPS: [Op; 26] = [
    Op::Invocation,
    Op::Load,
    Op::Store,
    Op::Add,
    Op::Sub,
    Op::Mul,
    Op::Div,
    Op::Fma,
    Op::Min,
    Op::Max,
    Op::CmpLt,
    Op::CmpLe,
    Op::CmpGt,
    Op::CmpGe,
    Op::CmpEq,
    Op::CmpNe,
    Op::Select,
    Op::Branch,
    Op::Jump,
    Op::Barrier,
    Op::Ret,
    Op::And,
    Op::Or,
    Op::Xor,
    Op::Shl,
    Op::Shr,
];

impl Op {
    /// Exact C++ `opName` spelling — the differential harness compares these.
    pub fn name(self) -> &'static str {
        match self {
            Op::Invocation => "invocation",
            Op::Load => "load",
            Op::Store => "store",
            Op::Add => "add",
            Op::Sub => "sub",
            Op::Mul => "mul",
            Op::Div => "div",
            Op::Fma => "fma",
            Op::Min => "min",
            Op::Max => "max",
            Op::CmpLt => "lt",
            Op::CmpLe => "le",
            Op::CmpGt => "gt",
            Op::CmpGe => "ge",
            Op::CmpEq => "eq",
            Op::CmpNe => "ne",
            Op::Select => "select",
            Op::Branch => "branch",
            Op::Jump => "jump",
            Op::Barrier => "barrier",
            Op::Ret => "ret",
            Op::And => "and",
            Op::Or => "or",
            Op::Xor => "xor",
            Op::Shl => "shl",
            Op::Shr => "shr",
        }
    }

    pub fn from_name(name: &str) -> Option<Op> {
        ALL_OPS.iter().copied().find(|op| op.name() == name)
    }
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub enum OperandKind {
    None,
    Value,
    FloatLit,
    IntLit,
}

#[derive(Debug, Clone, Copy, PartialEq)]
pub struct Operand {
    pub kind: OperandKind,
    pub id: u32,
    pub number: f64,
}

impl Default for Operand {
    fn default() -> Self {
        Operand {
            kind: OperandKind::None,
            id: 0,
            number: 0.0,
        }
    }
}

impl Operand {
    pub const NONE: Operand = Operand {
        kind: OperandKind::None,
        id: 0,
        number: 0.0,
    };

    pub fn value(id: u32) -> Operand {
        Operand {
            kind: OperandKind::Value,
            id,
            number: 0.0,
        }
    }

    pub fn float_lit(number: f64) -> Operand {
        Operand {
            kind: OperandKind::FloatLit,
            id: 0,
            number,
        }
    }

    pub fn int_lit(number: i64) -> Operand {
        Operand {
            kind: OperandKind::IntLit,
            id: 0,
            number: number as f64,
        }
    }
}

#[derive(Debug, Clone)]
pub struct Instruction {
    pub op: Op,
    pub dst: i32,
    pub a: Operand,
    pub b: Operand,
    pub c: Operand,
    pub buffer: i32,
    pub target_true: String,
    pub target_false: String,
    pub line: u32,
}

impl Default for Instruction {
    fn default() -> Self {
        Instruction {
            op: Op::Ret,
            dst: -1,
            a: Operand::NONE,
            b: Operand::NONE,
            c: Operand::NONE,
            buffer: -1,
            target_true: String::new(),
            target_false: String::new(),
            line: 0,
        }
    }
}

#[derive(Debug, Clone, Default)]
pub struct Block {
    pub name: String,
    pub code: Vec<Instruction>,
    pub line: u32,
}

#[derive(Debug, Clone, Default)]
pub struct BufferDecl {
    pub index: u32,
    pub name: String,
    pub elem_type: Type,
}

#[derive(Debug, Clone, Default)]
pub struct ParamDecl {
    pub name: String,
    pub ty: Type,
    pub value_id: u32,
}

#[derive(Debug, Clone, Default)]
pub struct ConstantDecl {
    pub name: String,
    pub ty: Type,
    pub value: f64,
    pub value_id: u32,
}

#[derive(Debug, Clone, Default)]
pub struct Module {
    pub kernel: String,
    pub buffers: Vec<BufferDecl>,
    pub params: Vec<ParamDecl>,
    pub constants: Vec<ConstantDecl>,
    pub blocks: Vec<Block>,
    pub value_types: Vec<Type>,
    pub local_size: u32,
    pub instruction_count: u32,
}

#[derive(Debug, Clone, PartialEq)]
pub enum RunError {
    /// Out-of-bounds Load/Store on a named buffer (mirrors HCS_E_INVALID_ARGUMENT).
    OutOfBounds(String),
    /// Step limit exceeded (mirrors HCS_E_SECURITY_POLICY).
    StepLimit,
    /// Control flow left the module / block fell through (mirrors HCS_E_INTERNAL).
    Internal(&'static str),
}

impl std::fmt::Display for RunError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        match self {
            RunError::OutOfBounds(name) => write!(f, "out of bounds in buffer '{name}'"),
            RunError::StepLimit => write!(
                f,
                "instruction step limit exceeded (possible infinite loop)"
            ),
            RunError::Internal(msg) => write!(f, "{msg}"),
        }
    }
}

/// Host-side run inputs. Buffers are f32 slices; `sizes` are element counts
/// (the C++ ABI takes byte counts and divides by sizeof(float) — the Rust
/// binding takes element counts directly so a slice cannot lie about its size).
pub struct RunArgs<'a> {
    pub buffers: Vec<(u32, &'a mut [f32])>,
    pub params: Vec<f64>,
}

/// Deterministic CPU interpreter, semantics-identical to `hcs::ir::run`.
pub fn run(module: &Module, args: &mut RunArgs<'_>, invocation_count: u32) -> Result<(), RunError> {
    let mut values = vec![0.0f64; module.value_types.len().max(1)];
    // Constants first, then params — order matters because params bind by
    // *position* (args.params[p] for the p-th declared param), exactly as the
    // C++ interpreter does. Constants occupy earlier value ids, so binding
    // them first then overwriting ids for params preserves C++ semantics.
    for constant in &module.constants {
        values[constant.value_id as usize] = constant.value;
    }
    for (p, param) in module.params.iter().enumerate() {
        let value = args.params.get(p).copied().unwrap_or(0.0);
        values[param.value_id as usize] = value;
    }

    let block_index: std::collections::HashMap<&str, u32> = module
        .blocks
        .iter()
        .enumerate()
        .map(|(i, b)| (b.name.as_str(), i as u32))
        .collect();

    let mut buffer_map: std::collections::HashMap<u32, usize> = std::collections::HashMap::new();
    for (slot, decl) in module.buffers.iter().enumerate() {
        buffer_map.insert(decl.index, slot);
    }

    for invocation in 0..invocation_count {
        let mut block: u32 = 0;
        let mut steps: u32 = 0;
        let mut finished = false;
        while !finished {
            if block as usize >= module.blocks.len() {
                return Err(RunError::Internal("control flow left the module"));
            }
            let current = module.blocks[block as usize].clone();
            let mut next_block: Option<u32> = None;
            let mut terminated = false;
            for instruction in &current.code {
                steps += 1;
                if steps > limits::MAX_STEPS_PER_INVOCATION {
                    return Err(RunError::StepLimit);
                }
                match instruction.op {
                    Op::Invocation => {
                        values[instruction.dst as usize] = invocation as f64;
                    }
                    Op::Load => {
                        let index_value = operand_value(&instruction.a, &values);
                        let slot = buffer_slot(&buffer_map, instruction.buffer)
                            .ok_or(RunError::Internal("load references unknown buffer"))?;
                        let count = buffer_count(args, module, instruction.buffer);
                        if !(0.0..count as f64).contains(&index_value) {
                            return Err(RunError::OutOfBounds(module.buffers[slot].name.clone()));
                        }
                        values[instruction.dst as usize] =
                            buffer_slice(args, module, instruction.buffer)[index_value as usize]
                                as f64;
                    }
                    Op::Store => {
                        let index_value = operand_value(&instruction.a, &values);
                        let store_value = operand_value(&instruction.b, &values);
                        let slot = buffer_slot(&buffer_map, instruction.buffer)
                            .ok_or(RunError::Internal("store references unknown buffer"))?;
                        let count = buffer_count(args, module, instruction.buffer);
                        if !(0.0..count as f64).contains(&index_value) {
                            return Err(RunError::OutOfBounds(module.buffers[slot].name.clone()));
                        }
                        buffer_slice(args, module, instruction.buffer)[index_value as usize] =
                            store_value as f32;
                    }
                    Op::Add | Op::Sub | Op::Mul | Op::Div | Op::Fma | Op::Min | Op::Max => {
                        let a = operand_value(&instruction.a, &values);
                        let b = operand_value(&instruction.b, &values);
                        let result = match instruction.op {
                            Op::Add => a + b,
                            Op::Sub => a - b,
                            Op::Mul => a * b,
                            Op::Div => a / b,
                            Op::Fma => a * b + operand_value(&instruction.c, &values),
                            Op::Min => a.min(b),
                            Op::Max => a.max(b),
                            _ => unreachable!("arm guard"),
                        };
                        values[instruction.dst as usize] = result;
                    }
                    Op::CmpLt | Op::CmpLe | Op::CmpGt | Op::CmpGe | Op::CmpEq | Op::CmpNe => {
                        let a = operand_value(&instruction.a, &values);
                        let b = operand_value(&instruction.b, &values);
                        let result = match instruction.op {
                            Op::CmpLt => a < b,
                            Op::CmpLe => a <= b,
                            Op::CmpGt => a > b,
                            Op::CmpGe => a >= b,
                            Op::CmpEq => a == b,
                            Op::CmpNe => a != b,
                            _ => unreachable!("arm guard"),
                        };
                        values[instruction.dst as usize] = if result { 1.0 } else { 0.0 };
                    }
                    Op::Select => {
                        let cond = operand_value(&instruction.a, &values);
                        let a = operand_value(&instruction.b, &values);
                        let b = operand_value(&instruction.c, &values);
                        values[instruction.dst as usize] = if cond != 0.0 { a } else { b };
                    }
                    Op::And | Op::Or | Op::Xor | Op::Shl | Op::Shr => {
                        /* Integer ops run on the exact int32/uint32 bit pattern;
                         * shift counts mask to 0..31 exactly like GLSL shifts. */
                        let operand_type = if instruction.a.kind == OperandKind::Value {
                            module
                                .value_types
                                .get(instruction.a.id as usize)
                                .copied()
                                .unwrap_or(Type::I32)
                        } else {
                            Type::I32
                        };
                        let a_int = operand_value(&instruction.a, &values) as i64;
                        let b_int = operand_value(&instruction.b, &values) as i64;
                        let shift_mask = (b_int as u32) & 31;
                        let result: i64 = if operand_type == Type::U32 {
                            let ua = a_int as u32;
                            let ub = b_int as u32;
                            match instruction.op {
                                Op::And => (ua & ub) as i64,
                                Op::Or => (ua | ub) as i64,
                                Op::Xor => (ua ^ ub) as i64,
                                Op::Shl => (ua.wrapping_shl(shift_mask)) as i64,
                                _ => (ua.wrapping_shr(shift_mask)) as i64,
                            }
                        } else {
                            let ia = a_int as i32;
                            let ib = b_int as i32;
                            match instruction.op {
                                Op::And => (ia & ib) as i64,
                                Op::Or => (ia | ib) as i64,
                                Op::Xor => (ia ^ ib) as i64,
                                Op::Shl => ((ia as u32).wrapping_shl(shift_mask)) as i32 as i64,
                                _ => (ia.wrapping_shr(shift_mask)) as i64, // arithmetic shift
                            }
                        };
                        values[instruction.dst as usize] = result as f64;
                    }
                    Op::Branch => {
                        let cond = operand_value(&instruction.a, &values);
                        let target = if cond != 0.0 {
                            &instruction.target_true
                        } else {
                            &instruction.target_false
                        };
                        next_block = Some(
                            *block_index
                                .get(target.as_str())
                                .ok_or(RunError::Internal("branch target missing"))?,
                        );
                        terminated = true;
                    }
                    Op::Jump => {
                        next_block = Some(
                            *block_index
                                .get(instruction.target_true.as_str())
                                .ok_or(RunError::Internal("jump target missing"))?,
                        );
                        terminated = true;
                    }
                    Op::Barrier => {} // CPU interpreter is single-threaded per invocation
                    Op::Ret => {
                        terminated = true;
                        finished = true;
                    }
                }
                if terminated {
                    break;
                }
            }
            if !terminated {
                return Err(RunError::Internal(
                    "block fell through without a terminator",
                ));
            }
            if let Some(next) = next_block {
                block = next;
            }
        }
    }
    Ok(())
}

fn buffer_slot(map: &std::collections::HashMap<u32, usize>, buffer: i32) -> Option<usize> {
    if buffer < 0 {
        return None;
    }
    map.get(&(buffer as u32)).copied()
}

fn buffer_slice<'a>(args: &'a mut RunArgs<'_>, module: &Module, buffer: i32) -> &'a mut [f32] {
    let decl_index = module.buffers.iter().find(|d| d.index as i32 == buffer);
    let index = decl_index.expect("checked by caller").index;
    let (_id, slice) = args
        .buffers
        .iter_mut()
        .find(|(id, _)| *id == index)
        .expect("run contract: caller binds every declared buffer");
    slice
}

fn buffer_count(args: &RunArgs<'_>, module: &Module, buffer: i32) -> usize {
    let decl_index = module.buffers.iter().find(|d| d.index as i32 == buffer);
    let index = decl_index.expect("checked by caller").index;
    args.buffers
        .iter()
        .find(|(id, _)| *id == index)
        .map(|(_, s)| s.len())
        .unwrap_or(0)
}

/// Mirrors C++ `operandValue`: Value reads the register file, literals read
/// their own number, None yields 0.0 (the C++ helper writes 0 first).
fn operand_value(operand: &Operand, values: &[f64]) -> f64 {
    match operand.kind {
        OperandKind::Value => values[operand.id as usize],
        OperandKind::FloatLit | OperandKind::IntLit => operand.number,
        OperandKind::None => 0.0,
    }
}
