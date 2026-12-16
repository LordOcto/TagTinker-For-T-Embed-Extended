#!/usr/bin/env python3
"""Print the table row for a new hidden barcode (src/secret_codes.cpp).

Usage:  python3 tools/secret_code_hash.py A0000000000000000 DevMode

The code is stored as a hash in the firmware, so it does not appear in clear in the
binary. The hash is FNV-1a 64 over  SALT + code  and must match secretCodeHash().
This is obfuscation, not security: the project is open source.
"""
import re
import sys

SALT = "tagtinker/secret/1:"  # keep in sync with kSecretSalt in src/secret_codes.cpp


def fnv1a64(text: str) -> int:
    value = 14695981039346656037
    for byte in text.encode("ascii"):
        value ^= byte
        value = (value * 1099511628211) & 0xFFFFFFFFFFFFFFFF
    return value


def main() -> int:
    if len(sys.argv) != 3:
        print(__doc__)
        return 2
    code, action = sys.argv[1], sys.argv[2]
    if not re.fullmatch(r"[A-Z][0-9]{16}", code):
        print("error: a barcode is 1 capital letter + 16 digits (17 characters)")
        return 1
    if not re.fullmatch(r"[A-Za-z][A-Za-z0-9]*", action):
        print("error: action must be a SecretAction enumerator name")
        return 1
    print(f"    {{0x{fnv1a64(SALT + code):016X}ULL, SecretAction::{action}}},")
    return 0


if __name__ == "__main__":
    sys.exit(main())
