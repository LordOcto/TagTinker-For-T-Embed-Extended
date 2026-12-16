/*
 * Hidden barcodes: typing a special barcode in the "add tag" editor triggers an action
 * instead of creating a profile (Dev Mode, future easter eggs...).
 *
 * Pure logic, no Arduino dependency (tested on PC). Codes are stored as hashes so they
 * do not appear in clear in the binary. This is obfuscation, not security: the project
 * is open source.
 *
 * Adding a hidden code:
 *   1. add an enumerator to SecretAction;
 *   2. run  python3 tools/secret_code_hash.py <CODE> <EnumeratorName>  and paste the row
 *      in kSecretCodes (secret_codes.cpp);
 *   3. handle the action in runSecretAction() (screens_tags.cpp).
 */
#pragma once

#include <stdint.h>

enum class SecretAction : uint8_t {
    None = 0,
    DevMode,
};

/* FNV-1a 64 over (salt + barcode). Exposed for the tests and the table generator. */
uint64_t secretCodeHash(const char* barcode);

/* Returns the action bound to a barcode, or SecretAction::None for an ordinary barcode. */
SecretAction secretCodeLookup(const char* barcode);

/* One row of the code table: the hash of a hidden barcode and the action it triggers. */
struct SecretEntry {
    uint64_t hash;
    SecretAction action;
};

/* Same lookup over any table (the tests use their own, so no real code is written in the repository). */
SecretAction secretCodeLookupIn(const SecretEntry* table, unsigned count, const char* barcode);

/* Read access to the real table, for consistency checks (no duplicate, no empty hash). */
unsigned secretCodeCount();
const SecretEntry& secretCodeEntry(unsigned index);
