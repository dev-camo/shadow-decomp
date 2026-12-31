/* Save-data digest and block operations (nMemoryCardUtil). The namespace, function names
 * (CheckMD5, MakeMD5, Crypt) and static DESKEY name come from an unstripped PS2 binary of Sonic
 * Heroes; the file name is inferred. The boundary is proven by .sdata2 order: placing these three
 * functions in TMemoryCardCtrl.cpp puts DESKEY first in .sdata2, whereas in the original DESKEY
 * follows all constants of TMemoryCardCtrl.cpp. */
#include "Game/SaveCycle/TMemoryCardCtrl.h"

#include "Game/System/TDes.h"
#include "Game/System/TMD5.h"
#include "Game/Common/SaveData.h"
#include <cstring>

static const char DESKEY[8] = {'\xEE', '\xB0', '\x6C', '\xAE', '\xA4', '\x78', '\x49', '\x90'};

namespace nMemoryCardUtil {

void Crypt(SAVEDATA *save, int encrypt) {
    if (save) {
        char in[8];
        char out[8];
        TDes cipher;
        /* Whole 8-byte blocks only: the last 4 bytes stay as they are. */
        u32 left = sizeof(SAVEDATA) & ~7;
        u8 *block = reinterpret_cast<u8 *>(save);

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

void MakeMD5(SAVEDATA *save) {
    TMD5 md5;

    md5.Begin();
    md5.Update(reinterpret_cast<u8 *>(save) + sizeof(save->digest),
               sizeof(SAVEDATA) - sizeof(save->digest));
    md5.End(save->digest);
}

bool CheckMD5(SAVEDATA *save) {
    u8 digest[16];
    TMD5 md5;

    md5.Begin();
    md5.Update(reinterpret_cast<u8 *>(save) + sizeof(save->digest),
               sizeof(SAVEDATA) - sizeof(save->digest));
    md5.End(digest);
    bool intact = memcmp(digest, save->digest, sizeof(digest)) == 0;
    memset(digest, 0, sizeof(digest));
    return intact;
}

} // namespace nMemoryCardUtil
