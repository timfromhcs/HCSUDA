"""HCSUDA v13.1 consent-gated installer contract."""

from .auto import VERSION, DownloadSpec, InstallError, cancel, plan, resume_offset, selftest, sha256_file, verify

__all__ = ["VERSION", "DownloadSpec", "InstallError", "cancel", "plan", "resume_offset", "selftest", "sha256_file", "verify"]
