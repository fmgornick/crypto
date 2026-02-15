#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define BLOCK_SIZE 64                                /* 512 bits */
#define WORD_SIZE 4                                  /* 32 bits */
#define S(n, X) (((X) << (n)) | ((X) >> (32 - (n)))) /* left circular shift (32-bit) */

typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;
typedef float f32;
typedef double f64;

const u8 hexval[16] = "0123456789abcdef";
const u32 K[4] = {0x5a827999, 0x6ed9eba1, 0x8f1bbcdc, 0xca62c1d6};

u32 f(u32 t, u32 B, u32 C, u32 D);

i32
main(i32 argc, char **argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "usage: sha1 [FILE]...\n");
        return 1;
    }

    for (u32 input_idx = 1; input_idx < argc; input_idx++)
    {
        /* process + pad input */
        u8 *buf;
        u64 size, padded_size, block_count;
        {
            FILE *file = fopen(argv[input_idx], "rb");
            fseek(file, 0, SEEK_END);
            size = ftell(file);
            padded_size = size + 1 + 8;
            if (padded_size % BLOCK_SIZE != 0) padded_size += BLOCK_SIZE - (padded_size % BLOCK_SIZE);
            block_count = padded_size / BLOCK_SIZE;
            fseek(file, 0, SEEK_SET);
            buf = (u8 *)malloc(padded_size);
            memset(buf, 0, padded_size);
            fread(buf, 1, size, file);
            buf[size] = 0x80;
            for (i32 i = 8; i > 0; i--) buf[padded_size - i] = (size * 8) >> (8 * (i - 1)) & 0xff;
            fclose(file);
        }

        /* compute message digest */
        u32 H[5] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0};
        u32 W[80];
        for (u32 i = 0; i < block_count; i++)
        {
            for (u32 t = 0; t < 16; t++)
            {
                W[t] = buf[(i * BLOCK_SIZE) + (t * WORD_SIZE)] << 24;
                W[t] |= buf[(i * BLOCK_SIZE) + (t * WORD_SIZE) + 1] << 16;
                W[t] |= buf[(i * BLOCK_SIZE) + (t * WORD_SIZE) + 2] << 8;
                W[t] |= buf[(i * BLOCK_SIZE) + (t * WORD_SIZE) + 3];
            }

            for (u32 t = 16; t < 80; t++)
            {
                W[t] = S(1, W[t - 3] ^ W[t - 8] ^ W[t - 14] ^ W[t - 16]);
            }

            u32 A = H[0], B = H[1], C = H[2], D = H[3], E = H[4];
            for (u32 t = 0; t < 80; t++)
            {
                u32 tmp = S(5, A) + f(t, B, C, D) + E + W[t] + K[t / 20];
                E = D, D = C, C = S(30, B), B = A, A = tmp;
            }

            H[0] += A, H[1] += B, H[2] += C, H[3] += D, H[4] += E;
        }

        /* print message digest */
        for (u32 i = 0; i < 5; i++)
        {
            fputc(hexval[(H[i] >> 28) & 0xf], stdout);
            fputc(hexval[(H[i] >> 24) & 0xf], stdout);
            fputc(hexval[(H[i] >> 20) & 0xf], stdout);
            fputc(hexval[(H[i] >> 16) & 0xf], stdout);
            fputc(hexval[(H[i] >> 12) & 0xf], stdout);
            fputc(hexval[(H[i] >> 8) & 0xf], stdout);
            fputc(hexval[(H[i] >> 4) & 0xf], stdout);
            fputc(hexval[(H[i]) & 0xf], stdout);
        }
        fputc('\n', stdout);
        free(buf);
    }

    return 0;
}

u32
f(u32 t, u32 B, u32 C, u32 D)
{
    if (0 <= t && t <= 19) return (B & C) | ((~B) & D);
    else if (20 <= t && t <= 39) return B ^ C ^ D;
    else if (40 <= t && t <= 59) return (B & C) | (B & D) | (C & D);
    else if (60 <= t && t <= 79) return B ^ C ^ D;
    else return 0;
}
