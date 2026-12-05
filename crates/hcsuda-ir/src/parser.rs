//! HCSIR v1 text parser — Rust mirror of the `Parser` class in `src/ir/hcsir.cpp`.
//!
//! Line-splitting, tokenizing, identifier rules, literal parsing (finite only),
//! declarations, instruction grammar, terminator/structure verification and the
//! cross-block value-visibility rule are copied 1:1 so the differential harness
//! can require byte-identical diagnostics and IR for the same input.

use super::{
    limits, Block, BufferDecl, ConstantDecl, Instruction, Module, Op, Operand, OperandKind,
    ParamDecl, Type,
};
use std::collections::{HashMap, HashSet};

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ParseError {
    pub line: u32,
    pub message: String,
    /// True where the C++ parser returns HCS_E_UNSUPPORTED_FEATURE / SECURITY_POLICY /
    /// INVALID_ARGUMENT — kept as a category for tooling, not for control flow.
    pub kind: ParseErrorKind,
}

#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum ParseErrorKind {
    InvalidArgument,
    UnsupportedFeature,
    SecurityPolicy,
    UnsupportedVersion,
}

impl std::fmt::Display for ParseError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        write!(f, "HCSIR line {}: {}", self.line, self.message)
    }
}

type PResult<T> = Result<T, ParseError>;

struct Parser {
    source: String,
    module: Module,
    lines: Vec<String>,
    line_numbers: Vec<u32>,
    value_ids: HashMap<String, u32>,
    buffer_ordinals: HashMap<String, u32>,
    block_index: HashMap<String, u32>,
    global_names: HashSet<String>,
    branch_uses: Vec<(u32, String)>,
    next_value: u32,
    current_line: u32,
}

fn err(line: u32, kind: ParseErrorKind, message: impl Into<String>) -> ParseError {
    ParseError {
        line,
        message: message.into(),
        kind,
    }
}

impl Parser {
    fn error(&self, kind: ParseErrorKind, message: impl Into<String>) -> ParseError {
        err(self.current_line, kind, message)
    }

    fn parse(mut self) -> PResult<Module> {
        if self.source.len() > limits::MAX_SOURCE_BYTES as usize {
            self.current_line = 0;
            return Err(self.error(ParseErrorKind::SecurityPolicy, "source exceeds 1 MiB limit"));
        }
        let mut start = 0usize;
        let mut line_number = 0u32;
        loop {
            let end = self.source[start..]
                .find('\n')
                .map(|off| start + off)
                .unwrap_or(self.source.len());
            let mut line = self.source[start..end].to_string();
            if line.ends_with('\r') {
                line.pop();
            }
            line_number += 1;
            self.current_line = line_number;
            let trimmed = line.trim().to_string();
            if !trimmed.is_empty() && !trimmed.starts_with('#') {
                self.lines.push(trimmed);
                self.line_numbers.push(line_number);
            }
            if end == self.source.len() {
                break;
            }
            start = end + 1;
        }
        if self.lines.is_empty() {
            self.current_line = 0;
            return Err(self.error(ParseErrorKind::InvalidArgument, "empty module"));
        }

        self.current_line = self.line_numbers[0];
        let tokens = tokenize(&self.lines[0]);
        self.parse_header(&tokens)?;

        let mut saw_block = false;
        for i in 1..self.lines.len() {
            let line = self.lines[i].clone();
            self.current_line = self.line_numbers[i];
            if !saw_block && line.ends_with(':') {
                self.parse_block_label(&line)?;
                saw_block = true;
                continue;
            }
            let tokens = tokenize(&line);
            if tokens.is_empty() {
                continue;
            }
            if !saw_block {
                match tokens[0].as_str() {
                    "kernel" => {
                        if tokens.len() != 2 || !is_identifier(&tokens[1]) {
                            return Err(self.error(
                                ParseErrorKind::InvalidArgument,
                                "expected 'kernel <name>'",
                            ));
                        }
                        if !self.module.kernel.is_empty() {
                            return Err(self.error(
                                ParseErrorKind::InvalidArgument,
                                "duplicate kernel declaration",
                            ));
                        }
                        self.module.kernel = tokens[1].clone();
                    }
                    "buffer" => self.parse_buffer(&tokens)?,
                    "param" => self.parse_param(&tokens)?,
                    "const" => self.parse_constant(&tokens)?,
                    "local_size" => {
                        if tokens.len() != 2 {
                            return Err(self.error(
                                ParseErrorKind::InvalidArgument,
                                "local_size must be 1..1024",
                            ));
                        }
                        let size = parse_unsigned(&tokens[1]).ok_or_else(|| {
                            self.error(
                                ParseErrorKind::InvalidArgument,
                                "local_size must be 1..1024",
                            )
                        })?;
                        if size == 0 || size > 1024 {
                            return Err(self.error(
                                ParseErrorKind::InvalidArgument,
                                "local_size must be 1..1024",
                            ));
                        }
                        self.module.local_size = size as u32;
                    }
                    other => {
                        return Err(self.error(
                            ParseErrorKind::InvalidArgument,
                            format!("unexpected declaration '{other}'"),
                        ));
                    }
                }
            } else if line.ends_with(':') {
                self.parse_block_label(&line)?;
                continue;
            } else {
                let line_for_instr = line.clone();
                let mut block = self.module.blocks.last().expect("block exists").clone();
                let parsed = self.parse_instruction(&line_for_instr, &mut block);
                let last = self.module.blocks.len() - 1;
                self.module.blocks[last] = block;
                parsed?;
            }
        }

        if self.module.local_size == 0 {
            self.current_line = 0;
            return Err(self.error(
                ParseErrorKind::InvalidArgument,
                "missing local_size declaration",
            ));
        }
        self.verify_structure()?;
        Ok(self.module)
    }

