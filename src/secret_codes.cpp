#include "secret_codes.h"

#include <string.h>

namespace {

/* Keep in sync with SALT in tools/secret_code_hash.py. */
const char kSecretSalt[] = "tagtinker/secret/1:";

/* Generated rows: python3 tools/secret_code_hash.py <CODE> <EnumeratorName> */
const SecretEntry kSecretCodes[] = {
    {0xE987CD29A57CF8D9ULL, SecretAction::DevMode},
};

}  // namespace

uint64_t secretCodeHash(const char* barcode) {
    uint64_t h = 14695981039346656037ULL;
    auto mix = [&h](unsigned char c) {
        h ^= c;
        h *= 1099511628211ULL;
    };
    for(const char* p = kSecretSalt; *p; p++) mix((unsigned char)*p);
    for(const char* p = barcode; *p; p++) mix((unsigned char)*p);
    return h;
}

SecretAction secretCodeLookupIn(const SecretEntry* table, unsigned count, const char* barcode) {
    if(!table || !barcode || strlen(barcode) != 17) return SecretAction::None;
    const uint64_t h = secretCodeHash(barcode);
    for(unsigned i = 0; i < count; i++)
        if(table[i].hash == h) return table[i].action;
    return SecretAction::None;
}

SecretAction secretCodeLookup(const char* barcode) {
    return secretCodeLookupIn(kSecretCodes, sizeof(kSecretCodes) / sizeof(kSecretCodes[0]), barcode);
}

unsigned secretCodeCount() { return sizeof(kSecretCodes) / sizeof(kSecretCodes[0]); }

const SecretEntry& secretCodeEntry(unsigned index) { return kSecretCodes[index]; }
