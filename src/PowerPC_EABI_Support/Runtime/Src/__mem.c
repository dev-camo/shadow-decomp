#include <cstddef>

/* The start-up code copies and clears the program's data with these functions (see
 * dolphin/__start.c), so they are in its section. <cstring> declares two of them without the
 * section; it must not come first, because the compiler keeps the section of the first
 * declaration. */
__declspec(section ".init") void *memcpy(void *dst, const void *src, size_t n);
__declspec(section ".init") void __fill_mem(void *dst, int val, size_t n);
__declspec(section ".init") void *memset(void *dst, int val, size_t n);

/* Copies n bytes; from the last one down when the source lies in front of the destination, so that
 * overlapping blocks are copied correctly. */
void *memcpy(void *dst, const void *src, size_t n) {
    const unsigned char *from;
    unsigned char *to;

    if ((unsigned long)src >= (unsigned long)dst) {
        from = (const unsigned char *)src - 1;
        to = (unsigned char *)dst - 1;
        n++;
        while (--n != 0) {
            *++to = *++from;
        }
    } else {
        from = (const unsigned char *)src + n;
        to = (unsigned char *)dst + n;
        n++;
        while (--n != 0) {
            *--to = *--from;
        }
    }
    return dst;
}

/* Sets n bytes to the low byte of val. From 32 bytes on: single bytes up to a word boundary, then
 * eight words at a time, then single words; the last bytes are set one by one. */
void __fill_mem(void *dst, int val, size_t n) {
    unsigned char *bytes = (unsigned char *)dst - 1;
    unsigned long value = (unsigned char)val;
    unsigned long *words;
    unsigned long count;

    if (n >= 32) {
        count = ~(unsigned long)bytes & 3;
        if (count != 0) {
            n -= count;
            do {
                *++bytes = value;
            } while (--count != 0);
        }

        if (value != 0) {
            value |= value << 24 | value << 16 | value << 8;
        }

        words = (unsigned long *)(bytes + 1) - 1;
        count = n / 32;
        if (count != 0) {
            do {
                *++words = value;
                *++words = value;
                *++words = value;
                *++words = value;
                *++words = value;
                *++words = value;
                *++words = value;
                *++words = value;
            } while (--count != 0);
        }

        count = n / 4 % 8;
        if (count != 0) {
            do {
                *++words = value;
            } while (--count != 0);
        }

        bytes = (unsigned char *)(words + 1) - 1;
        n %= 4;
    }

    if (n != 0) {
        do {
            *++bytes = value;
        } while (--n != 0);
    }
}

void *memset(void *dst, int val, size_t n) {
    __fill_mem(dst, val, n);
    return dst;
}
