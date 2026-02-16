#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>

#define BLOCK_BITS 512
#define BLOCK_BYTES 64
#define WORD_BITS 32
#define WORD_BYTES 4
#define ROTL(n, X) (((X) << (n)) | ((X) >> (WORD_BITS - (n))))
#define ROTR(n, X) (((X) >> (n)) | ((X) << (WORD_BITS - (n))))
#define CH(x, y, z) (((x) & (y)) ^ ((~(x)) & (z)))
#define MAJ(x, y, z) (((x) & (y)) ^ ((x) & (z)) ^ ((y) & (z)))
#define BSIG0(x) (ROTR(2, x) ^ ROTR(13, x) ^ ROTR(22, x))
#define BSIG1(x) (ROTR(6, x) ^ ROTR(11, x) ^ ROTR(25, x))
#define SSIG0(x) (ROTR(7, x) ^ ROTR(18, x) ^ ((x) >> 3))
#define SSIG1(x) (ROTR(17, x) ^ ROTR(19, x) ^ ((x) >> 10))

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
const u32 K[64] = {
    0x428a2f98, 0x71374491, 0xb5c0fbcf, 0xe9b5dba5, /**/
    0x3956c25b, 0x59f111f1, 0x923f82a4, 0xab1c5ed5, /**/
    0xd807aa98, 0x12835b01, 0x243185be, 0x550c7dc3, /**/
    0x72be5d74, 0x80deb1fe, 0x9bdc06a7, 0xc19bf174, /**/
    0xe49b69c1, 0xefbe4786, 0x0fc19dc6, 0x240ca1cc, /**/
    0x2de92c6f, 0x4a7484aa, 0x5cb0a9dc, 0x76f988da, /**/
    0x983e5152, 0xa831c66d, 0xb00327c8, 0xbf597fc7, /**/
    0xc6e00bf3, 0xd5a79147, 0x06ca6351, 0x14292967, /**/
    0x27b70a85, 0x2e1b2138, 0x4d2c6dfc, 0x53380d13, /**/
    0x650a7354, 0x766a0abb, 0x81c2c92e, 0x92722c85, /**/
    0xa2bfe8a1, 0xa81a664b, 0xc24b8b70, 0xc76c51a3, /**/
    0xd192e819, 0xd6990624, 0xf40e3585, 0x106aa070, /**/
    0x19a4c116, 0x1e376c08, 0x2748774c, 0x34b0bcb5, /**/
    0x391c0cb3, 0x4ed8aa4a, 0x5b9cca4f, 0x682e6ff3, /**/
    0x748f82ee, 0x78a5636f, 0x84c87814, 0x8cc70208, /**/
    0x90befffa, 0xa4506ceb, 0xbef9a3f7, 0xc67178f2, /**/
};

i32
main(i32 argc, char **argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "usage: sha224 [FILE]...\n");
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
            if (padded_size % BLOCK_BYTES != 0) padded_size += BLOCK_BYTES - (padded_size % BLOCK_BYTES);
            block_count = padded_size / BLOCK_BYTES;
            fseek(file, 0, SEEK_SET);
            buf = (u8 *)malloc(padded_size);
            memset(buf, 0, padded_size);
            fread(buf, 1, size, file);
            buf[size] = 0x80;
            for (i32 i = 8; i > 0; i--) buf[padded_size - i] = (size * 8) >> (8 * (i - 1)) & 0xff;
            fclose(file);
        }

        /* compute message digest */
        u32 H[8] = {
            0xc1059ed8,
            0x367cd507,
            0x3070dd17,
            0xf70e5939,
            0xffc00b31,
            0x68581511,
            0x64f98fa7,
            0xbefa4fa4,
        };
        u32 W[64];
        for (u32 i = 0; i < block_count; i++)
        {
            for (u32 t = 0; t < 16; t++)
            {
                W[t] = buf[(i * BLOCK_BYTES) + (t * WORD_BYTES)] << 24;
                W[t] |= buf[(i * BLOCK_BYTES) + (t * WORD_BYTES) + 1] << 16;
                W[t] |= buf[(i * BLOCK_BYTES) + (t * WORD_BYTES) + 2] << 8;
                W[t] |= buf[(i * BLOCK_BYTES) + (t * WORD_BYTES) + 3];
            }

            for (u32 t = 16; t < 64; t++)
            {
                W[t] = SSIG1(W[t - 2]) + W[t - 7] + SSIG0(W[t - 15]) + W[t - 16];
            }

            u32 a = H[0], b = H[1], c = H[2], d = H[3];
            u32 e = H[4], f = H[5], g = H[6], h = H[7];
            for (u32 t = 0; t < 64; t++)
            {
                u32 t1 = h + BSIG1(e) + CH(e, f, g) + K[t] + W[t];
                u32 t2 = BSIG0(a) + MAJ(a, b, c);
                h = g, g = f, f = e, e = d + t1;
                d = c, c = b, b = a, a = t1 + t2;
            }

            H[0] += a, H[1] += b, H[2] += c, H[3] += d;
            H[4] += e, H[5] += f, H[6] += g, H[7] += h;
        }

        /* print message digest */
        for (u32 i = 0; i < 7; i++)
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