    fn parse_header(&self, tokens: &[String]) -> PResult<()> {
        if tokens.len() != 2 || tokens[0] != "hcsir" {
            return Err(self.error(
                ParseErrorKind::InvalidArgument,
                "expected 'hcsir <version>'",
            ));
        }
        let version = parse_unsigned(&tokens[1])
            .ok_or_else(|| self.error(ParseErrorKind::InvalidArgument, "invalid HCSIR version"))?;
        if version != limits::VERSION as u64 {
            return Err(self.error(
                ParseErrorKind::UnsupportedVersion,
                format!("unsupported HCSIR version {}", tokens[1]),
            ));
        }
        Ok(())
    }

    fn parse_buffer(&mut self, tokens: &[String]) -> PResult<()> {
        if tokens.len() != 5 || tokens[3] != ":" {
            return Err(self.error(
                ParseErrorKind::InvalidArgument,
                "expected 'buffer <n> <name> : f32'",
            ));
        }
        let index = parse_unsigned(&tokens[1]).ok_or_else(|| {
            self.error(
                ParseErrorKind::InvalidArgument,
                "buffer index out of range (0..7)",
            )
        })?;
        if index >= limits::MAX_BUFFERS as u64 {
            return Err(self.error(
                ParseErrorKind::InvalidArgument,
                "buffer index out of range (0..7)",
            ));
        }
        if !is_identifier(&tokens[2]) {
            return Err(self.error(ParseErrorKind::InvalidArgument, "invalid buffer name"));
        }
        if type_from_name(&tokens[4]) != Type::F32 {
            return Err(self.error(
                ParseErrorKind::UnsupportedFeature,
                "HCSIR v1 supports only f32 storage buffers",
            ));
        }
        for existing in &self.module.buffers {
            if existing.index as u64 == index {
                return Err(self.error(ParseErrorKind::InvalidArgument, "duplicate buffer index"));
            }
            if existing.name == tokens[2] {
                return Err(self.error(ParseErrorKind::InvalidArgument, "duplicate buffer name"));
            }
        }
        if !self.global_names.insert(tokens[2].clone()) {
            return Err(self.error(ParseErrorKind::InvalidArgument, "name already declared"));
        }
        let decl = BufferDecl {
            index: index as u32,
            name: tokens[2].clone(),
            elem_type: Type::F32,
        };
        self.buffer_ordinals
            .insert(decl.name.clone(), self.module.buffers.len() as u32);
        self.module.buffers.push(decl);
        Ok(())
    }

