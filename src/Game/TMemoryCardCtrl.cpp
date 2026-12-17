#include "Game/TMemoryCardCtrl.h"

#include "Game/UnkCardImage_8029C00C.h"
#include "Game/UnkCipher_80297FBC.h"
#include "Game/UnkDigest_80298D84.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkMemoryCard_8029BCC8.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkObject_802E4908.h"
#include "Game/gcn.h"
#include <cstdio>
#include <cstring>

static const char *s_iconNames[3] = {"mc_icon01.tp", "mc_icon02.tp", "mc_icon03.tp"};
static const char *s_name = "MemoryCardManager";
static const char s_makerCode[] = "8P";
static const char s_gameCodeJ[4] = {'G', 'U', 'P', 'J'};
static const char s_gameCodeE[4] = {'G', 'U', 'P', 'E'};
static const char s_gameCodeP[4] = {'G', 'U', 'P', 'P'};
/* Full-width digits; nothing in the game reads this table. */
static const char *const s_digits[10] = {"０", "１", "２", "３", "４",
                                         "５", "６", "７", "８", "９"};

/* The banner and the three icon textures that fn_80299FE0 loads, and the game's save data. */
static void *s_banner;
static void *s_icons[3];
/* Set while a create, save or format operation runs (it is only written in this file). */
static bool s_writing;
static UnkObject_800BB74C *s_saveObject;

static const char s_key[8] = {'\xEE', '\xB0', '\x6C', '\xAE', '\xA4', '\x78', '\x49', '\x90'};

