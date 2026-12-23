#include <dolphin/types.h>

__declspec(section ".init") void *TRK_memcpy(void *dst, const void *src, size_t n);
__declspec(section ".init") void *TRK_memset(void *dst, int val, size_t n);

/* Sets n bytes to the low byte of val, like the runtime library's __fill_mem: from 32 bytes on
 * single bytes up to a word boundary, then eight words at a time, then single words; the last bytes
 * are set one by one. dst stays one byte or one word in front of the next store. */
void TRK_fill_mem(void *dst, int val, size_t n) {
    u32 v = (u8)val;
    u32 i;

    dst = (u8 *)dst - 1;

    if (n >= 32) {
        i = (~(u32)dst) & 3;

        if (i) {
            n -= i;

            do {
                *++((u8 *)dst) = v;
            } while (--i);
        }

        if (v)
            v |= v << 24 | v << 16 | v << 8;

        /* On to words. In one expression, the compiler would swap the registers of dst and i. */
        dst = (u8 *)dst + 1;
        dst = (u32 *)dst - 1;

        i = n / 32;

        if (i) {
            do {
                *++((u32 *)dst) = v;
                *++((u32 *)dst) = v;
                *++((u32 *)dst) = v;
                *++((u32 *)dst) = v;
                *++((u32 *)dst) = v;
                *++((u32 *)dst) = v;
                *++((u32 *)dst) = v;
                *++((u32 *)dst) = v;
            } while (--i);
        }

        i = (n / 4) % 8;

        if (i) {
            do {
                *++((u32 *)dst) = v;
            } while (--i);
        }

        dst = (u32 *)dst + 1;
        dst = (u8 *)dst - 1;

        n %= 4;
    }

    if (n)
        do {
            *++((u8 *)dst) = v;
        } while (--n);
}

void *TRK_memcpy(void *dst, const void *src, size_t n) {
    const u8 *s = (const u8 *)src - 1;
    u8 *d = (u8 *)dst - 1;

    n++;
    while (--n != 0)
        *++d = *++s;
    return dst;
}

void *TRK_memset(void *dst, int val, size_t n) {
    TRK_fill_mem(dst, val, n);
    return dst;
}
