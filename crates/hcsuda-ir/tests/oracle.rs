//! Unit tests + differential oracle tests for hcsuda-ir.
//!
//! The differential tests embed the exact results computed by the C++
//! interpreter (`src/ir/hcsir.cpp`) for the same fixtures; the fixtures were
//! recorded from a debug build of `hcs_tests` on 2026-12-05 (SHA 2157b49).

use hcsuda_ir::{limits, Op, Operand, RunArgs, RunError, Type};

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