void fn_8029A164(UnkObject_801E55E0 *save, int encrypt) {
    if (save != 0) {
        u8 in[8];
        u8 out[8];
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

void fn_80299FE0(void) {
    if (s_banner == 0) {
        s_banner = fn_800371D8()->Load("mc_bunner_e.tp", 0);
    }
    for (int i = 0; i != 3; i++) {
        if (s_icons[i] == 0) {
            s_icons[i] = fn_800371D8()->Load(s_iconNames[i], 0);
        }
    }
    s_saveObject = fn_800BB74C();
}

void fn_80299F5C(void) {
    s_saveObject = 0;
    if (s_banner != 0) {
        fn_80049B34(s_banner);
        s_banner = 0;
    }
    for (int i = 0; i != 3; i++) {
        if (s_icons[i] != 0) {
            fn_80049B34(s_icons[i]);
            s_icons[i] = 0;
        }
    }
    s_writing = false;
}

Task *fn_80299F14(Task *parent) {
    return new TMemoryCardCtrl(parent);
}

TMemoryCardCtrl::TMemoryCardCtrl(Task *parent) : Task(parent) {
    m_name = s_name;
    field_0x30[0] = '\0';
    field_0xBC = 0;
    field_0xC0 = 0;
    field_0x268 = 0;
    field_0xC4 = 0;
    for (int i = 0; i < 100; i++) {
        field_0xD8[i] = 2;
    }
    field_0xCC = 0;
    field_0x28 = UnkMemoryCard_8029BCC8::fn_8029BDB4(0);
    field_0x2C = UnkCardImage_8029C00C::fn_8029C16C(s_banner, 0, s_icons[0], 0, 1, 0, 1, "GAMENAME",
                                                    "FILEINFO");
    if (field_0x28 != 0) {
        /* The game code follows the language: 1 English (USA), 2 PAL, otherwise Japanese. */
        switch (lbl_8057D6A0.field_0x40) {
        case 1:
            field_0x28->fn_8029A228(s_makerCode, s_gameCodeE);
            break;
        case 2:
            field_0x28->fn_8029A228(s_makerCode, s_gameCodeP);
            break;
        case 0:
        default:
            field_0x28->fn_8029A228(s_makerCode, s_gameCodeJ);
            break;
        }
    }
    field_0x26C = "SHADOWTHEHEDGEHOG";
    field_0x270 = "SHADOWTHEHEDGEHOG";
    /* The image block takes whole 32-byte units and the file whole 0x2000-byte card blocks. */
    field_0xD0 = (field_0x2C->fn_8029BFB0() + 0x1F) & ~0x1F;
    field_0xD4 = (field_0xD0 + sizeof(UnkObject_801E55E0) + 0x1FFF) & ~0x1FFF;
    field_0xB0 = (u8 *)fn_80049B60(field_0xD4, 1, 2);
    field_0xB8 = (UnkObject_801E55E0 *)(field_0xB0 + field_0xD0);
    field_0xB4 = 0;
    field_0x274 = 0;
    field_0x278 = 0;
    field_0x27C = true;
    SetUpdateWhilePaused();
}

TMemoryCardCtrl::~TMemoryCardCtrl() {
    if (field_0xB0 != 0) {
        fn_80049B34(field_0xB0);
    }
    if (field_0xB4 != 0) {
        fn_80049B34(field_0xB4);
    }
    if (field_0x2C != 0) {
        delete field_0x2C;
    }
    if (field_0x28 != 0) {
        delete field_0x28;
    }
    s_writing = false;
}

void TMemoryCardCtrl::Update(float dt) {
    if (field_0x28 != 0) {
        field_0x28->fn_8029B680();
        if (field_0x28->fn_8029BC20() != 0) {
            for (int i = 0; i < 100; i++) {
                field_0xD8[i] = 2;
            }
        }
    }
    switch (field_0xBC) {
    case 1:
        fn_8029986C(field_0xC0);
        break;
    case 5:
        fn_80299780(field_0xC0);
        break;
    case 2:
        fn_802994A0(field_0xC0);
        break;
    case 3:
        fn_8029937C(field_0xC0);
        break;
    case 4:
        fn_80299130(field_0xC0);
        break;
    case 6:
        fn_80299618(field_0xC0);
        break;
    case 7:
        fn_80299598(field_0xC0);
        break;
    case 8:
        fn_802990AC(field_0xC0);
        break;
    case 9:
        fn_80298F98(field_0xC0);
        break;
    }
}

bool TMemoryCardCtrl::fn_80299B4C() {
    if (field_0xBC == 0 && field_0x28->fn_8029BC18() == 0) {
        fn_80298ECC(2, 0);
        return true;
    }
    return false;
}

bool TMemoryCardCtrl::fn_80299AEC() {
    if (field_0xBC == 0 && field_0x28->fn_8029BC18() == 0) {
        fn_80298ECC(4, 0);
        return true;
    }
    return false;
}

bool TMemoryCardCtrl::fn_80299A8C() {
    if (field_0xBC == 0 && field_0x28->fn_8029BC18() == 0) {
        fn_80298ECC(1, 0);
        return true;
    }
    return false;
}

bool TMemoryCardCtrl::fn_80299A2C() {
    if (field_0xBC == 0 && field_0x28->fn_8029BC18() == 0) {
        fn_80298ECC(5, 0);
        return true;
    }
    return false;
}

bool TMemoryCardCtrl::fn_802999CC() {
    if (field_0xBC == 0 && field_0x28->fn_8029BC18() == 0) {
        fn_80298ECC(7, 0);
        return true;
    }
    return false;
}

bool TMemoryCardCtrl::fn_8029996C() {
    if (field_0xBC == 0 && field_0x28->fn_8029BC18() == 0) {
        fn_80298ECC(8, 0);
        return true;
    }
    return false;
}

int TMemoryCardCtrl::fn_80299950() const {
    if (field_0xBC == 0) {
        return field_0xC4;
    }
    return 0;
}

void TMemoryCardCtrl::fn_8029986C(int step) {
    switch (step) {
    case 0: {
        /* The save object is fetched before the counter call. */
        UnkObject_800BB74C *save = s_saveObject;
        save->field_0x0.field_0x1774 = fn_80051374();
    }
        memset(field_0xB0, 0, field_0xD4);
        fn_80298D88();
        field_0x2C->fn_8029BE98(field_0xB0);
        memcpy(field_0xB8, &s_saveObject->field_0x0, sizeof(UnkObject_801E55E0));
        fn_8029A104(field_0xB8);
        fn_8029A164(field_0xB8, 1);
        field_0x28->fn_8029BAA0(field_0x30, field_0xD4, field_0xB0, field_0x2C);
        field_0xC0 = 1;
        break;
    case 1:
        if (field_0x28->fn_8029BC18() == 0) {
            field_0xCC = field_0x28->fn_8029BC10();
            fn_80298ECC(0, 0);
        }
        break;
    }
}

void TMemoryCardCtrl::fn_80299780(int step) {
    switch (step) {
    case 0:
        if (field_0x28->fn_8029BC18() == 0) {
            field_0x28->fn_8029B868();
            field_0xC0 = 1;
        }
        break;
    case 1:
        if (field_0x28->fn_8029BC18() == 0) {
            field_0x28->fn_8029B8BC(field_0x270);
            field_0xC0 = 2;
        }
        break;
    case 2:
        if (field_0x28->fn_8029BC18() == 0) {
            if (field_0x28->fn_8029BC10() == 0) {
                field_0xC4 = field_0x28->fn_8029BC04();
            } else {
                field_0xC4 = 0;
            }
            field_0xCC = field_0x28->fn_8029BC10();
            fn_80298ECC(0, 0);
        }
        break;
    }
}

void TMemoryCardCtrl::fn_80299618(int step) {
    switch (step) {
    case 0:
        if (field_0xB4 == 0) {
            field_0x274 = field_0xB0;
        } else {
            field_0x274 = field_0xB4 + field_0xD4 * field_0xC8;
        }
        field_0x28->fn_8029B9B8(field_0x30, field_0xD4, field_0x274);
        field_0xC0 = 1;
        break;
    case 1:
        if (field_0x28->fn_8029BC18() == 0) {
            UnkObject_801E55E0 *save = (UnkObject_801E55E0 *)(field_0x274 + field_0xD0);

            switch (field_0x28->fn_8029BC10()) {
            case 0:
                fn_8029A164(save, 0);
                if (!fn_8029A078(save)) {
                    field_0xD8[field_0xC8] = 3;
                } else {
                    field_0xD8[field_0xC8] = 1;
                }
                field_0xCC = 0;
                break;
            case 9:
                field_0xD8[field_0xC8] = 0;
                field_0xCC = 0;
                break;
            default:
                field_0xD8[field_0xC8] = 3;
                field_0xCC = field_0x28->fn_8029BC10();
                break;
            }
            fn_80298ECC(0, 0);
        }
        break;
    }
}

void TMemoryCardCtrl::fn_80299598(int step) {
    switch (step) {
    case 0:
        field_0x28->fn_8029BB24();
        field_0xC0 = 1;
        break;
    case 1:
        if (field_0x28->fn_8029BC18() == 0) {
            field_0xCC = field_0x28->fn_8029BC10();
            fn_80298ECC(0, 0);
        }
        break;
    }
}

void TMemoryCardCtrl::fn_802994A0(int step) {
    switch (step) {
    case 0:
        field_0x28->fn_8029B9B8(field_0x30, field_0xD4, field_0xB0);
        field_0xC0 = 1;
        break;
    case 1:
        if (field_0x28->fn_8029BC18() == 0) {
            switch (field_0x28->fn_8029BC10()) {
            case 0: {
                UnkObject_801E55E0 *save = field_0xB8;

                fn_8029A164(save, 0);
                if (!fn_8029A078(save)) {
                    field_0xCC = 8;
                } else {
                    memcpy(&s_saveObject->field_0x0, save, sizeof(UnkObject_801E55E0));
                    field_0xCC = 0;
                }
                fn_80298ECC(0, 0);
                break;
            }
            default:
                field_0xCC = field_0x28->fn_8029BC10();
                fn_80298ECC(0, 0);
                break;
            }
        }
        break;
    }
}

void TMemoryCardCtrl::fn_8029937C(int step) {
    switch (step) {
    case 0:
        field_0x28->fn_8029B9B8(field_0x30, field_0xD4, field_0xB0);
        field_0xC0 = 1;
        break;
    case 1:
        if (field_0x28->fn_8029BC18() == 0) {
            switch (field_0x28->fn_8029BC10()) {
            case 0: {
                UnkObject_801E55E0 *save = field_0xB8;

                fn_8029A164(save, 0);
                if (!fn_8029A078(save)) {
                    field_0xCC = 8;
                } else if (save->field_0x1774 != s_saveObject->field_0x0.field_0x1774) {
                    /* The operation ends here and again below. */
                    field_0xCC = 11;
                    fn_80298ECC(0, 0);
                } else {
                    memcpy(&s_saveObject->field_0x0, save, sizeof(UnkObject_801E55E0));
                    field_0xCC = 0;
                }
                fn_80298ECC(0, 0);
                break;
            }
            default:
                field_0xCC = field_0x28->fn_8029BC10();
                fn_80298ECC(0, 0);
                break;
            }
        }
        break;
    }
}

void TMemoryCardCtrl::fn_80299130(int step) {
    /* First read the file and check that it is intact and, while field_0x27C is set, that it
     * holds the same save counter; then write. */
    if (field_0x268 == 0) {
        switch (step) {
        case 0:
            field_0x28->fn_8029B9B8(field_0x30, field_0xD4, field_0xB0);
            field_0xC0 = 1;
            break;
        case 1:
            if (field_0x28->fn_8029BC18() == 0) {
                switch (field_0x28->fn_8029BC10()) {
                case 0: {
                    UnkObject_801E55E0 *save = field_0xB8;

                    fn_8029A164(save, 0);
                    if (!fn_8029A078(save)) {
                        field_0xCC = 8;
                        fn_80298ECC(0, 0);
                    } else if (field_0x27C &&
                               save->field_0x1774 != s_saveObject->field_0x0.field_0x1774) {
                        field_0xCC = 11;
                        fn_80298ECC(0, 0);
                    } else {
                        field_0xC0 = 0;
                        field_0x268 = 1;
                    }
                    break;
                }
                default:
                    field_0xCC = field_0x28->fn_8029BC10();
                    fn_80298ECC(0, 0);
                    break;
                }
            }
            break;
        }
    }
    if (field_0x268 == 1) {
        switch (field_0xC0) {
        case 0:
            field_0x278 = s_saveObject->field_0x0.field_0x1774;
            {
                /* The save object is fetched before the counter call. */
                UnkObject_800BB74C *save = s_saveObject;
                save->field_0x0.field_0x1774 = fn_80051374();
            }
            memset(field_0xB0, 0, field_0xD4);
            fn_80298D88();
            field_0x2C->fn_8029BE98(field_0xB0);
            memcpy(field_0xB8, &s_saveObject->field_0x0, sizeof(UnkObject_801E55E0));
            fn_8029A104(field_0xB8);
            fn_8029A164(field_0xB8, 1);
            field_0x28->fn_8029B93C(field_0x30, field_0xD4, field_0xB0, field_0x2C);
            field_0xC0 = 1;
            break;
        case 1:
            if (field_0x28->fn_8029BC18() == 0) {
                switch (field_0x28->fn_8029BC10()) {
                case 0:
                    field_0xCC = 0;
                    fn_80298ECC(0, 0);
                    break;
                default:
                    s_saveObject->field_0x0.field_0x1774 = field_0x278;
                    field_0xCC = field_0x28->fn_8029BC10();
                    fn_80298ECC(0, 0);
                    break;
                }
            }
            break;
        }
    }
}

void TMemoryCardCtrl::fn_802990AC(int step) {
    switch (step) {
    case 0:
        field_0x28->fn_8029BA34(field_0x30);
        field_0xC0 = 1;
        break;
    case 1:
        if (field_0x28->fn_8029BC18() == 0) {
            field_0xCC = field_0x28->fn_8029BC10();
            fn_80298ECC(0, 0);
        }
        break;
    }
}

void TMemoryCardCtrl::fn_80298F98(int step) {
    switch (step) {
    case 0:
        field_0x28->fn_8029B9B8(field_0x30, field_0xD4, field_0xB0);
        field_0xC0 = 1;
        break;
    case 1:
        if (field_0x28->fn_8029BC18() == 0) {
            switch (field_0x28->fn_8029BC10()) {
            case 0: {
                UnkObject_801E55E0 *save = field_0xB8;

                fn_8029A164(save, 0);
                if (!fn_8029A078(save)) {
                    field_0xCC = 8;
                } else if (field_0x27C &&
                           save->field_0x1774 != s_saveObject->field_0x0.field_0x1774) {
                    field_0xCC = 11;
                } else {
                    field_0xCC = 0;
                }
                fn_80298ECC(0, 0);
                break;
            }
            default:
                field_0xCC = field_0x28->fn_8029BC10();
                fn_80298ECC(0, 0);
                break;
            }
        }
        break;
    }
}

void TMemoryCardCtrl::fn_80298ECC(int operation, int slot) {
    field_0xBC = operation;
    field_0xC0 = 0;
    field_0x268 = 0;
    s_writing = false;
    switch (operation) {
    case 1:
        s_writing = true;
        field_0xC8 = 0;
        break;
    case 4:
        s_writing = true;
        field_0xC8 = 0;
        break;
    case 2:
    case 3:
    case 8:
    case 9:
        field_0xC8 = 0;
        break;
    case 5:
        field_0xC4 = 0;
        field_0xC8 = 0;
        for (int i = 0; i < 100; i++) {
            field_0xD8[i] = 2;
        }
        break;
    case 6:
        field_0xC8 = slot;
        break;
    case 7:
        s_writing = true;
        field_0xC8 = 0;
        break;
    }
    sprintf(field_0x30, "%s", field_0x26C);
}

int TMemoryCardCtrl::fn_80298EBC() const {
    return field_0xBC != 0 ? 1 : 0;
}

int TMemoryCardCtrl::fn_80298EB4() const {
    return field_0xCC;
}

bool TMemoryCardCtrl::fn_80298E88() const {
    return field_0x28->fn_8029BBDC(field_0xD4);
}

void TMemoryCardCtrl::fn_80298E80(bool flag) {
    field_0x27C = flag;
}

int TMemoryCardCtrl::fn_80298E5C() const {
    return field_0x28->fn_8029BC20();
}

void TMemoryCardCtrl::fn_80298D88() {
    char comment[0x40];
    char title[0x40];

    if (field_0x2C != 0) {
        delete field_0x2C;
    }
    /* Language 0 is Japanese. */
    if (lbl_8057D6A0.field_0x40 == 0) {
        sprintf(title, "シャドウ・ザ・ヘッジホッグ");
        sprintf(comment, "ゲームデータ");
    } else {
        sprintf(title, "SHADOW THE HEDGEHOG");
        sprintf(comment, "GAME DATA");
    }
    field_0x2C =
        UnkCardImage_8029C00C::fn_8029C16C(s_banner, 0, s_icons[0], 0, 1, 0, 1, title, comment);
}
