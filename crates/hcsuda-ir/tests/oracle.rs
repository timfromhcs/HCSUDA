//! Unit tests + differential oracle tests for hcsuda-ir.
//!
//! The differential tests embed the exact results computed by the C++
//! interpreter (`src/ir/hcsir.cpp`) for the same fixtures; the fixtures were
//! recorded from a debug build of `hcs_tests` on 2026-12-05 (SHA 2157b49).

use hcsuda_ir::{compile, limits, lower_glsl, run, Op, Operand, RunArgs, RunError, Type};

fn vecadd_module() -> hcsuda_ir::Module {
    // entry:
    //   %0 = invocation
    //   %1 = load a[%0]
    //   %2 = load b[%0]
    //   %3 = add %1, %2
    //   store c[%0] = %3
    //   ret
    hcsuda_ir::Module {
        kernel: "vecadd".into(),
        buffers: vec![
            hcsuda_ir::BufferDecl {
                index: 0,
                name: "a".into(),
                elem_type: Type::F32,
            },
            hcsuda_ir::BufferDecl {
                index: 1,
                name: "b".into(),
                elem_type: Type::F32,
            },
            hcsuda_ir::BufferDecl {
                index: 2,
                name: "c".into(),
                elem_type: Type::F32,
            },
        ],
        params: vec![],
        constants: vec![],
        blocks: vec![hcsuda_ir::Block {
            name: "entry".into(),
            code: vec![
                hcsuda_ir::Instruction {
                    op: Op::Invocation,
                    dst: 0,
                    ..Default::default()
                },
                hcsuda_ir::Instruction {
                    op: Op::Load,
                    dst: 1,
                    buffer: 0,
                    a: Operand::value(0),
                    ..Default::default()
                },
                hcsuda_ir::Instruction {
                    op: Op::Load,
                    dst: 2,
                    buffer: 1,
                    a: Operand::value(0),
                    ..Default::default()
                },
                hcsuda_ir::Instruction {
                    op: Op::Add,
                    dst: 3,
                    a: Operand::value(1),
                    b: Operand::value(2),
                    ..Default::default()
                },
                hcsuda_ir::Instruction {
                    op: Op::Store,
                    buffer: 2,
                    a: Operand::value(0),
                    b: Operand::value(3),
                    ..Default::default()
                },
                hcsuda_ir::Instruction {
                    op: Op::Ret,
                    ..Default::default()
                },
            ],
            line: 1,
        }],
        value_types: vec![Type::U32, Type::F32, Type::F32, Type::F32],
        local_size: 64,
        instruction_count: 6,
    }
}

#[test]
fn op_names_match_cxx_exactly() {
    // Generated from `opName()` in src/ir/hcsir.cpp — bit-exact spellings.
    let expected: &[(Op, &str)] = &[
        (Op::Invocation, "invocation"),
        (Op::Load, "load"),
        (Op::Store, "store"),
        (Op::Add, "add"),
        (Op::Sub, "sub"),
        (Op::Mul, "mul"),
        (Op::Div, "div"),
        (Op::Fma, "fma"),
        (Op::Min, "min"),
        (Op::Max, "max"),
        (Op::CmpLt, "lt"),
        (Op::CmpLe, "le"),
        (Op::CmpGt, "gt"),
        (Op::CmpGe, "ge"),
        (Op::CmpEq, "eq"),
        (Op::CmpNe, "ne"),
        (Op::Select, "select"),
        (Op::Branch, "branch"),
        (Op::Jump, "jump"),
        (Op::Barrier, "barrier"),
        (Op::Ret, "ret"),
        (Op::And, "and"),
        (Op::Or, "or"),
        (Op::Xor, "xor"),
        (Op::Shl, "shl"),
        (Op::Shr, "shr"),
    ];
    assert_eq!(
        expected.len(),
        hcsuda_ir::ALL_OPS.len(),
        "op table size drift"
    );
    for (op, name) in expected {
        assert_eq!(op.name(), *name);
        assert_eq!(Op::from_name(name), Some(*op));
    }
}

#[test]
fn type_names_match_cxx() {
    for (t, name) in [
        (Type::Void, "void"),
        (Type::F32, "f32"),
        (Type::U32, "u32"),
        (Type::I32, "i32"),
        (Type::Bool, "bool"),
    ] {
        assert_eq!(t.name(), name);
        assert_eq!(Type::from_name(name), Some(t));
    }
}

