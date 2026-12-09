import argparse
import hashlib
import json
import sys


SCHEMA = {
    "name": "search_files",
    "required": ["query", "limit"],
    "types": {"query": "str", "limit": "int"},
    "bounds": {"limit": [1, 20]},
    "forbidden": [";", "|", "`", "$(", "&&"],
}


def validate(text):
    try:
        call = json.loads(text)
    except (ValueError, TypeError):
        return {"accepted": False, "reason": "INVALID_JSON"}
    if not isinstance(call, dict):
        return {"accepted": False, "reason": "NOT_OBJECT"}
    if call.get("name") != SCHEMA["name"]:
        return {"accepted": False, "reason": "UNKNOWN_TOOL"}
    for key in SCHEMA["required"]:
        if key not in call:
            return {"accepted": False, "reason": "MISSING_" + key.upper()}
    for key, kind in SCHEMA["types"].items():
        value = call[key]
        if kind == "int" and not isinstance(value, int):
            return {"accepted": False, "reason": "TYPE_" + key.upper()}
        if kind == "str" and not isinstance(value, str):
            return {"accepted": False, "reason": "TYPE_" + key.upper()}
    limit = call["limit"]
    low, high = SCHEMA["bounds"]["limit"]
    if not low <= limit <= high:
        return {"accepted": False, "reason": "OUT_OF_BOUNDS"}
    query = call["query"]
    if not query.strip():
        return {"accepted": False, "reason": "EMPTY_QUERY"}
    if any(token in query for token in SCHEMA["forbidden"]):
        return {"accepted": False, "reason": "QUARANTINED"}
    payload = json.dumps(call, sort_keys=True)
    return {
        "accepted": True,
        "reason": "OK",
        "call_sha256": hashlib.sha256(payload.encode("utf-8")).hexdigest(),
    }


def selftest():
    cases = [
        ('{"name":"search_files","query":"rag","limit":5}', True, "OK"),
        ("not json", False, "INVALID_JSON"),
        ('{"name":"search_files","query":"rag"}', False, "MISSING_LIMIT"),
        ('{"name":"search_files","query":"rag","limit":0}', False, "OUT_OF_BOUNDS"),
        ('{"name":"search_files","query":"rag","limit":"5"}', False, "TYPE_LIMIT"),
        ('{"name":"search_files","query":"rag; rm","limit":5}', False, "QUARANTINED"),
        ('{"name":"other","query":"rag","limit":5}', False, "UNKNOWN_TOOL"),
    ]
    results = []
    for text, expected, reason in cases:
        actual = validate(text)
        results.append({
            "expected_accepted": expected,
            "expected_reason": reason,
            "actual": actual,
            "ok": actual["accepted"] == expected and actual["reason"] == reason,
        })
    result = {"ok": all(item["ok"] for item in results), "executed_tools": 0, "cases": results}
    print(json.dumps(result, indent=2))
    return 0 if result["ok"] else 1


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("command", choices=["selftest"])
    args = parser.parse_args()
    return selftest() if args.command == "selftest" else 2


if __name__ == "__main__":
    sys.exit(main())