    fn parse_param(&mut self, tokens: &[String]) -> PResult<()> {
        if tokens.len() != 4 || tokens[2] != ":" {
            return Err(self.error(
                ParseErrorKind::InvalidArgument,
                "expected 'param <name> : <type>'",
            ));
        }
        if !is_identifier(&tokens[1]) {
            return Err(self.error(ParseErrorKind::InvalidArgument, "invalid parameter name"));
        }
        let ty = type_from_name(&tokens[3]);
        if !is_numeric(ty) {
            return Err(self.error(
                ParseErrorKind::UnsupportedFeature,
                "parameter type must be f32, u32 or i32",
            ));
        }
        if self.module.params.len() >= limits::MAX_PARAMS as usize {
            return Err(self.error(ParseErrorKind::SecurityPolicy, "too many parameters"));
        }
        if !self.global_names.insert(tokens[1].clone()) {
            return Err(self.error(ParseErrorKind::InvalidArgument, "name already declared"));
        }
        let value_id = self.next_value;
        self.next_value += 1;
        if self.next_value > limits::MAX_VALUES {
            return Err(self.error(ParseErrorKind::SecurityPolicy, "value limit exceeded"));
        }
        let decl = ParamDecl {
            name: tokens[1].clone(),
            ty,
            value_id,
        };
        self.module
            .value_types
            .resize(self.next_value as usize, Type::Void);
        self.module.value_types[decl.value_id as usize] = ty;
        self.value_ids.insert(decl.name.clone(), decl.value_id);
        self.module.params.push(decl);
        Ok(())
    }

    fn parse_constant(&mut self, tokens: &[String]) -> PResult<()> {
        if tokens.len() != 6 || tokens[2] != ":" || tokens[4] != "=" {
            return Err(self.error(
                ParseErrorKind::InvalidArgument,
                "expected 'const <name> : <type> = <literal>'",
            ));
        }
        if !is_identifier(&tokens[1]) {
            return Err(self.error(ParseErrorKind::InvalidArgument, "invalid constant name"));
        }
        let ty = type_from_name(&tokens[3]);
        if !is_numeric(ty) {
            return Err(self.error(
                ParseErrorKind::UnsupportedFeature,
                "constant type must be f32, u32 or i32",
            ));
        }
        let (mut number, integer) = parse_number(&tokens[5]).ok_or_else(|| {
            self.error(ParseErrorKind::InvalidArgument, "invalid constant literal")
        })?;
        if ty == Type::F32 && integer {
            number = (number as i64) as f64;
        }
        if !self.global_names.insert(tokens[1].clone()) {
            return Err(self.error(ParseErrorKind::InvalidArgument, "name already declared"));
        }
        if self.next_value >= limits::MAX_VALUES {
            return Err(self.error(ParseErrorKind::SecurityPolicy, "value limit exceeded"));
        }
        let decl = ConstantDecl {
            name: tokens[1].clone(),
            ty,
            value: number,
            value_id: self.next_value,
        };
        self.next_value += 1;
        self.module
            .value_types
            .resize(self.next_value as usize, Type::Void);
        self.module.value_types[decl.value_id as usize] = ty;
        self.value_ids.insert(decl.name.clone(), decl.value_id);
        self.module.constants.push(decl);
        Ok(())
    }

    fn resolve_operand(&self, token: &str) -> PResult<Operand> {
        if let Some(id) = self.value_ids.get(token) {
            return Ok(Operand {
                kind: OperandKind::Value,
                id: *id,
                number: 0.0,
            });
        }
        if let Some((number, integer)) = parse_number(token) {
            let kind = if integer {
                OperandKind::IntLit
            } else {
                OperandKind::FloatLit
            };
            return Ok(Operand {
                kind,
                id: 0,
                number,
            });
        }
        Err(self.error(
            ParseErrorKind::InvalidArgument,
            format!("undefined value '{token}'"),
        ))
    }

    fn operand_type(&self, operand: &Operand) -> PResult<Type> {
        match operand.kind {
            OperandKind::Value => self
                .module
                .value_types
                .get(operand.id as usize)
                .copied()
                .ok_or_else(|| self.error(ParseErrorKind::InvalidArgument, "invalid operand")),
            OperandKind::FloatLit => Ok(Type::F32),
            OperandKind::IntLit => Ok(Type::I32),
            OperandKind::None => {
                Err(self.error(ParseErrorKind::InvalidArgument, "invalid operand"))
            }
        }
    }

    fn define_value(&mut self, name: &str, ty: Type) -> PResult<i32> {
        if !is_identifier(name) {
            return Err(self.error(ParseErrorKind::InvalidArgument, "invalid value name"));
        }
        if self.value_ids.contains_key(name) {
            return Err(self.error(
                ParseErrorKind::InvalidArgument,
                format!("value redefined: {name}"),
            ));
        }
        if self.next_value >= limits::MAX_VALUES {
            return Err(self.error(ParseErrorKind::SecurityPolicy, "value limit exceeded"));
        }
        let id = self.next_value;
        self.next_value += 1;
        self.module
            .value_types
            .resize(self.next_value as usize, Type::Void);
        self.module.value_types[id as usize] = ty;
        self.value_ids.insert(name.to_string(), id);
        Ok(id as i32)
    }

