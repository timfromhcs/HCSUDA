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

/* ------- V19-003 extension: integer opcodes (new capability, new tests) ------- */

#[test]
fn integer_add_s32_lowers_to_i32_ir() {
    let source = ".version 7.0\n.target sm_80\n{\n  add.s32 %r2, %r0, %r1;\n}\n";
    let (hcsir, report) = import_text(source).expect("import");
    assert!(hcsir.contains("v0 = add p0, p1"), "{hcsir}");
    assert!(report.contains("\"operations\":1"), "{report}");
    hcsuda_ir::parser::compile(&hcsir).expect("compile");
}

#[test]
fn integer_mul_lo_s32_lowers_to_mul_ir() {
    let source = ".version 7.0\n{\n  mul.lo.s32 %r2, %r0, %r1;\n}\n";
    let (hcsir, report) = import_text(source).expect("import");
    assert!(hcsir.contains("v0 = mul p0, p1"), "{hcsir}");
    assert!(report.contains("\"operations\":1"), "{report}");
    hcsuda_ir::parser::compile(&hcsir).expect("compile");
}

#[test]
fn integer_mad_lo_s32_lowers_to_fma_ir() {
    let source = ".version 7.0\n{\n  mad.lo.s32 %r3, %r0, %r1, %r2;\n}\n";
    let (hcsir, report) = import_text(source).expect("import");
    assert!(hcsir.contains("v0 = fma p0, p1, p2"), "{hcsir}");
    assert!(report.contains("\"operations\":1"), "{report}");
    hcsuda_ir::parser::compile(&hcsir).expect("compile");
}

#[test]
fn integer_chain_matches_cxx_naming_scheme() {
    let source =
        ".version 8.0\n{\n  mul.lo.s32 %r4, %r0, %r1;\n  mad.lo.s32 %r5, %r4, %r2, %r3;\n}\n";
    let (hcsir, report) = import_text(source).expect("import");
    assert!(hcsir.contains("v0 = mul p0, p1"), "{hcsir}");
    assert!(hcsir.contains("v1 = fma v0, p2, p3"), "{hcsir}");
    assert!(report.contains("\"operations\":2"), "{report}");
    hcsuda_ir::parser::compile(&hcsir).expect("compile");
}

#[test]
fn integer_opcodes_fail_closed_on_bad_operands() {
    // mad.lo.s32 with 3 operands must reject (needs 4).
    let bad = ".version 7.0\nmad.lo.s32 %r0, %r1, %r2;\n";
    let err = import_text(bad).expect_err("must reject");
    assert!(
        matches!(&err, ImportError::Unsupported(d) if d.contains("wrong operand count for mad.lo.s32")),
        "{err:?}"
    );
    // add.s32 with a literal operand must reject.
    let lit = ".version 7.0\nadd.s32 %r0, %r1, 5;\n";
    let err = import_text(lit).expect_err("must reject");
    assert!(
        matches!(&err, ImportError::Unsupported(d) if d.contains("only %-registers are supported")),
        "{err:?}"
    );
}
