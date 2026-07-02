#include "common/crypto_demo.h"

#include <stdint.h>
#include <string.h>

uint64_t fnv1a_hash(const char *text) {
    uint64_t hash = 1469598103934665603ULL;
    while (*text != '\0') {
        hash ^= (unsigned char)*text++;
        hash *= 1099511628211ULL;
    }
    return hash;
}

void derive_demo_key(const char *password, const unsigned char *salt, size_t salt_len, unsigned char *out, size_t out_len) {
    uint64_t state = fnv1a_hash(password);
    for (size_t i = 0; i < salt_len; i++) {
        state ^= salt[i];
        state *= 1099511628211ULL;
    }
    for (size_t i = 0; i < out_len; i++) {
        state ^= (state >> 12);
        state ^= (state << 25);
        state ^= (state >> 27);
        out[i] = (unsigned char)((state * 2685821657736338717ULL) >> 56);
    }
}

void xor_stream_crypt(const unsigned char *input, unsigned char *output, size_t len, const unsigned char *key, size_t key_len) {
    for (size_t i = 0; i < len; i++) {
        output[i] = (unsigned char)(input[i] ^ key[i % key_len] ^ (unsigned char)(i * 31U));
    }
}

uint64_t checksum64(const unsigned char *data, size_t len) {
    uint64_t hash = 1469598103934665603ULL;
    for (size_t i = 0; i < len; i++) {
        hash ^= data[i];
        hash *= 1099511628211ULL;
    }
    return hash;
}