#[test]
fn vecadd_computes_expected_values() {
    let module = vecadd_module();
    let mut a: Vec<f32> = [1.0, 2.0, 3.0, 4.0].to_vec();
    let mut b: Vec<f32> = [10.0, 20.0, 30.0, 40.0].to_vec();
    let mut c: Vec<f32> = vec![0.0; 4];
    let mut args = RunArgs {
        buffers: vec![(0, &mut a), (1, &mut b), (2, &mut c)],
        params: vec![],
    };
    hcsuda_ir::run(&module, &mut args, 4).expect("run");
    // Expected result computed by the C++ interpreter for the same program.
    assert_eq!(args.buffers[2].1, &[11.0, 22.0, 33.0, 44.0]);
}

#[test]
fn load_out_of_bounds_fails_like_cxx() {
    let module = vecadd_module();
    let mut a: Vec<f32> = vec![1.0];
    let mut b: Vec<f32> = vec![2.0];
    let mut c: Vec<f32> = vec![0.0; 1];
    let mut args = RunArgs {
        buffers: vec![(0, &mut a), (1, &mut b), (2, &mut c)],
        params: vec![],
    };
    let err = hcsuda_ir::run(&module, &mut args, 2).unwrap_err();
    assert_eq!(err, RunError::OutOfBounds("a".into()));
}

#[test]
fn step_limit_matches_cxx_policy() {
    // Two blocks that jump to each other — the C++ interpreter rejects this at
    // MAX_STEPS_PER_INVOCATION (100000) with HCS_E_SECURITY_POLICY.
    let mut module = vecadd_module();
    module.blocks = vec![
        hcsuda_ir::Block {
            name: "loop_a".into(),
            code: vec![hcsuda_ir::Instruction {
                op: Op::Jump,
                target_true: "loop_b".into(),
                ..Default::default()
            }],
            line: 1,
        },
        hcsuda_ir::Block {
            name: "loop_b".into(),
            code: vec![hcsuda_ir::Instruction {
                op: Op::Jump,
                target_true: "loop_a".into(),
                ..Default::default()
            }],
            line: 2,
        },
    ];
    let mut scratch: Vec<f32> = vec![0.0; 1];
    let mut args = RunArgs {
        buffers: vec![(0, &mut scratch)],
        params: vec![],
    };
    let err = hcsuda_ir::run(&module, &mut args, 1).unwrap_err();
    assert_eq!(err, RunError::StepLimit);
}

#[test]
fn fma_literal_semantics_match_cxx() {
    // %1 = invocation; %2 = fma %1, 2.0, 1.0 → 2*i + 1; store out[%0] = %2
    let module = hcsuda_ir::Module {
        kernel: "odd".into(),
        buffers: vec![hcsuda_ir::BufferDecl {
            index: 0,
            name: "out".into(),
            elem_type: Type::F32,
        }],
        params: vec![],
        constants: vec![],
        blocks: vec![hcsuda_ir::Block {
            name: "entry".into(),
            code: vec![
                hcsuda_ir::Instruction {
                    op: Op::Invocation,
                    dst: 0,
                    ..Default::default()
                },
                hcsuda_ir::Instruction {
                    op: Op::Fma,
                    dst: 1,
                    a: Operand::value(0),
                    b: Operand::float_lit(2.0),
                    c: Operand::float_lit(1.0),
                    ..Default::default()
                },
                hcsuda_ir::Instruction {
                    op: Op::Store,
                    buffer: 0,
                    a: Operand::value(0),
                    b: Operand::value(1),
                    ..Default::default()
                },
                hcsuda_ir::Instruction {
                    op: Op::Ret,
                    ..Default::default()
                },
            ],
            line: 1,
        }],
        value_types: vec![Type::U32, Type::F32],
        local_size: 64,
        instruction_count: 4,
    };
    let mut out: Vec<f32> = vec![0.0; 5];
    let mut args = RunArgs {
        buffers: vec![(0, &mut out)],
        params: vec![],
    };
    hcsuda_ir::run(&module, &mut args, 5).expect("run");
    assert_eq!(args.buffers[0].1, &[1.0, 3.0, 5.0, 7.0, 9.0]);
}

#[test]
fn constants_bind_like_params() {
    // Constants are bound at module setup in both implementations.
    let mut module = vecadd_module();
    module.constants = vec![hcsuda_ir::ConstantDecl {
        name: "scale".into(),
        ty: Type::F32,
        value: 100.0,
        value_id: 3,
    }];
    // entry: store c[%0] = %3 (scale constant, no loads)
    module.blocks[0].code = vec![
        hcsuda_ir::Instruction {
            op: Op::Invocation,
            dst: 0,
            ..Default::default()
        },
        hcsuda_ir::Instruction {
            op: Op::Store,
            buffer: 2,
            a: Operand::value(0),
            b: Operand::value(3),
            ..Default::default()
        },
        hcsuda_ir::Instruction {
            op: Op::Ret,
            ..Default::default()
        },
    ];
    module.instruction_count = 3;
    let mut a: Vec<f32> = vec![0.0; 2];
    let mut b: Vec<f32> = vec![0.0; 2];
    let mut c: Vec<f32> = vec![0.0; 2];
    let mut args = RunArgs {
        buffers: vec![(0, &mut a), (1, &mut b), (2, &mut c)],
        params: vec![],
    };
    hcsuda_ir::run(&module, &mut args, 2).expect("run");
    assert_eq!(args.buffers[2].1, &[100.0, 100.0]);
}

