/* TMD5: an MD5 digest calculation used by the memory-card save code to verify save data. The class
 * name and the method names Begin, Update, End and Transform come from an unstripped PS2 binary of
 * Sonic Heroes; local names are inferred from the MD5 algorithm. File name inferred from the class,
 * without its T (see VehicleCar.cpp). Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/System/MD5.h"
#include <cstring>

/* The four MD5 round functions. */
#define MD5_F(x, y, z) (((x) & (y)) | (~(x) & (z)))
#define MD5_G(x, y, z) (((x) & (z)) | ((y) & ~(z)))
#define MD5_H(x, y, z) ((x) ^ (y) ^ (z))
#define MD5_I(x, y, z) ((y) ^ ((x) | ~(z)))

#define MD5_ROTATE_LEFT(x, n) (((x) << (n)) | ((x) >> (32 - (n))))

/* One MD5 step: a = b + ((a + f(b, c, d) + x + t) <<< s). */
#define MD5_STEP(f, a, b, c, d, x, s, t)                                                           \
    {                                                                                              \
        (a) += f((b), (c), (d)) + (x) + (std::uint32_t)(t);                                        \
        (a) = MD5_ROTATE_LEFT((a), (s));                                                           \
        (a) += (b);                                                                                \
    }

TMD5::TMD5() {}

TMD5::~TMD5() {
    memset(m_bitCount, 0, sizeof(m_bitCount));
    memset(m_state, 0, sizeof(m_state));
    memset(m_buffer, 0, sizeof(m_buffer));
}

void TMD5::Transform(std::uint32_t *state, std::uint32_t *block) {
    std::uint32_t a = state[0];
    std::uint32_t b = state[1];
    std::uint32_t c = state[2];
    std::uint32_t d = state[3];

    MD5_STEP(MD5_F, a, b, c, d, block[0], 7, 0xD76AA478);
    MD5_STEP(MD5_F, d, a, b, c, block[1], 12, 0xE8C7B756);
    MD5_STEP(MD5_F, c, d, a, b, block[2], 17, 0x242070DB);
    MD5_STEP(MD5_F, b, c, d, a, block[3], 22, 0xC1BDCEEE);
    MD5_STEP(MD5_F, a, b, c, d, block[4], 7, 0xF57C0FAF);
    MD5_STEP(MD5_F, d, a, b, c, block[5], 12, 0x4787C62A);
    MD5_STEP(MD5_F, c, d, a, b, block[6], 17, 0xA8304613);
    MD5_STEP(MD5_F, b, c, d, a, block[7], 22, 0xFD469501);
    MD5_STEP(MD5_F, a, b, c, d, block[8], 7, 0x698098D8);
    MD5_STEP(MD5_F, d, a, b, c, block[9], 12, 0x8B44F7AF);
    MD5_STEP(MD5_F, c, d, a, b, block[10], 17, 0xFFFF5BB1);
    MD5_STEP(MD5_F, b, c, d, a, block[11], 22, 0x895CD7BE);
    MD5_STEP(MD5_F, a, b, c, d, block[12], 7, 0x6B901122);
    MD5_STEP(MD5_F, d, a, b, c, block[13], 12, 0xFD987193);
    MD5_STEP(MD5_F, c, d, a, b, block[14], 17, 0xA679438E);
    MD5_STEP(MD5_F, b, c, d, a, block[15], 22, 0x49B40821);

    MD5_STEP(MD5_G, a, b, c, d, block[1], 5, 0xF61E2562);
    MD5_STEP(MD5_G, d, a, b, c, block[6], 9, 0xC040B340);
    MD5_STEP(MD5_G, c, d, a, b, block[11], 14, 0x265E5A51);
    MD5_STEP(MD5_G, b, c, d, a, block[0], 20, 0xE9B6C7AA);
    MD5_STEP(MD5_G, a, b, c, d, block[5], 5, 0xD62F105D);
    MD5_STEP(MD5_G, d, a, b, c, block[10], 9, 0x02441453);
    MD5_STEP(MD5_G, c, d, a, b, block[15], 14, 0xD8A1E681);
    MD5_STEP(MD5_G, b, c, d, a, block[4], 20, 0xE7D3FBC8);
    MD5_STEP(MD5_G, a, b, c, d, block[9], 5, 0x21E1CDE6);
    MD5_STEP(MD5_G, d, a, b, c, block[14], 9, 0xC33707D6);
    MD5_STEP(MD5_G, c, d, a, b, block[3], 14, 0xF4D50D87);
    MD5_STEP(MD5_G, b, c, d, a, block[8], 20, 0x455A14ED);
    MD5_STEP(MD5_G, a, b, c, d, block[13], 5, 0xA9E3E905);
    MD5_STEP(MD5_G, d, a, b, c, block[2], 9, 0xFCEFA3F8);
    MD5_STEP(MD5_G, c, d, a, b, block[7], 14, 0x676F02D9);
    MD5_STEP(MD5_G, b, c, d, a, block[12], 20, 0x8D2A4C8A);

    MD5_STEP(MD5_H, a, b, c, d, block[5], 4, 0xFFFA3942);
    MD5_STEP(MD5_H, d, a, b, c, block[8], 11, 0x8771F681);
    MD5_STEP(MD5_H, c, d, a, b, block[11], 16, 0x6D9D6122);
    MD5_STEP(MD5_H, b, c, d, a, block[14], 23, 0xFDE5380C);
    MD5_STEP(MD5_H, a, b, c, d, block[1], 4, 0xA4BEEA44);
    MD5_STEP(MD5_H, d, a, b, c, block[4], 11, 0x4BDECFA9);
    MD5_STEP(MD5_H, c, d, a, b, block[7], 16, 0xF6BB4B60);
    MD5_STEP(MD5_H, b, c, d, a, block[10], 23, 0xBEBFBC70);
    MD5_STEP(MD5_H, a, b, c, d, block[13], 4, 0x289B7EC6);
    MD5_STEP(MD5_H, d, a, b, c, block[0], 11, 0xEAA127FA);
    MD5_STEP(MD5_H, c, d, a, b, block[3], 16, 0xD4EF3085);
    MD5_STEP(MD5_H, b, c, d, a, block[6], 23, 0x04881D05);
    MD5_STEP(MD5_H, a, b, c, d, block[9], 4, 0xD9D4D039);
    MD5_STEP(MD5_H, d, a, b, c, block[12], 11, 0xE6DB99E5);
    MD5_STEP(MD5_H, c, d, a, b, block[15], 16, 0x1FA27CF8);
    MD5_STEP(MD5_H, b, c, d, a, block[2], 23, 0xC4AC5665);

    MD5_STEP(MD5_I, a, b, c, d, block[0], 6, 0xF4292244);
    MD5_STEP(MD5_I, d, a, b, c, block[7], 10, 0x432AFF97);
    MD5_STEP(MD5_I, c, d, a, b, block[14], 15, 0xAB9423A7);
    MD5_STEP(MD5_I, b, c, d, a, block[5], 21, 0xFC93A039);
    MD5_STEP(MD5_I, a, b, c, d, block[12], 6, 0x655B59C3);
    MD5_STEP(MD5_I, d, a, b, c, block[3], 10, 0x8F0CCC92);
    MD5_STEP(MD5_I, c, d, a, b, block[10], 15, 0xFFEFF47D);
    MD5_STEP(MD5_I, b, c, d, a, block[1], 21, 0x85845DD1);
    MD5_STEP(MD5_I, a, b, c, d, block[8], 6, 0x6FA87E4F);
    MD5_STEP(MD5_I, d, a, b, c, block[15], 10, 0xFE2CE6E0);
    MD5_STEP(MD5_I, c, d, a, b, block[6], 15, 0xA3014314);
    MD5_STEP(MD5_I, b, c, d, a, block[13], 21, 0x4E0811A1);
    MD5_STEP(MD5_I, a, b, c, d, block[4], 6, 0xF7537E82);
    MD5_STEP(MD5_I, d, a, b, c, block[11], 10, 0xBD3AF235);
    MD5_STEP(MD5_I, c, d, a, b, block[2], 15, 0x2AD7D2BB);
    MD5_STEP(MD5_I, b, c, d, a, block[9], 21, 0xEB86D391);

    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
}