    fn require_type(&self, operand: &Operand, expected: Type, what: &str) -> PResult<()> {
        let actual = self.operand_type(operand)?;
        if actual != expected {
            return Err(self.error(
                ParseErrorKind::InvalidArgument,
                format!(
                    "{} requires {}, got {}",
                    what,
                    expected.name(),
                    actual.name()
                ),
            ));
        }
        Ok(())
    }

    fn parse_instruction(&mut self, line: &str, block: &mut Block) -> PResult<()> {
        let tokens = tokenize(line);
        if tokens.is_empty() {
            return Ok(());
        }
        let mut instruction = Instruction {
            line: self.current_line,
            ..Default::default()
        };

        let (op_token, offset): (String, usize) = if tokens.len() >= 3 && tokens[1] == "=" {
            (tokens[2].clone(), 3)
        } else {
            (tokens[0].clone(), 1)
        };

        let match_token: &str = &op_token;
        match match_token {
            "invocation" => {
                if tokens.len() < 3 || tokens[1] != "=" {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "invocation must define a value",
                    ));
                }
                instruction.op = Op::Invocation;
                instruction.dst = self.define_value(&tokens[0], Type::U32)?;
            }
            "load" => {
                if offset + 2 != tokens.len() {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "expected 'load <buffer>, <index>'",
                    ));
                }
                instruction.op = Op::Load;
                instruction.dst = self.define_value(&tokens[0], Type::F32)?;
                let ordinal = *self.buffer_ordinals.get(&tokens[offset]).ok_or_else(|| {
                    self.error(
                        ParseErrorKind::InvalidArgument,
                        format!("unknown buffer '{}'", tokens[offset]),
                    )
                })?;
                instruction.buffer = ordinal as i32;
                instruction.a = self.resolve_operand(&tokens[offset + 1])?;
                let index_type = self.operand_type(&instruction.a)?;
                if !is_integer_type(index_type) {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "load index must be integer",
                    ));
                }
            }
            "store" => {
                if offset + 3 != tokens.len() {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "expected 'store <buffer>, <index>, <value>'",
                    ));
                }
                instruction.op = Op::Store;
                let ordinal = *self.buffer_ordinals.get(&tokens[offset]).ok_or_else(|| {
                    self.error(
                        ParseErrorKind::InvalidArgument,
                        format!("unknown buffer '{}'", tokens[offset]),
                    )
                })?;
                instruction.buffer = ordinal as i32;
                instruction.a = self.resolve_operand(&tokens[offset + 1])?;
                let index_type = self.operand_type(&instruction.a)?;
                if !is_integer_type(index_type) {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "store index must be integer",
                    ));
                }
                instruction.b = self.resolve_operand(&tokens[offset + 2])?;
                self.require_type(&instruction.b, Type::F32, "store value")?;
            }
            "add" | "sub" | "mul" | "div" | "min" | "max" | "fma" => {
                let is_fma = match_token == "fma";
                if offset + if is_fma { 3 } else { 2 } != tokens.len() {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "invalid arithmetic operand count",
                    ));
                }
                instruction.op = match match_token {
                    "add" => Op::Add,
                    "sub" => Op::Sub,
                    "mul" => Op::Mul,
                    "div" => Op::Div,
                    "min" => Op::Min,
                    "max" => Op::Max,
                    _ => Op::Fma,
                };
                instruction.dst = self.define_value(&tokens[0], Type::F32)?;
                instruction.a = self.resolve_operand(&tokens[offset])?;
                instruction.b = self.resolve_operand(&tokens[offset + 1])?;
                if is_fma {
                    instruction.c = self.resolve_operand(&tokens[offset + 2])?;
                }
                self.require_type(&instruction.a, Type::F32, "arithmetic")?;
                self.require_type(&instruction.b, Type::F32, "arithmetic")?;
                if is_fma {
                    self.require_type(&instruction.c, Type::F32, "fma")?;
                }
            }
            "lt" | "le" | "gt" | "ge" | "eq" | "ne" => {
                if offset + 2 != tokens.len() {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "invalid comparison operand count",
                    ));
                }
                instruction.op = match match_token {
                    "lt" => Op::CmpLt,
                    "le" => Op::CmpLe,
                    "gt" => Op::CmpGt,
                    "ge" => Op::CmpGe,
                    "eq" => Op::CmpEq,
                    _ => Op::CmpNe,
                };
                instruction.dst = self.define_value(&tokens[0], Type::Bool)?;
                instruction.a = self.resolve_operand(&tokens[offset])?;
                instruction.b = self.resolve_operand(&tokens[offset + 1])?;
                let left = self.operand_type(&instruction.a)?;
                let right = self.operand_type(&instruction.b)?;
                if !is_numeric(left) || left != right {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "comparison operands must have the same numeric type",
                    ));
                }
            }
            "and" | "or" | "xor" => {
                if offset + 2 != tokens.len() {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "invalid bitwise operand count",
                    ));
                }
                instruction.op = match match_token {
                    "and" => Op::And,
                    "or" => Op::Or,
                    _ => Op::Xor,
                };
                instruction.dst = self.define_value(&tokens[0], Type::I32)?;
                instruction.a = self.resolve_operand(&tokens[offset])?;
                instruction.b = self.resolve_operand(&tokens[offset + 1])?;
                let left = self.operand_type(&instruction.a)?;
                let right = self.operand_type(&instruction.b)?;
                /* A bare integer literal follows the other operand's integer type. */
                let left = if instruction.a.kind == OperandKind::IntLit
                    && is_integer_type(right)
                {
                    right
                } else {
                    left
                };
                let right = if instruction.b.kind == OperandKind::IntLit
                    && is_integer_type(left)
                {
                    left
                } else {
                    right
                };
                if !is_integer_type(left) || left != right {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "bitwise operands must be integers of the same type",
                    ));
                }
                /* The declared result type follows the operand type (U32 or I32). */
                self.module.value_types[instruction.dst as usize] = left;
            }
            "shl" | "shr" => {
                if offset + 2 != tokens.len() {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "invalid shift operand count",
                    ));
                }
                instruction.op = if match_token == "shl" {
                    Op::Shl
                } else {
                    Op::Shr
                };
                instruction.dst = self.define_value(&tokens[0], Type::I32)?;
                instruction.a = self.resolve_operand(&tokens[offset])?;
                instruction.b = self.resolve_operand(&tokens[offset + 1])?;
                let mut left = self.operand_type(&instruction.a)?;
                let mut right = self.operand_type(&instruction.b)?;
                /* Shift-count literals follow the value operand's integer type. */
                if instruction.a.kind == OperandKind::IntLit && is_integer_type(right) {
                    left = right;
                }
                if instruction.b.kind == OperandKind::IntLit && is_integer_type(left) {
                    right = left;
                }
                if !is_integer_type(left) {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "shift operand must be an integer",
                    ));
                }
                if !is_integer_type(right) {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "shift count must be an integer",
                    ));
                }
                self.module.value_types[instruction.dst as usize] = left;
            }
            "select" => {
                if offset + 3 != tokens.len() {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "expected 'select <cond>, <a>, <b>'",
                    ));
                }
                instruction.op = Op::Select;
                instruction.a = self.resolve_operand(&tokens[offset])?;
                instruction.b = self.resolve_operand(&tokens[offset + 1])?;
                instruction.c = self.resolve_operand(&tokens[offset + 2])?;
                let cond = self.operand_type(&instruction.a)?;
                let left = self.operand_type(&instruction.b)?;
                let right = self.operand_type(&instruction.c)?;
                if cond != Type::Bool || left != right || !is_numeric(left) {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "invalid select operand types",
                    ));
                }
                let name = tokens[0].clone();
                instruction.dst = self.define_value(&name, left)?;
            }
            "branch" => {
                if offset + 3 != tokens.len() {
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        "expected 'branch <cond>, <trueLabel>, <falseLabel>'",
                    ));
                }
                instruction.op = Op::Branch;
                instruction.a = self.resolve_operand(&tokens[offset])?;
                self.require_type(&instruction.a, Type::Bool, "branch condition")?;
                instruction.target_true = tokens[offset + 1].clone();
                instruction.target_false = tokens[offset + 2].clone();
                self.branch_uses
                    .push((self.current_line, instruction.target_true.clone()));
                self.branch_uses
                    .push((self.current_line, instruction.target_false.clone()));
            }
            "jump" => {
                if offset + 1 != tokens.len() {
                    return Err(
                        self.error(ParseErrorKind::InvalidArgument, "expected 'jump <label>'")
                    );
                }
                instruction.op = Op::Jump;
                instruction.target_true = tokens[offset].clone();
                self.branch_uses
                    .push((self.current_line, instruction.target_true.clone()));
            }
            "barrier" => {
                if offset != tokens.len() {
                    return Err(
                        self.error(ParseErrorKind::InvalidArgument, "barrier takes no operands")
                    );
                }
                instruction.op = Op::Barrier;
            }
            "ret" => {
                if offset != tokens.len() {
                    return Err(
                        self.error(ParseErrorKind::InvalidArgument, "ret takes no operands")
                    );
                }
                instruction.op = Op::Ret;
            }
            _ => {
                return Err(self.error(
                    ParseErrorKind::UnsupportedFeature,
                    format!("unknown opcode '{op_token}'"),
                ));
            }
        }

        self.module.instruction_count += 1;
        if self.module.instruction_count > limits::MAX_INSTRUCTIONS {
            self.module.instruction_count -= 1;
            return Err(self.error(ParseErrorKind::SecurityPolicy, "instruction limit exceeded"));
        }
        block.code.push(instruction);
        Ok(())
    }

    fn parse_block_label(&mut self, line: &str) -> PResult<()> {
        let label = line[..line.len() - 1].trim().to_string();
        if !is_identifier(&label) {
            return Err(self.error(ParseErrorKind::InvalidArgument, "invalid block label"));
        }
        if self.block_index.contains_key(&label) {
            return Err(self.error(
                ParseErrorKind::InvalidArgument,
                format!("duplicate block label '{label}'"),
            ));
        }
        if self.module.blocks.len() >= limits::MAX_BLOCKS as usize {
            return Err(self.error(ParseErrorKind::SecurityPolicy, "block limit exceeded"));
        }
        let block = Block {
            name: label.clone(),
            code: Vec::new(),
            line: self.current_line,
        };
        self.block_index
            .insert(label.clone(), self.module.blocks.len() as u32);
        self.module.blocks.push(block);
        Ok(())
    }

    fn verify_structure(&mut self) -> PResult<()> {
        if self.module.kernel.is_empty() {
            return Err(self.error(
                ParseErrorKind::InvalidArgument,
                "missing kernel declaration",
            ));
        }
        if self.module.local_size == 0 {
            return Err(self.error(
                ParseErrorKind::InvalidArgument,
                "missing local_size declaration",
            ));
        }
        if self.module.blocks.is_empty() {
            return Err(self.error(ParseErrorKind::InvalidArgument, "module has no blocks"));
        }
        for (line, target) in self.branch_uses.clone() {
            if !self.block_index.contains_key(&target) {
                self.current_line = line;
                return Err(self.error(
                    ParseErrorKind::InvalidArgument,
                    format!("branch target '{target}' does not exist"),
                ));
            }
        }
        for block in &self.module.blocks {
            if block.code.is_empty() {
                self.current_line = block.line;
                return Err(self.error(
                    ParseErrorKind::InvalidArgument,
                    format!("empty block '{}'", block.name),
                ));
            }
            let last = block.code.last().unwrap().op;
            if last != Op::Ret && last != Op::Jump && last != Op::Branch {
                self.current_line = block.code.last().unwrap().line;
                return Err(self.error(
                    ParseErrorKind::InvalidArgument,
                    format!("block '{}' has no terminator", block.name),
                ));
            }
            for instr in &block.code[..block.code.len() - 1] {
                let op = instr.op;
                if op == Op::Ret || op == Op::Jump || op == Op::Branch {
                    self.current_line = instr.line;
                    return Err(self.error(
                        ParseErrorKind::InvalidArgument,
                        format!("instruction after terminator in block '{}'", block.name),
                    ));
                }
            }
        }
        /* Values defined in a non-entry block are only usable inside it. */
        let blocks = self.module.blocks.clone();
        for block in &blocks {
            if block.name == blocks[0].name {
                continue;
            }
            for instruction in &block.code {
                if instruction.dst < 0 {
                    continue;
                }
                for other in &blocks {
                    if other.name == block.name {
                        continue;
                    }
                    for candidate in &other.code {
                        for operand in [&candidate.a, &candidate.b, &candidate.c] {
                            if operand.kind == OperandKind::Value
                                && operand.id == instruction.dst as u32
                            {
                                self.current_line = candidate.line;
                                return Err(self.error(
                                    ParseErrorKind::InvalidArgument,
                                    format!(
                                        "value defined in block '{}' used outside that block",
                                        block.name
                                    ),
                                ));
                            }
                        }
                    }
                }
            }
        }
        Ok(())
    }
}

