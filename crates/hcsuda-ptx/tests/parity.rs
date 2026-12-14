//! Parity tests for hcsuda-ptx — mirrors `tests/unit/test_ptx_import.cpp`
//! (C++ oracle) plus the V19-003 integer-opcode extension cases.

use hcsuda_ptx::import_text;
use hcsuda_ptx::ImportError;

const K_VALID: &str =
    ".version 7.0\n.target sm_80\n{\n  add.f32 %r3, %r0, %r1;\n  sub.f32 %r4, %r3, %r2;\n}\n";

#[test]
fn lowers_supported_scalar_subset_like_cxx() {
    let (hcsir, report) = import_text(K_VALID).expect("import");
    assert!(hcsir.contains("kernel ptx_import"), "{hcsir}");
    assert!(hcsir.contains(" = add "), "{hcsir}");
    assert!(hcsir.contains(" = sub "), "{hcsir}");
    assert!(report.contains("\"version\":\"7.0\""), "{report}");
    assert!(report.contains("\"operations\":2"), "{report}");
    // The emitted IR must pass the Rust IR verifier (C++ test compiles it).
    hcsuda_ir::parser::compile(&hcsir).expect("compile");
}

#[test]
fn rejects_unknown_and_malformed_like_cxx() {
    assert!(matches!(import_text(""), Err(ImportError::Unsupported(_))));
    let binary = "\x01\x02\x03";
    assert!(matches!(
        import_text(binary),
        Err(ImportError::Unsupported(_))
    ));
    for (source, expect_msg) in [
        ("add.f32 %r0, %r1, %r2;\n", "missing .version directive"),
        (
            ".version 99.0\nadd.f32 %r0, %r1, %r2;\n",
            "unsupported PTX version: 99.0",
        ),
        (
            ".version 8.99\nadd.f32 %r0, %r1, %r2;\n",
            "unsupported PTX version: 8.99",
        ),
        (
            ".version 7.0\nwgmma.mma_async %r0, %r1;\n",
            "unsupported PTX opcode: wgmma.mma_async",
        ),
    ] {
        let err = import_text(source).expect_err("must reject");
        assert!(
            matches!(&err, ImportError::Unsupported(detail) if detail.contains(expect_msg)),
            "{source}: {err:?}"
        );
    }
    let valid7 = ".version 7.8\nadd.f32 %r0, %r1, %r2;\n";
    assert!(import_text(valid7).is_ok());
}

#[test]
fn mov_is_a_bit_copy_like_cxx() {
    let source = ".version 7.0\n.target sm_80\n{\n  mov.f32 %r1, %r0;\n}\n";
    let (hcsir, report) = import_text(source).expect("import");
    assert!(
        !hcsir.contains("add"),
        "mov must not be lowered to add: {hcsir}"
    );
    assert!(report.contains("\"operations\":0"), "{report}");
    hcsuda_ir::parser::compile(&hcsir).expect("compile");
}

#[test]
fn rejects_unsupported_target_like_cxx() {
    let source = ".version 7.0\n.target sm_100a\nadd.f32 %r0, %r1, %r2;\n";
    let err = import_text(source).expect_err("must reject");
    assert!(matches!(&err, ImportError::Unsupported(d) if d.contains("unsupported PTX target")));
}

#[test]
fn supported_opcodes_lower_and_compile_like_cxx() {
    for (opcode, lowered) in [
        ("add.f32", "add"),
        ("sub.f32", "sub"),
        ("mul.f32", "mul"),
        ("div.approx.f32", "div"),
    ] {
        let source = format!(".version 7.0\n.target sm_80\n{{\n  {opcode} %r2, %r0, %r1;\n}}\n");
        let (hcsir, report) = import_text(&source).expect("import");
        assert!(
            hcsir.contains(&format!("v0 = {lowered} p0, p1")),
            "{opcode}: {hcsir}"
        );
        assert!(report.contains("\"operations\":1"), "{opcode}: {report}");
        hcsuda_ir::parser::compile(&hcsir).expect("compile");
    }
}

#[test]
fn accepts_plain_register_names_like_cxx() {
    for reg in ["%r0", "%f12", "%p3", "%a_1"] {
        let source = format!(".version 7.0\nadd.f32 {reg}, %r1, %r2;\n");
        let (hcsir, _) = import_text(&source).expect("import");
        assert!(!hcsir.is_empty());
    }
}

#[test]
fn rejects_malformed_operands_like_cxx() {
    let cases = [
        ".version 7.0\nadd.f32 %r0%, %r1, %r2;\n",
        ".version 7.0\nadd.f32 %r0, %r@1, %r2;\n",
        ".version 7.0\nadd.f32 %r0, %r1, %r2;;\n",
        ".version 7.0\nadd.f32 %r0, %r1, 7.0;\n",
        ".version 7.0\nadd.f32 %r0, %r1;\n",
        ".version 7.0\nadd.f32 %r0, %r1, %r2, %r3;\n",
        ".version 7.0\nadd.f32 %r0, %r1, %tid.x;\n",
    ];
    for source in cases {
        let err = import_text(source).expect_err("must reject");
        assert!(matches!(err, ImportError::Unsupported(_)), "{source}");
    }
}

