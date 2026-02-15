#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#define BLOCK_SIZE 64
#define WORD_SIZE 4
#define BLOCK_SIZE_BITS 512
#define WORD_SIZE_BITS 32
#define S(X, n) (((X) << (n)) | ((X) >> (32 - (n))))

typedef int8_t i8;
typedef int16_t i16;
typedef int32_t i32;
typedef int64_t i64;
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef uint64_t u64;

const u8 hexval[16] = "0123456789abcdef";
const u32 K[4] = {
    0x5a827999,
    0x6ed9eba1,
    0x8f1bbcdc,
    0xca62c1d6,
};

u32 f(u32 t, u32 B, u32 C, u32 D);

i32
main(i32 argc, char **argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "usage: sha0 [FILE]...\n");
        return 1;
    }

    for (int i = 1; i < argc; i++)
    {
        u64 absolute_size, padded_size, block_count;
        u8 *buf;

        /* file */
        {
            FILE *file = fopen(argv[i], "rb");
            fseek(file, 0, SEEK_END);
            absolute_size = ftell(file);
            padded_size = absolute_size + (BLOCK_SIZE - (absolute_size % BLOCK_SIZE));
            if ((absolute_size * 8) % BLOCK_SIZE_BITS > 447) padded_size += BLOCK_SIZE;
            block_count = padded_size / 64;
            fseek(file, 0, SEEK_SET);
            buf = (u8 *)malloc(padded_size);
            memset(buf, 0, padded_size);
            fread(buf, 1, absolute_size, file);
            buf[absolute_size] = 0x80;
            for (i32 j = 8; j > 0; j--)
            {
                buf[padded_size - j] = ((absolute_size * 8) >> (8 * (j - 1))) & 0xff;
            }
            fclose(file);
        }

        /* string */
        /* { */
        /*     absolute_size = strlen(argv[i]); */
        /*     padded_size = absolute_size + 1 + 8; */
        /*     if (padded_size % BLOCK_SIZE != 0) padded_size += BLOCK_SIZE - (padded_size % BLOCK_SIZE); */
        /*     block_count = padded_size / 64; */
        /*     buf = (u8 *)malloc(padded_size); */
        /*     memset(buf, 0, padded_size); */
        /*     for (u32 j = 0; j < absolute_size; j++) buf[j] = (u8)argv[i][j]; */
        /*     buf[absolute_size] = 0x80; */
        /*     for (i32 j = 8; j > 0; j--) */
        /*     { */
        /*         buf[padded_size - j] = ((absolute_size * 8) >> (8 * (j - 1))) & 0xff; */
        /*     } */
        /* } */

        /* print */
        /* { */
        /*     for (int j = 0; j < padded_size; j++) */
        /*     { */
        /*         if (j != 0) */
        /*         { */
        /*             if (j % 4 == 0) fputc(' ', stdout); */
        /*             if (j % 16 == 0) fputc('\n', stdout); */
        /*             if (j % 64 == 0) fputc('\n', stdout); */
        /*         } */
        /*         fputc(hexval[buf[j] >> 4], stdout); */
        /*         fputc(hexval[buf[j] & 0xF], stdout); */
        /*     } */
        /*     fputc('\n', stdout); */
        /* } */

        u32 H[5] = {
            0x67452301,
            0xefcdab89,
            0x98badcfe,
            0x10325476,
            0xc3d2e1f0,
        };
        for (u64 j = 0; j < block_count; j++)
        {
            u32 W[80] = {0};
            for (u32 t = 0; t < 80; t++)
            {
                if (t < 16)
                {
                    for (u32 k = 0; k < 4; k++)
                    {
                        W[t] |= buf[(j * BLOCK_SIZE) + (t * 4) + k] << (8 * (4 - k - 1));
                    }
                }
                else
                {
                    W[t] = (W[t - 3] ^ W[t - 8] ^ W[t - 14] ^ W[t - 16]);
                }
            }
            u32 A = H[0];
            u32 B = H[1];
            u32 C = H[2];
            u32 D = H[3];
            u32 E = H[4];
            for (u32 t = 0; t < 80; t++)
            {
                u32 tmp = S(A, 5) + f(t, B, C, D) + E + W[t] + K[t / 20];
                E = D;
                D = C;
                C = S(B, 30);
                B = A;
                A = tmp;
            }
            H[0] += A;
            H[1] += B;
            H[2] += C;
            H[3] += D;
            H[4] += E;
        }

        for (u32 j = 0; j < 5; j++)
        {
            for (i32 k = 7; k >= 0; k--)
            {
                fputc(hexval[(H[j] >> (4 * k)) & 0xF], stdout);
            }
        }
        fputc('\n', stdout);

        free(buf);
    }

    return 0;
}

u32
f(u32 t, u32 B, u32 C, u32 D)
{
    if (0 <= t && t <= 19) return ((B & C) | ((~B) & D));
    else if (20 <= t && t <= 39) return (B ^ C ^ D);
    else if (40 <= t && t <= 59) return ((B & C) | (B & D) | (C & D));
    else if (60 <= t && t <= 79) return (B ^ C ^ D);
    else return 0;
}
