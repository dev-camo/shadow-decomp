/* Save-data digest and block operations (nMemoryCardUtil). The namespace, function names
 * (CheckMD5, MakeMD5, Crypt) and static DESKEY name come from an unstripped PS2 binary of Sonic
 * Heroes; the file name is inferred. The boundary is proven by .sdata2 order: placing these three
 * functions in TMemoryCardCtrl.cpp puts DESKEY first in .sdata2, whereas in the original DESKEY
 * follows all constants of TMemoryCardCtrl.cpp. */
#include "Game/TMemoryCardCtrl.h"

#include "Game/TDes.h"
#include "Game/TMD5.h"
#include "Game/UnkObject_800BB74C.h"
#include <cstring>

static const char DESKEY[8] = {'\xEE', '\xB0', '\x6C', '\xAE', '\xA4', '\x78', '\x49', '\x90'};

namespace nMemoryCardUtil {

void Crypt(UnkObject_801E55E0 *save, int encrypt) {
    if (save != 0) {
        char in[8];
        char out[8];
        TDes cipher;
        /* Whole 8-byte blocks only: the last 4 bytes stay as they are. */
        u32 left = sizeof(UnkObject_801E55E0) & ~7;
        u8 *block = (u8 *)save;

        cipher.MakeKey(DESKEY);
        do {
            memset(in, 0, 8);
            memcpy(in, block, 8);
            cipher.Crypt(in, out, encrypt);
            memcpy(block, out, 8);
            left -= 8;
            block += 8;
        } while (left != 0);
        memset(in, 0, 8);
        memset(out, 0, 8);
    }
}

void MakeMD5(UnkObject_801E55E0 *save) {
    TMD5 md5;

    md5.Begin();
    md5.Update((u8 *)save + 0x10, sizeof(UnkObject_801E55E0) - 0x10);
    md5.End(save);
}

bool CheckMD5(UnkObject_801E55E0 *save) {
    u8 digest[16];
    TMD5 md5;

    md5.Begin();
    md5.Update((u8 *)save + 0x10, sizeof(UnkObject_801E55E0) - 0x10);
    md5.End(digest);
    bool intact = memcmp(digest, save, 0x10) == 0;
    memset(digest, 0, 0x10);
    return intact;
}

} // namespace nMemoryCardUtil