#[test]
fn rejects_duplicate_directives_like_cxx() {
    let version_twice = ".version 7.0\n.version 8.0\nadd.f32 %r0, %r1, %r2;\n";
    let err = import_text(version_twice).expect_err("must reject");
    assert!(matches!(&err, ImportError::Unsupported(d) if d.contains("duplicate .version")));

    let target_twice = ".version 7.0\n.target sm_80\n.target sm_90\nadd.f32 %r0, %r1, %r2;\n";
    let err = import_text(target_twice).expect_err("must reject");
    assert!(matches!(&err, ImportError::Unsupported(d) if d.contains("duplicate .target")));
}

#[test]
fn min_max_fma_and_trailing_version_like_cxx() {
    let ptx = ".version 7.5\n.target sm_80\n{\n  min.f32 %r3, %r0, %r1;\n  max.f32 %r4, %r3, %r2;\n  fma.rn.f32 %r5, %r4, %r0, %r1;\n}\n";
    let (hcsir, report) = import_text(ptx).expect("import");
    assert!(hcsir.contains("v0 = min p0, p1"), "{hcsir}");
    assert!(hcsir.contains("v1 = max v0, p2"), "{hcsir}");
    assert!(hcsir.contains("v2 = fma v1, p0, p1"), "{hcsir}");
    assert!(report.contains("\"operations\":3"), "{report}");
    hcsuda_ir::parser::compile(&hcsir).expect("compile");

    let bad_version = ".version 7.0abc\nadd.f32 %r0, %r1, %r2;\n";
    assert!(import_text(bad_version).is_err());
    let bad_fma = ".version 7.0\nfma.rn.f32 %r0, %r1, %r2;\n";
    assert!(import_text(bad_fma).is_err());
}

/* Integer opcodes are explicitly UNSUPPORTED: emitting them as f32 IR would
 * claim i32 parity that neither the HCSIR parser nor the C++ importer provides. */

#[test]
fn integer_opcodes_are_rejected_not_emitted_as_f32() {
    for op in ["add.s32", "mul.lo.s32", "mad.lo.s32"] {
        let source = format!(".version 7.0\n.target sm_80\n{{\n  {op} %r2, %r0, %r1;\n}}\n");
        let err = import_text(&source).expect_err("integer opcodes must fail closed");
        assert!(
            matches!(&err, ImportError::Unsupported(d) if d.contains(&format!("unsupported PTX opcode: {op}"))),
            "{source}: {err:?}"
        );
    }
}

#[test]
fn sm61_target_is_allowed_but_sm60_is_not() {
    let ok = ".version 7.0\n.target sm_61\n{\n  add.f32 %r2, %r0, %r1;\n}\n";
    let (hcsir, report) = import_text(ok).expect("sm_61 must be an accepted Pascal target");
    assert!(hcsir.contains("v0 = add p0, p1"), "{hcsir}");
    assert!(report.contains("\"target\":\"sm_61\""), "{report}");
    hcsuda_ir::parser::compile(&hcsir).expect("compile");

    let bad = ".version 7.0\n.target sm_60\n{\n  add.f32 %r2, %r0, %r1;\n}\n";
    let err = import_text(bad).expect_err("sm_60 must remain outside the pinned allowlist");
    assert!(
        matches!(&err, ImportError::Unsupported(d) if d.contains("unsupported PTX target: sm_60")),
        "{err:?}"
    );
}

/* V38-002 corpus expansion: mov.f32 is supported (bit-copy alias) but was
 * previously untested in this suite; a Pascal sm_61 multi-op chain exercises
 * the full supported subset on the pinned Pascal target. */

#[test]
fn mov_f32_aliases_register_and_feeds_later_ops() {
    let ptx = ".version 7.0\n.target sm_61\n{\n  mov.f32 %r9, %r0;\n  add.f32 %r2, %r9, %r1;\n}\n";
    let (hcsir, report) = import_text(ptx).expect("import");
    assert!(hcsir.contains("v0 = add p0, p1"), "{hcsir}");
    assert!(report.contains("\"operations\":1"), "{report}");
    hcsuda_ir::parser::compile(&hcsir).expect("compile");
}

#[test]
fn sm61_multi_op_chain_lowers_all_supported_opcodes() {
    let ptx = ".version 7.0\n.target sm_61\n{\n  add.f32 %r0, %r1, %r2;\n  sub.f32 %r3, %r0, %r1;\n  mul.f32 %r4, %r3, %r2;\n  div.approx.f32 %r5, %r4, %r2;\n  min.f32 %r6, %r5, %r1;\n  max.f32 %r7, %r6, %r2;\n  fma.rn.f32 %r8, %r7, %r1, %r2;\n}\n";
    let (hcsir, report) = import_text(ptx).expect("import");
    for needle in [
        "v0 = add p0, p1",
        "v1 = sub v0, p0",
        "v2 = mul v1, p1",
        "v3 = div v2, p1",
        "v4 = min v3, p0",
        "v5 = max v4, p1",
        "v6 = fma v5, p0, p1",
    ] {
        assert!(hcsir.contains(needle), "{needle} missing in:\n{hcsir}");
    }
    assert!(report.contains("\"target\":\"sm_61\""), "{report}");
    assert!(report.contains("\"operations\":7"), "{report}");
    hcsuda_ir::parser::compile(&hcsir).expect("compile");
}
