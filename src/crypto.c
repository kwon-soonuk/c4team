/*
 * 파일: crypto.c
 * 담당: 유강훈
 * 내용: 비밀번호 해시 계산 (SHA-256, PBKDF2), 솔트·임시 비밀번호 만들기
 */

#define _CRT_RAND_S   /* rand_s를 쓰려면 stdlib.h보다 먼저 정의 */
#include "library.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SHA_BLOCK   64
#define SHA_OUTPUT  32

typedef struct {
    unsigned int state[8];
    unsigned char buffer[SHA_BLOCK];
    int buffer_len;
    unsigned long long total_len;
} Sha256;

static const unsigned int SHA_K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, 0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5,
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, 0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174,
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, 0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da,
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, 0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967,
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, 0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85,
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, 0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070,
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, 0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3,
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, 0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2
};

static unsigned int rotate_right(unsigned int value, int n)
{
    return (value >> n) | (value << (32 - n));
}

static void sha256_block(Sha256 *sha, const unsigned char block[SHA_BLOCK])
{
    unsigned int w[64];
    unsigned int a, b, c, d, e, f, g, h;
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = ((unsigned int)block[i * 4] << 24) | ((unsigned int)block[i * 4 + 1] << 16)
             | ((unsigned int)block[i * 4 + 2] << 8) | (unsigned int)block[i * 4 + 3];
    }
    for (i = 16; i < 64; i++) {
        unsigned int s0 = rotate_right(w[i - 15], 7) ^ rotate_right(w[i - 15], 18) ^ (w[i - 15] >> 3);
        unsigned int s1 = rotate_right(w[i - 2], 17) ^ rotate_right(w[i - 2], 19) ^ (w[i - 2] >> 10);

        w[i] = w[i - 16] + s0 + w[i - 7] + s1;
    }

    a = sha->state[0]; b = sha->state[1]; c = sha->state[2]; d = sha->state[3];
    e = sha->state[4]; f = sha->state[5]; g = sha->state[6]; h = sha->state[7];

    for (i = 0; i < 64; i++) {
        unsigned int s1 = rotate_right(e, 6) ^ rotate_right(e, 11) ^ rotate_right(e, 25);
        unsigned int choose = (e & f) ^ (~e & g);
        unsigned int temp1 = h + s1 + choose + SHA_K[i] + w[i];
        unsigned int s0 = rotate_right(a, 2) ^ rotate_right(a, 13) ^ rotate_right(a, 22);
        unsigned int majority = (a & b) ^ (a & c) ^ (b & c);
        unsigned int temp2 = s0 + majority;

        h = g; g = f; f = e; e = d + temp1;
        d = c; c = b; b = a; a = temp1 + temp2;
    }

    sha->state[0] += a; sha->state[1] += b; sha->state[2] += c; sha->state[3] += d;
    sha->state[4] += e; sha->state[5] += f; sha->state[6] += g; sha->state[7] += h;
}

static void sha256_start(Sha256 *sha)
{
    sha->state[0] = 0x6a09e667; sha->state[1] = 0xbb67ae85;
    sha->state[2] = 0x3c6ef372; sha->state[3] = 0xa54ff53a;
    sha->state[4] = 0x510e527f; sha->state[5] = 0x9b05688c;
    sha->state[6] = 0x1f83d9ab; sha->state[7] = 0x5be0cd19;
    sha->buffer_len = 0;
    sha->total_len = 0;
}

static void sha256_add(Sha256 *sha, const unsigned char *data, int length)
{
    int i;

    for (i = 0; i < length; i++) {
        sha->buffer[sha->buffer_len] = data[i];
        sha->buffer_len++;
        if (sha->buffer_len == SHA_BLOCK) {
            sha256_block(sha, sha->buffer);
            sha->buffer_len = 0;
        }
    }
    sha->total_len += (unsigned long long)length;
}

static void sha256_finish(Sha256 *sha, unsigned char output[SHA_OUTPUT])
{
    unsigned long long bit_len = sha->total_len * 8;
    unsigned char one = 0x80;
    unsigned char zero = 0x00;
    unsigned char length_bytes[8];
    int i;

    sha256_add(sha, &one, 1);
    while (sha->buffer_len != 56) {
        sha256_add(sha, &zero, 1);
    }
    for (i = 0; i < 8; i++) {
        length_bytes[i] = (unsigned char)(bit_len >> (56 - i * 8));
    }
    sha256_add(sha, length_bytes, 8);

    for (i = 0; i < 8; i++) {
        output[i * 4] = (unsigned char)(sha->state[i] >> 24);
        output[i * 4 + 1] = (unsigned char)(sha->state[i] >> 16);
        output[i * 4 + 2] = (unsigned char)(sha->state[i] >> 8);
        output[i * 4 + 3] = (unsigned char)(sha->state[i]);
    }
}