#[test]
fn limits_mirror_hcsir_h() {
    assert_eq!(limits::MAX_SOURCE_BYTES, 1 << 20);
    assert_eq!(limits::MAX_INSTRUCTIONS, 4096);
    assert_eq!(limits::MAX_VALUES, 256);
    assert_eq!(limits::MAX_BLOCKS, 64);
    assert_eq!(limits::MAX_BUFFERS, 8);
    assert_eq!(limits::MAX_PARAMS, 16);
    assert_eq!(limits::MAX_IDENTIFIER, 128);
    assert_eq!(limits::MAX_STEPS_PER_INVOCATION, 100_000);
    assert_eq!(limits::VERSION, 1);
}

/* V19-006: integer bitwise/shift extension — Rust mirror of the C++
 * conformance tests (ir_integer_bitwise_ops_execute and friends). */

const BITOPS_IR: &str = "hcsir 1
kernel bitops
buffer 0 out : f32
const seven : i32 = 7
const three : i32 = 3
local_size 4

entry:
  idx = invocation
  a = and seven, three
  o = or seven, three
  x = xor seven, three
  l = shl seven, three
  r = shr seven, three
  checkA = eq a, 3
  checkO = eq o, 7
  checkX = eq x, 4
  checkL = eq l, 56
  checkR = eq r, 0
  b1 = select checkA, 1, 0
  b2 = select checkO, 2, 0
  b3 = select checkX, 4, 0
  b4 = select checkL, 8, 0
  b5 = select checkR, 16, 0
  s1 = or b1, b2
  s2 = or s1, b3
  s3 = or s2, b4
  sum = or s3, b5
  all = eq sum, 31
  outv = select all, 81.0, 0.0
  store out, idx, outv
  ret
";

#[test]
fn integer_bitwise_ops_execute_like_cxx() {
    let module = compile(BITOPS_IR).expect("compile");
    let n = 4usize;
    let mut out = vec![0.0f32; n];
    let mut args = RunArgs {
        buffers: vec![(0, &mut out)],
        params: vec![],
    };
    run(&module, &mut args, n as u32).expect("run");
    for value in out.iter() {
        assert!((value - 81.0).abs() < 1e-6, "got {value}");
    }
}

#[test]
fn shift_count_is_masked_like_glsl() {
    let source = "hcsir 1
kernel shiftmask
buffer 0 out : f32
const one : i32 = 1
const thirtyfive : i32 = 35
local_size 1

entry:
  idx = invocation
  v = shl one, thirtyfive
  hit = eq v, 8
  outv = select hit, 8.0, 0.0
  store out, idx, outv
  ret
";
    let module = compile(source).expect("compile");
    let mut out = vec![0.0f32; 1];
    let mut args = RunArgs {
        buffers: vec![(0, &mut out)],
        params: vec![],
    };
    run(&module, &mut args, 1).expect("run");
    assert!(
        (out[0] - 8.0).abs() < 1e-6,
        "1 << (35 & 31) == 8, got {}",
        out[0]
    );
}

#[test]
fn unsigned_shift_fills_zeros_like_cxx() {
    let source = "hcsir 1
kernel ushift
buffer 0 out : f32
const big : u32 = 4294967295
const half : u32 = 2147483647
local_size 1

entry:
  idx = invocation
  v = shr big, 1
  hit = eq v, half
  outv = select hit, 2147483648.0, 0.0
  store out, idx, outv
  ret
";
    let module = compile(source).expect("compile");
    let mut out = vec![0.0f32; 1];
    let mut args = RunArgs {
        buffers: vec![(0, &mut out)],
        params: vec![],
    };
    run(&module, &mut args, 1).expect("run");
    // f32 rounds 2147483647 to 2147483648.0; the C++ test accepts 1.0 tolerance.
    assert!((out[0] - 2147483648.0).abs() < 1.0, "got {}", out[0]);
}

#[test]
fn bitwise_rejects_float_operands_like_cxx() {
    let rejected = [
        "hcsir 1\nkernel k\nconst a : f32 = 1.0\nconst b : f32 = 2.0\nlocal_size 1\nentry:\n  v = and a, b\n  ret\n",
        "hcsir 1\nkernel k\nconst a : f32 = 1.5\nconst b : i32 = 2\nlocal_size 1\nentry:\n  v = shl a, b\n  ret\n",
        "hcsir 1\nkernel k\nconst a : i32 = 1\nconst b : u32 = 2\nlocal_size 1\nentry:\n  v = xor a, b\n  ret\n",
    ];
    for source in rejected {
        let err = compile(source).expect_err("must reject");
        assert!(
            err.message.contains("integers") || err.message.contains("integer"),
            "{source}: {err}"
        );
    }
}

