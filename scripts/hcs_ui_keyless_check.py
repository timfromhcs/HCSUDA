import argparse
import json
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HTML = os.path.join(ROOT, "src", "api", "rest", "studio", "index.html")
JS = os.path.join(ROOT, "src", "api", "rest", "studio", "app.js")
REST = os.path.join(ROOT, "src", "api", "rest", "rest_server.cpp")
JOBS = os.path.join(ROOT, "src", "service", "download_jobs.cpp")
MOBILE = os.path.join(ROOT, "android", "shwty-mobile", "java", "com", "hcsuda", "shwty", "MainActivity.java")
MANIFEST = os.path.join(ROOT, "android", "shwty-mobile", "AndroidManifest.xml")


def check():
    html = open(HTML, "r", encoding="utf-8").read()
    js = open(JS, "r", encoding="utf-8").read()
    rest = open(REST, "r", encoding="utf-8").read()
    jobs = open(JOBS, "r", encoding="utf-8").read()
    mobile = open(MOBILE, "r", encoding="utf-8").read()
    manifest = open(MANIFEST, "r", encoding="utf-8").read()
    cases = [
        ("install_button", 'id="hfInstallBtn"' in html),
        ("install_status", 'id="hfInstallOut"' in html and "aria-live" in html),
        ("optional_token_input", 'id="hfTokenInput"' in html and 'type="password"' in html),
        ("keyless_default", "leave empty for keyless access" in html),
        ("token_not_stored", "never stored" in html),
        ("install_handler", "installRecommendedModel" in js and "hfInstallBtn" in js),
        ("token_handler", "hfTokenValue" in js and "payload.token" in js),
        ("confirm_payload", "confirm: true" in js),
        ("rest_token_parse", 'jsonStrField("token")' in rest),
        ("rest_confirm_gate", "confirm_required" in rest),
        ("job_token_use", "next->hfToken" in jobs and "--token" in jobs),
        ("mobile_install_chip", 'addActionChip(row, "Install", this::showInstallDialog)' in mobile),
        ("mobile_optional_token", "optional HF token" in mobile and "TYPE_TEXT_VARIATION_PASSWORD" in mobile),
        ("mobile_keyless_default", "token.isEmpty()" in mobile),
        ("mobile_digest_gate", "SHA256_MISMATCH" in mobile and "dba64d0e5cce0739e27535ee0a6b75249eb8006ce8b2d6c060e20750035c4695" in mobile),
        ("mobile_part_atomic", 'file + ".part"' in mobile and "renameTo(target)" in mobile),
        ("mobile_manifest_network", "android.permission.INTERNET" in manifest),
    ]
    result = {"ok": all(flag for _, flag in cases),
              "cases": [{"name": name, "ok": flag} for name, flag in cases]}
    print(json.dumps(result, indent=2))
    return 0 if result["ok"] else 1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=["check"])
    args = parser.parse_args()
    return check() if args.command == "check" else 2


if __name__ == "__main__":
    sys.exit(main())