static void hmac_sha256(const unsigned char *key, int key_len,
                        const unsigned char *data, int data_len,
                        unsigned char output[SHA_OUTPUT])
{
    unsigned char key_block[SHA_BLOCK];
    unsigned char inner_pad[SHA_BLOCK];
    unsigned char outer_pad[SHA_BLOCK];
    unsigned char inner_hash[SHA_OUTPUT];
    Sha256 sha;
    int i;

    memset(key_block, 0, SHA_BLOCK);
    if (key_len > SHA_BLOCK) {
        sha256_start(&sha);
        sha256_add(&sha, key, key_len);
        sha256_finish(&sha, key_block);
    } else {
        memcpy(key_block, key, (size_t)key_len);
    }
    for (i = 0; i < SHA_BLOCK; i++) {
        inner_pad[i] = key_block[i] ^ 0x36;
        outer_pad[i] = key_block[i] ^ 0x5c;
    }

    sha256_start(&sha);
    sha256_add(&sha, inner_pad, SHA_BLOCK);
    sha256_add(&sha, data, data_len);
    sha256_finish(&sha, inner_hash);

    sha256_start(&sha);
    sha256_add(&sha, outer_pad, SHA_BLOCK);
    sha256_add(&sha, inner_hash, SHA_OUTPUT);
    sha256_finish(&sha, output);
}

static void to_hex(const unsigned char *bytes, int length, char *hex)
{
    const char *digits = "0123456789abcdef";
    int i;

    for (i = 0; i < length; i++) {
        hex[i * 2] = digits[bytes[i] >> 4];
        hex[i * 2 + 1] = digits[bytes[i] & 0x0f];
    }
    hex[length * 2] = '\0';
}

void hash_password(const char *password, const char *salt_hex, char hash_hex[HASH_HEX_LEN])
{
    unsigned char first_input[SALT_HEX_LEN + 4];
    unsigned char u[SHA_OUTPUT];
    unsigned char result[SHA_OUTPUT];
    int password_len = (int)strlen(password);
    int salt_len = (int)strlen(salt_hex);
    int i, j;

    if (salt_len >= SALT_HEX_LEN) {
        salt_len = SALT_HEX_LEN - 1;
    }

    memcpy(first_input, salt_hex, (size_t)salt_len);
    first_input[salt_len] = 0;
    first_input[salt_len + 1] = 0;
    first_input[salt_len + 2] = 0;
    first_input[salt_len + 3] = 1;
    hmac_sha256((const unsigned char *)password, password_len, first_input, salt_len + 4, u);
    memcpy(result, u, SHA_OUTPUT);

    for (i = 1; i < HASH_ITERATIONS; i++) {
        hmac_sha256((const unsigned char *)password, password_len, u, SHA_OUTPUT, u);
        for (j = 0; j < SHA_OUTPUT; j++) {
            result[j] ^= u[j];
        }
    }
    to_hex(result, SHA_OUTPUT, hash_hex);
}

static void fill_random(unsigned char *bytes, int count)
{
    int filled = 0;
    int i;

#ifdef _WIN32
    for (i = 0; i < count; i++) {
        unsigned int number;

        if (rand_s(&number) != 0) {
            break;
        }
        bytes[i] = (unsigned char)number;
        filled++;
    }
#else
    {
        FILE *fp = fopen("/dev/urandom", "rb");

        if (fp != NULL) {
            filled = (int)fread(bytes, 1, (size_t)count, fp);
            fclose(fp);
        }
    }
#endif
    if (filled < count) {
        srand((unsigned int)time(NULL));
        for (i = filled; i < count; i++) {
            bytes[i] = (unsigned char)(rand() % 256);
        }
    }
}

void make_salt(char salt_hex[SALT_HEX_LEN])
{
    unsigned char bytes[(SALT_HEX_LEN - 1) / 2];

    fill_random(bytes, (SALT_HEX_LEN - 1) / 2);
    to_hex(bytes, (SALT_HEX_LEN - 1) / 2, salt_hex);
}

void make_temp_password(char password[TEMP_PASSWORD_LEN])
{
    const char *letters = "abcdefghjkmnpqrstuvwxyz23456789ab";
    unsigned char bytes[TEMP_PASSWORD_LEN - 1];
    int i;

    fill_random(bytes, TEMP_PASSWORD_LEN - 1);
    for (i = 0; i < TEMP_PASSWORD_LEN - 1; i++) {
        password[i] = letters[bytes[i] % 32];
    }
    password[TEMP_PASSWORD_LEN - 1] = '\0';
}

int same_hash(const char *hash_a, const char *hash_b)
{
    size_t length = strlen(hash_a);
    unsigned char difference = 0;
    size_t i;

    if (length != strlen(hash_b)) {
        return 0;
    }
    for (i = 0; i < length; i++) {
        difference |= (unsigned char)(hash_a[i] ^ hash_b[i]);
    }
    return difference == 0;
}