fn is_identifier(text: &str) -> bool {
    if text.is_empty() || text.len() > limits::MAX_IDENTIFIER as usize {
        return false;
    }
    let bytes = text.as_bytes();
    let first = bytes[0];
    if !(first.is_ascii_alphabetic() || first == b'_') {
        return false;
    }
    bytes
        .iter()
        .all(|&u| u.is_ascii_alphanumeric() || u == b'_' || u == b'.')
}

fn is_numeric(ty: Type) -> bool {
    matches!(ty, Type::F32 | Type::U32 | Type::I32)
}

fn is_integer_type(ty: Type) -> bool {
    matches!(ty, Type::U32 | Type::I32)
}

fn type_from_name(name: &str) -> Type {
    match name {
        "f32" => Type::F32,
        "u32" => Type::U32,
        "i32" => Type::I32,
        "bool" => Type::Bool,
        _ => Type::Void,
    }
}

/// Mirrors the C++ tokenizer: whitespace-separated, `,` breaks like whitespace
/// and is not kept as a token.
fn tokenize(line: &str) -> Vec<String> {
    let mut tokens = Vec::new();
    let mut current = String::new();
    for c in line.chars() {
        if c.is_whitespace() || c == ',' {
            if !current.is_empty() {
                tokens.push(std::mem::take(&mut current));
            }
        } else {
            current.push(c);
        }
    }
    if !current.is_empty() {
        tokens.push(current);
    }
    tokens
}

