#include <fcntl.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#define BLOCK_BITS 512
#define BLOCK_BYTES 64
#define WORD_BITS 32
#define WORD_BYTES 4
#define PAGE_SIZE 16384
#define S(n, X) (((X) << (n)) | ((X) >> (32 - (n))))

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

i32
main(i32 argc, char **argv)
{
    if (argc < 2)
    {
        write(STDOUT_FILENO, "usage: sha1 [FILE]...\n", 23);
        return 1;
    }

    for (u32 input_idx = 1; input_idx < argc; input_idx++)
    {
        /* process + pad input */
        u8 buf[PAGE_SIZE];
        u64 size = 0;
        u64 offset = 0;
        u32 done = 0, last = 0;
        u64 read_size, block_count;
        u32 H[5] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476, 0xc3d2e1f0};
        u32 W[80];
        int fd = open(argv[input_idx], O_RDONLY);

        while (!done)
        {
            /* stream a page and process */
            {
                read_size = pread(fd, buf, PAGE_SIZE, offset);
                u64 message_size_idx;
                if (last || read_size == 0)
                {
                    buf[read_size] = 0x80;
                    if (read_size + 1 + 8 < BLOCK_BYTES)
                    {
                        block_count = 1;
                        message_size_idx = BLOCK_BYTES - 8;
                    }
                    else
                    {
                        block_count = 2;
                        message_size_idx = 2 * BLOCK_BYTES - 8;
                    }
                    for (u32 i = read_size + 1; i < message_size_idx; i++) buf[i] = 0;
                    u64 message_size = __builtin_bswap64(size * 8);
                    memcpy(&buf[message_size_idx], &message_size, 8);
                    done = 1;
                }
                else
                {
                    size += read_size;
                    offset += read_size;
                    block_count = read_size / BLOCK_BYTES;
                    if (read_size < PAGE_SIZE)
                    {
                        offset -= read_size % BLOCK_BYTES;
                        last = 1;
                    }
                }
            }

            /* compute message digest */
            for (u32 i = 0; i < block_count; i++)
            {
                memcpy(W, &buf[(i * BLOCK_BYTES)], 64);
                for (u32 t = 0; t < 16; t++)
                {
                    W[t] = __builtin_bswap32(W[t]);
                }

                for (u32 t = 16; t < 80; t++)
                {
                    W[t] = S(1, W[t - 3] ^ W[t - 8] ^ W[t - 14] ^ W[t - 16]);
                }

                u32 A = H[0], B = H[1], C = H[2], D = H[3], E = H[4];
                for (u32 t = 0; t < 20; t++)
                {
                    u32 tmp = S(5, A) + ((B & C) | ((~B) & D)) + E + W[t] + K[t / 20];
                    E = D, D = C, C = S(30, B), B = A, A = tmp;
                }

                for (u32 t = 20; t < 40; t++)
                {
                    u32 tmp = S(5, A) + (B ^ C ^ D) + E + W[t] + K[t / 20];
                    E = D, D = C, C = S(30, B), B = A, A = tmp;
                }

                for (u32 t = 40; t < 60; t++)
                {
                    u32 tmp = S(5, A) + ((B & C) | (B & D) | (C & D)) + E + W[t] + K[t / 20];
                    E = D, D = C, C = S(30, B), B = A, A = tmp;
                }

                for (u32 t = 60; t < 80; t++)
                {
                    u32 tmp = S(5, A) + (B ^ C ^ D) + E + W[t] + K[t / 20];
                    E = D, D = C, C = S(30, B), B = A, A = tmp;
                }

                H[0] += A, H[1] += B, H[2] += C, H[3] += D, H[4] += E;
            }
        }

        /* print message digest */
        char out[41];
        for (u32 i = 0; i < 5; i++)
        {
            out[i * 8] = hexval[(H[i] >> 28) & 0xf];
            out[i * 8 + 1] = hexval[(H[i] >> 24) & 0xf];
            out[i * 8 + 2] = hexval[(H[i] >> 20) & 0xf];
            out[i * 8 + 3] = hexval[(H[i] >> 16) & 0xf];
            out[i * 8 + 4] = hexval[(H[i] >> 12) & 0xf];
            out[i * 8 + 5] = hexval[(H[i] >> 8) & 0xf];
            out[i * 8 + 6] = hexval[(H[i] >> 4) & 0xf];
            out[i * 8 + 7] = hexval[(H[i]) & 0xf];
        }
        out[40] = '\n';
        write(STDOUT_FILENO, out, 41);
    }

    return 0;
}
