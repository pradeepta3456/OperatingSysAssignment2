#ifndef COMMON_CRYPTO_DEMO_H
#define COMMON_CRYPTO_DEMO_H

#include <stddef.h>
#include <stdint.h>

uint64_t fnv1a_hash(const char *text);
void derive_demo_key(const char *password, const unsigned char *salt, size_t salt_len, unsigned char *out, size_t out_len);
void xor_stream_crypt(const unsigned char *input, unsigned char *output, size_t len, const unsigned char *key, size_t key_len);
uint64_t checksum64(const unsigned char *data, size_t len);

#endif
