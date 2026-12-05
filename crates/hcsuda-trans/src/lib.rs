//! hcsuda-trans — CUDA-source scanner and narrow elementwise translator.
//!
//! Rust mirror of `src/translation/cuda_source/{scanner,translator}.cpp`.
//! The C++ implementations are the oracle; `tests/parity.rs` requires byte-identical
//! HCSIR text, scan JSON and reject messages for every fixture shared with the
//! C++ conformance suite.

pub mod scanner;
pub mod translator;

pub use scanner::{scan, to_json as scan_to_json, Classification, Finding, Report, ScanError};
pub use translator::{translate, TranslateError};