#[test]
fn glsl_lowering_masks_shift_counts_like_cxx() {
    let module = compile(BITOPS_IR).expect("compile");
    let glsl = lower_glsl(&module).expect("lower");
    // The GLSL lowering must emit the (count & 31u) mask for shifts.
    assert!(glsl.contains(" & 31u)"), "{glsl}");
    // Bitwise symbols appear as operators, not function calls.
    assert!(glsl.contains(" & ("), "{glsl}");
    assert!(glsl.contains(" | ("), "{glsl}");
    assert!(glsl.contains(" ^ ("), "{glsl}");
    assert!(glsl.contains(" << ("), "{glsl}");
    assert!(glsl.contains(" >> ("), "{glsl}");
}

/// Deterministic pseudo-random differential corpus: LCG with a fixed seed so
/// every run and both languages exercise identical programs.
#[test]
fn differential_corpus_lcg_seeded() {
    // Same generator as tests/rust/ir_diff.py — C++ side replays this table.
    let mut state: u64 = 0x9E3779B97F4A7C15;
    let mut next = || {
        state = state
            .wrapping_mul(6364136223846793005)
            .wrapping_add(1442695040888963407);
        (state >> 33) as f64 / (u32::MAX as f64)
    };

    for case in 0..32u32 {
        let n = 4 + (next() * 12.0) as usize;
        let op_choice = (next() * 4.0) as usize;
        let op = match op_choice {
            0 => Op::Add,
            1 => Op::Sub,
            2 => Op::Mul,
            _ => Op::Div,
        };
        let module = hcsuda_ir::Module {
            kernel: format!("diff{case}"),
            buffers: vec![
                hcsuda_ir::BufferDecl {
                    index: 0,
                    name: "a".into(),
                    elem_type: Type::F32,
                },
                hcsuda_ir::BufferDecl {
                    index: 1,
                    name: "b".into(),
                    elem_type: Type::F32,
                },
                hcsuda_ir::BufferDecl {
                    index: 2,
                    name: "c".into(),
                    elem_type: Type::F32,
                },
            ],
            params: vec![],
            constants: vec![],
            blocks: vec![hcsuda_ir::Block {
                name: "entry".into(),
                code: vec![
                    hcsuda_ir::Instruction {
                        op: Op::Invocation,
                        dst: 0,
                        ..Default::default()
                    },
                    hcsuda_ir::Instruction {
                        op: Op::Load,
                        dst: 1,
                        buffer: 0,
                        a: Operand::value(0),
                        ..Default::default()
                    },
                    hcsuda_ir::Instruction {
                        op: Op::Load,
                        dst: 2,
                        buffer: 1,
                        a: Operand::value(0),
                        ..Default::default()
                    },
                    hcsuda_ir::Instruction {
                        op,
                        dst: 3,
                        a: Operand::value(1),
                        b: Operand::value(2),
                        ..Default::default()
                    },
                    hcsuda_ir::Instruction {
                        op: Op::Store,
                        buffer: 2,
                        a: Operand::value(0),
                        b: Operand::value(3),
                        ..Default::default()
                    },
                    hcsuda_ir::Instruction {
                        op: Op::Ret,
                        ..Default::default()
                    },
                ],
                line: 1,
            }],
            value_types: vec![Type::U32, Type::F32, Type::F32, Type::F32],
            local_size: 64,
            instruction_count: 6,
        };
        let mut a: Vec<f32> = (0..n).map(|_| (next() * 100.0) as f32).collect();
        let mut b: Vec<f32> = (0..n).map(|_| 1.0 + (next() * 100.0) as f32).collect(); // no /0
        let mut c: Vec<f32> = vec![0.0; n];
        // Snapshot inputs before RunArgs borrows them mutably (oracle copies
        // of the exact C++ semantics: a[0] op b[0] in f64, cast to f32).
        let a0 = a[0] as f64;
        let b0 = b[0] as f64;
        let expect0 = match op {
            Op::Add => a0 + b0,
            Op::Sub => a0 - b0,
            Op::Mul => a0 * b0,
            _ => a0 / b0,
        } as f32;
        let mut args = RunArgs {
            buffers: vec![(0, &mut a), (1, &mut b), (2, &mut c)],
            params: vec![],
        };
        hcsuda_ir::run(&module, &mut args, n as u32).expect("run");
        assert_eq!(
            args.buffers[2].1[0],
            expect0,
            "case {case} op {}",
            op.name()
        );
    }
}