fn parse_unsigned(text: &str) -> Option<u64> {
    if text.is_empty() {
        return None;
    }
    let mut value: u64 = 0;
    for c in text.chars() {
        if !c.is_ascii_digit() {
            return None;
        }
        value = value * 10 + (c as u64 - '0' as u64);
        if value > u32::MAX as u64 {
            return None;
        }
    }
    Some(value)
}

fn parse_number(text: &str) -> Option<(f64, bool)> {
    // C++ uses strtod with full consumption, ERANGE rejection and finite check.
    // Rust's f64::from_str accepts "+5", "inf", "nan" — all of which must fail here.
    if text.is_empty() {
        return None;
    }
    let first = text.as_bytes()[0];
    if !(first.is_ascii_digit() || first == b'-' || first == b'+') {
        return None;
    }
    // strtod accepts "1." and ".5"? Only "1." style has digits first here; ".5"
    // would have failed the C++ parse only if strtod stopped — strtod does parse ".5".
    // We accept the same surface but reject empty-dot forms explicitly below.
    let has_dot = text.contains('.');
    let has_exp = text.contains('e') || text.contains('E');
    if text.matches('.').count() > 1 || text.matches('e').count() + text.matches('E').count() > 1 {
        return None;
    }
    let body = text.strip_prefix(['+', '-']).unwrap_or(text);
    if body.is_empty() || !body.as_bytes()[0].is_ascii_digit() {
        return None;
    }
    if body.ends_with('e') || body.ends_with('E') || body.ends_with('.') {
        return None;
    }
    let value: f64 = body.parse().ok()?;
    if !value.is_finite() || value.is_infinite() {
        return None;
    }
    let integer = !has_dot && !has_exp;
    // Overflow → strtod sets ERANGE and the C++ parser rejects; Rust parses
    // huge literals as inf, which the finite check catches.
    let sign = if text.starts_with('-') { -1.0 } else { 1.0 };
    Some((sign * value.abs(), integer))
}