void TMD5::Begin() {
    m_bitCount[0] = 0;
    m_bitCount[1] = 0;
    m_state[0] = 0x67452301;
    m_state[1] = 0xEFCDAB89;
    m_state[2] = 0x98BADCFE;
    m_state[3] = 0x10325476;
}

void TMD5::Update(const void *data, std::uint32_t size) {
    const char *bytes = static_cast<const char *>(data);
    std::uint32_t block[16];
    int index = (m_bitCount[0] >> 3) & 0x3F;

    /* Add the size in bits to the 64-bit count. */
    if (m_bitCount[0] + (size << 3) < m_bitCount[0]) {
        m_bitCount[1]++;
    }
    m_bitCount[0] += size << 3;
    m_bitCount[1] += size >> 29;

    while (size--) {
        m_buffer[index++] = *bytes++;
        if (index == 64) {
            /* The block's words are little-endian. */
            for (std::uint32_t i = 0, j = 0; i < 16; i++, j += 4) {
                block[i] = ((std::uint32_t)m_buffer[j + 3] << 24) |
                           ((std::uint32_t)m_buffer[j + 2] << 16) |
                           ((std::uint32_t)m_buffer[j + 1] << 8) | (std::uint32_t)m_buffer[j];
            }
            Transform(m_state, block);
            index = 0;
        }
    }
}

void TMD5::End(void *digest) {
    u8 *out = static_cast<u8 *>(digest);
    u8 padding[64];
    std::uint32_t block[16];
    int index;
    std::uint32_t paddingSize;

    /* Unlike standard MD5, the padding has no leading 0x80 byte: it is all zero. */
    memset(padding, 0, sizeof(padding));

    /* The last two words of the final block are the bit count before padding. */
    block[14] = m_bitCount[0];
    block[15] = m_bitCount[1];

    /* Pad to 56 bytes past a block boundary. */
    index = (m_bitCount[0] >> 3) & 0x3F;
    paddingSize = index < 56 ? 56 - index : 120 - index;
    Update(padding, paddingSize);

    for (std::uint32_t i = 0, j = 0; i < 14; i++, j += 4) {
        block[i] = ((std::uint32_t)m_buffer[j + 3] << 24) | ((std::uint32_t)m_buffer[j + 2] << 16) |
                   ((std::uint32_t)m_buffer[j + 1] << 8) | (std::uint32_t)m_buffer[j];
    }
    Transform(m_state, block);

    /* The digest bytes are little-endian too. */
    for (std::uint32_t i = 0, j = 0; i < 4; i++, j += 4) {
        out[j] = m_state[i] & 0xFF;
        out[j + 1] = (m_state[i] >> 8) & 0xFF;
        out[j + 2] = (m_state[i] >> 16) & 0xFF;
        out[j + 3] = (m_state[i] >> 24) & 0xFF;
    }
}
