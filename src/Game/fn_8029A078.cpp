/* Save-data digest and block operations. The file name and boundary are inferred. */
#include "Game/TMemoryCardCtrl.h"

#include "Game/UnkCipher_80297FBC.h"
#include "Game/UnkDigest_80298D84.h"
#include "Game/UnkObject_800BB74C.h"
#include <cstring>

static const char s_key[8] = {'\xEE', '\xB0', '\x6C', '\xAE', '\xA4', '\x78', '\x49', '\x90'};

void fn_8029A164(UnkObject_801E55E0 *save, int encrypt) {
    if (save != 0) {
        char in[8];
        char out[8];
        UnkCipher_80297FBC cipher;
        /* Whole 8-byte blocks only: the last 4 bytes stay as they are. */
        u32 left = sizeof(UnkObject_801E55E0) & ~7;
        u8 *block = (u8 *)save;

        cipher.fn_80297E18(s_key);
        do {
            memset(in, 0, 8);
            memcpy(in, block, 8);
            cipher.fn_80297AB0(in, out, encrypt);
            memcpy(block, out, 8);
            left -= 8;
            block += 8;
        } while (left != 0);
        memset(in, 0, 8);
        memset(out, 0, 8);
    }
}

void fn_8029A104(UnkObject_801E55E0 *save) {
    UnkDigest_80298D84 md5;

    md5.fn_802982B8();
    md5.fn_802981C0((u8 *)save + 0x10, sizeof(UnkObject_801E55E0) - 0x10);
    md5.fn_80297FF4((u8 *)save);
}

bool fn_8029A078(UnkObject_801E55E0 *save) {
    u8 digest[16];
    UnkDigest_80298D84 md5;

    md5.fn_802982B8();
    md5.fn_802981C0((u8 *)save + 0x10, sizeof(UnkObject_801E55E0) - 0x10);
    md5.fn_80297FF4(digest);
    bool intact = memcmp(digest, save, 0x10) == 0;
    memset(digest, 0, 0x10);
    return intact;
}