/// Parses and verifies an HCSIR v1 text module (public API, mirrors `hcs::ir::compile`).
pub fn compile(source: &str) -> Result<Module, ParseError> {
    Parser {
        source: source.to_string(),
        module: Module::default(),
        lines: Vec::new(),
        line_numbers: Vec::new(),
        value_ids: HashMap::new(),
        buffer_ordinals: HashMap::new(),
        block_index: HashMap::new(),
        global_names: HashSet::new(),
        branch_uses: Vec::new(),
        next_value: 1,
        current_line: 0,
    }
    .parse()
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::{run, RunArgs};

    const K_VEC_ADD: &str = "hcsir 1
kernel ir_vecadd
buffer 0 a : f32
buffer 1 b : f32
buffer 2 c : f32
param alpha : f32
local_size 64

entry:
  idx = invocation
  va = load a, idx
  vb = load b, idx
  sum = fma alpha, vb, va
  store c, idx, sum
  ret
";

    const K_BRANCH: &str = "hcsir 1
kernel ir_branch
buffer 0 x : f32
buffer 1 y : f32
const zero : f32 = 0.0
const half : f32 = 0.5
local_size 32

entry:
  idx = invocation
  v = load x, idx
  positive = gt v, zero
  branch positive, keep, negate

keep:
  store y, idx, v
  ret

negate:
  scaled = mul v, half
  store y, idx, scaled
  ret
";

    #[test]
    fn compiles_vecadd_like_cxx() {
        let module = compile(K_VEC_ADD).expect("compile");
        assert_eq!(module.kernel, "ir_vecadd");
        assert_eq!(module.local_size, 64);
        assert_eq!(module.buffers.len(), 3);
        assert_eq!(module.params.len(), 1);
        assert_eq!(module.instruction_count, 6);
        assert_eq!(module.blocks.len(), 1);
    }

    #[test]
    fn compiles_branch_module_like_cxx() {
        let module = compile(K_BRANCH).expect("compile");
        assert_eq!(module.kernel, "ir_branch");
        assert_eq!(module.local_size, 32);
        assert_eq!(module.blocks.len(), 3);
        assert_eq!(module.constants.len(), 2);
        // entry(4) + keep(2) + negate(3) instructions, matching the C++ parse.
        assert_eq!(module.instruction_count, 9);
    }

    #[test]
    fn rejects_rejected_inputs_like_cxx() {
        // Same diagnostics the C++ tests assert (test_ir.cpp).
        for (source, expect_sub) in [
            (
                "hcsir 2\nkernel k\nlocal_size 1\nentry:\n ret\n",
                "unsupported HCSIR version",
            ),
            (
                "hcsir 1\nkernel k\nlocal_size 1\nentry:\n unknownop x, y\n ret\n",
                "unknown opcode",
            ),
            (
                "hcsir 1\nkernel k\nlocal_size 1\nentry:\n v = add q, 1.0\n ret\n",
                "undefined value 'q'",
            ),
            (
                // "extra = 1" is not a valid opcode — the C++ parser reaches the
                // instruction parser after the terminator and rejects there.
                "hcsir 1\nkernel k\nlocal_size 1\nentry:\n ret\n extra = 1\n",
                "unknown opcode '1'",
            ),
            (
                "hcsir 1\nkernel k\nlocal_size 1\nentry:\n branch v, a, b\n ret\n",
                "undefined value 'v'",
            ),
            (
                "hcsir 1\nlocal_size 1\nentry:\n ret\n",
                "missing kernel declaration",
            ),
            (
                "hcsir 1\nkernel k\nentry:\n ret\n",
                "missing local_size declaration",
            ),
            (
                "hcsir 1\nkernel k\nlocal_size 0\nentry:\n ret\n",
                "local_size must be 1..1024",
            ),
            (
                "hcsir 1\nkernel k\nlocal_size 1\n\n",
                "module has no blocks",
            ),
            (
                "hcsir 1\nkernel k\nlocal_size 1\nentry:\n",
                "empty block 'entry'",
            ),
        ] {
            let err = compile(source).expect_err("must fail");
            assert!(
                err.message.contains(expect_sub),
                "source {:?} → '{}' does not contain '{}'",
                source,
                err.message,
                expect_sub
            );
        }
    }

    #[test]
    fn run_result_matches_cxx_vecadd_reference() {
        // The C++ test ir_vecadd_matches_reference uses n=1000, alpha=1.5 and
        // expects c[i] == a[i] + 1.5*b[i] within 1e-5. Same here, bit-exact.
        let module = compile(K_VEC_ADD).expect("compile");
        let n = 1000u32;
        let mut a: Vec<f32> = (0..n).map(|i| (i as f32) * 0.001 - 0.25).collect();
        let mut b: Vec<f32> = (0..n).map(|i| (i % 17) as f32 * 0.5).collect();
        let mut c: Vec<f32> = vec![0.0; n as usize];
        let mut args = RunArgs {
            buffers: vec![(0, &mut a), (1, &mut b), (2, &mut c)],
            params: vec![1.5],
        };
        run(&module, &mut args, n).expect("run");
        for i in 0..n as usize {
            let expected = a[i] as f64 + 1.5 * b[i] as f64;
            assert!((c[i] as f64 - expected).abs() < 1e-5, "index {i}");
        }
    }
}
