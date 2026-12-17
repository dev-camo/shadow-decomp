#include "Game/UnkMemoryCard_8029BCC8.h"

#include "Game/UnkCardImage_8029C00C.h"

#include <cstring>

UnkCardImage_8029C00C *UnkCardImage_8029C00C::fn_8029C16C(void *banner, void *bannerPalette,
                                                          void *icons, void *iconPalette,
                                                          int iconCount, int iconAnim,
                                                          int iconSpeed, const char *title,
                                                          const char *comment) {
    return new UnkCardImage_8029C00C(banner, bannerPalette, icons, iconPalette, iconCount, iconAnim,
                                     iconSpeed, title, comment);
}

UnkCardImage_8029C00C::UnkCardImage_8029C00C(void *banner, void *bannerPalette, void *icons,
                                             void *iconPalette, int iconCount, int iconAnim,
                                             int iconSpeed, const char *title,
                                             const char *comment) {
    char *text;

    field_0x8 = banner;
    field_0xC = bannerPalette;
    field_0x10 = icons;
    field_0x14 = iconPalette;
    field_0x24 = iconCount;
    field_0x28 = iconAnim;
    field_0x2C = iconSpeed;
    field_0x4 = new char[64];
    memset(field_0x4, 0, 64);
    text = field_0x4;
    strncpy(text, title, 32);
    strncpy(text + 32, comment, 32);
    field_0x18 = 0;
    field_0x0 = 64;
    field_0x1C = field_0x0;
    if (field_0x8 != NULL) {
        if (field_0xC == NULL) {
            field_0x0 += 0x1800;
        } else {
            field_0x0 += 0xC00 + 0x200;
        }
    }
    field_0x20 = field_0x0;
    if (field_0x24 <= 0 || field_0x10 == NULL) {
        field_0x24 = 1;
        field_0x10 = NULL;
        field_0x14 = NULL;
    }
    if (field_0x24 > 8) {
        field_0x24 = 8;
    }
    if (field_0x14 == NULL) {
        field_0x0 += field_0x24 * 0x800;
    } else {
        //! @bug The C8 icon size uses the iconCount argument, not the clamped count.
        field_0x0 += iconCount * 0x400 + 0x200;
    }
}

UnkCardImage_8029C00C::~UnkCardImage_8029C00C() {
    if (field_0x4 != NULL) {
        delete[] field_0x4;
    }
}

u32 UnkCardImage_8029C00C::fn_8029BFB0() {
    return field_0x0;
}

u32 UnkCardImage_8029C00C::fn_8029BE98(void *buffer) {
    u8 *dst = (u8 *)buffer;

    memcpy(dst, field_0x4, 64);
    dst += 64;
    if (field_0x8 != NULL) {
        if (field_0xC == NULL) {
            memcpy(dst, field_0x8, 0x1800);
            dst += 0x1800;
        } else {
            memcpy(dst, field_0x8, 0xC00);
            memcpy(dst + 0xC00, field_0xC, 0x200);
            dst += 0xC00 + 0x200;
        }
    }
    if (field_0x10 == NULL) {
        /* One 32x32 RGB5A3 icon of descending colour values. */
        u16 *pixel = (u16 *)dst;
        u16 color = 0xFFFF;
        int y;
        int x;

        for (y = 0; y < 32; y++) {
            for (x = 0; x < 32; x++) {
                *pixel++ = color--;
            }
        }
    } else if (field_0x14 == NULL) {
        memcpy(dst, field_0x10, field_0x24 * 0x800);
    } else {
        memcpy(dst, field_0x10, field_0x24 * 0x400);
        //! @bug The palette is copied to dst + 1, over the icon data, instead of after it.
        memcpy(dst + 1, field_0x14, field_0x24 * 0x200);
    }
    return field_0x0;
}

int UnkCardImage_8029C00C::fn_8029BE70() {
    if (field_0x8 == NULL) {
        return CARD_STAT_BANNER_NONE;
    }
    return field_0xC == NULL ? CARD_STAT_BANNER_RGB5A3 : CARD_STAT_BANNER_C8;
}

int UnkCardImage_8029C00C::fn_8029BE5C() {
    return field_0x14 == NULL ? CARD_STAT_ICON_RGB5A3 : CARD_STAT_ICON_C8;
}

int UnkCardImage_8029C00C::fn_8029BE2C() {
    switch (field_0x2C) {
    default:
        return CARD_STAT_SPEED_SLOW;
    case 1:
        return CARD_STAT_SPEED_MIDDLE;
    case 0:
        return CARD_STAT_SPEED_FAST;
    }
}

int UnkCardImage_8029C00C::fn_8029BE10() {
    switch (field_0x28) {
    default:
        return CARD_STAT_ANIM_LOOP;
    case 1:
        return CARD_STAT_ANIM_BOUNCE;
    }
}

UnkMemoryCard_8029BCC8 *UnkMemoryCard_8029BCC8::fn_8029BDB4(int channel) {
    if (channel < 0 || channel >= 2) {
        return NULL;
    }
    return new UnkMemoryCard_8029BCC8(channel);
}

UnkMemoryCard_8029BCC8::UnkMemoryCard_8029BCC8(int channel) {
    field_0x0 = new UnkMemoryCardFile_8029BCC8;
#ifndef SHADOW_MATCHING
    /* The listing compares the status codes even when the first slot it reads is empty and
     * CARDGetStatus has written nothing yet (see fn_8029A278). */
    memset(&field_0x0->stat, 0, sizeof(field_0x0->stat));
#endif
    if (channel < 0) {
        channel = 0;
    } else if (channel >= 2) {
        channel = 1;
    }
    this->channel = channel;
    field_0x8 = 0;
    field_0xC = 0;
    field_0x10 = 0;
    field_0x14 = 0;
    field_0x18 = 0;
    field_0x1C = 3;
    field_0x20 = 0;
    field_0x24 = 0;
    field_0x28 = NULL;
    field_0x2C = NULL;
    field_0x30 = 0;
    field_0x34 = 0;
}

UnkMemoryCard_8029BCC8::~UnkMemoryCard_8029BCC8() {
    if (field_0x20 & 1) {
        CARDUnmount(channel);
    }
    if (field_0x20 & 2) {
        CARDClose(&field_0x0->fileInfo);
    }
    field_0x20 = 0;
    if (field_0x0 != NULL) {
        delete field_0x0;
    }
}

int UnkMemoryCard_8029BCC8::fn_8029BC20() {
    return field_0x8;
}

int UnkMemoryCard_8029BCC8::fn_8029BC18() {
    return field_0x14;
}

int UnkMemoryCard_8029BCC8::fn_8029BC10() {
    return field_0x1C;
}

int UnkMemoryCard_8029BCC8::fn_8029BC04() {
    return field_0x0->field_0xAC;
}

bool UnkMemoryCard_8029BCC8::fn_8029BBDC(int size) {
    bool enough = false;

    if (field_0x30 >= size && field_0x34 > 0) {
        enough = true;
    }
    return enough;
}

bool UnkMemoryCard_8029BCC8::fn_8029BB78(int kind) {
    if (field_0x14 == 0 && fn_8029B798(3)) {
        field_0x14 = 1;
        field_0x18 = kind;
        field_0x1C = 1;
        return true;
    }
    return false;
}

bool UnkMemoryCard_8029BCC8::fn_8029BB24() {
    if (fn_8029BB78(1)) {
        field_0x10 = 1;
        field_0xC = 3;
        return true;
    }
    return false;
}

bool UnkMemoryCard_8029BCC8::fn_8029BAA0(const char *name, u32 size, void *buffer,
                                         UnkCardImage_8029C00C *image) {
    if (fn_8029BB78(2)) {
        strncpy(field_0x0->fileName, name, CARD_FILENAME_MAX);
        field_0x24 = size;
        field_0x28 = buffer;
        field_0x2C = image;
        field_0x10 = 1;
        field_0xC = 3;
        return true;
    }
    return false;
}

bool UnkMemoryCard_8029BCC8::fn_8029BA34(const char *name) {
    if (fn_8029BB78(3)) {
        strncpy(field_0x0->fileName, name, CARD_FILENAME_MAX);
        field_0x10 = 1;
        field_0xC = 3;
        return true;
    }
    return false;
}

bool UnkMemoryCard_8029BCC8::fn_8029B9B8(const char *name, u32 size, void *buffer) {
    if (fn_8029BB78(4)) {
        strncpy(field_0x0->fileName, name, CARD_FILENAME_MAX);
        field_0x24 = size;
        field_0x28 = buffer;
        field_0x10 = 1;
        field_0xC = 3;
        return true;
    }
    return false;
}

bool UnkMemoryCard_8029BCC8::fn_8029B93C(const char *name, u32 size, void *buffer,
                                         UnkCardImage_8029C00C *image) {
    if (fn_8029BB78(5)) {
        strncpy(field_0x0->fileName, name, CARD_FILENAME_MAX);
        field_0x24 = size;
        field_0x28 = buffer;
        field_0x10 = 1;
        field_0xC = 3;
        return true;
    }
    return false;
}

bool UnkMemoryCard_8029BCC8::fn_8029B8BC(const char *name) {
    if (fn_8029BB78(7)) {
        strncpy(field_0x0->fileName, name, CARD_FILENAME_MAX);
        field_0x0->field_0xAC = 0;
        field_0x0->field_0xB0 = 0;
        field_0x10 = 1;
        field_0xC = 3;
        return true;
    }
    return false;
}

bool UnkMemoryCard_8029BCC8::fn_8029B868() {
    if (fn_8029BB78(6)) {
        field_0x10 = 1;
        field_0xC = 3;
        return true;
    }
    return false;
}

bool UnkMemoryCard_8029BCC8::fn_8029B798(int state) {
    bool started = true;

    switch (state) {
    case 0:
    case 1:
    case 2:
        break;
    case 3:
        started = fn_8029B15C();
        break;
    case 4:
        started = fn_8029B020();
        break;
    case 5:
        started = fn_8029AE7C();
        break;
    case 6:
        started = fn_8029AD00();
        break;
    case 7:
        started = fn_8029AB6C();
        break;
    case 8:
        started = fn_8029AA70();
        break;
    case 9:
        started = fn_8029A920();
        break;
    case 10:
        started = fn_8029A824();
        break;
    case 11:
        started = fn_8029A728();
        break;
    case 12:
        started = fn_8029A578();
        break;
    case 13:
        started = fn_8029A468();
        break;
    case 14:
        started = fn_8029A39C();
        break;
    }
    return started;
}

void UnkMemoryCard_8029BCC8::fn_8029B6E8(int state) {
    switch (state) {
    case 0:
        fn_8029B320();
        break;
    case 1:
        fn_8029B278();
        break;
    case 2:
        fn_8029B1D0();
        break;
    case 3:
        fn_8029B088();
        break;
    case 4:
        fn_8029AF10();
        break;
    case 5:
        fn_8029AD94();
        break;
    case 6:
        fn_8029ABD4();
        break;
    case 7:
        fn_8029AAE8();
        break;
    case 8:
        fn_8029A990();
        break;
    case 9:
        fn_8029A89C();
        break;
    case 10:
        fn_8029A7A0();
        break;
    case 11:
        fn_8029A5C0();
        break;
    case 12:
        fn_8029A4DC();
        break;
    case 13:
        fn_8029A3E4();
        break;
    case 14:
        fn_8029A278();
        break;
    }
}

int UnkMemoryCard_8029BCC8::fn_8029B680() {
    if (field_0x10 == 0) {
        if (fn_8029B798(field_0xC)) {
            field_0x10 = 1;
            fn_8029B6E8(field_0xC);
        }
    } else {
        fn_8029B6E8(field_0xC);
    }
    return field_0x14;
}

void UnkMemoryCard_8029BCC8::fn_8029B62C(int state) {
    if (fn_8029B798(state)) {
        field_0x10 = 1;
        field_0xC = state;
    } else {
        field_0x10 = 0;
        field_0xC = state;
    }
}

void UnkMemoryCard_8029BCC8::fn_8029B5B4() {
    field_0x14 = 0;
    field_0x18 = 0;
    field_0x1C = 0;
    if (field_0x20 & 1) {
        CARDUnmount(channel);
    }
    if (field_0x20 & 2) {
        CARDClose(&field_0x0->fileInfo);
    }
    field_0x20 = 0;
    fn_8029B62C(1);
}

void UnkMemoryCard_8029BCC8::fn_8029B540() {
    field_0x14 = 0;
    field_0x18 = 0;
    if (field_0x20 & 1) {
        CARDUnmount(channel);
    }
    if (field_0x20 & 2) {
        CARDClose(&field_0x0->fileInfo);
    }
    field_0x20 = 0;
    fn_8029B62C(2);
}

void UnkMemoryCard_8029BCC8::fn_8029B498(s32 result) {
    int status;

    switch (result) {
    case CARD_RESULT_NOPERM:
    case CARD_RESULT_FATAL_ERROR:
        status = 2;
        break;
    case CARD_RESULT_WRONGDEVICE:
        status = 4;
        break;
    case CARD_RESULT_NOCARD:
        status = 3;
        break;
    case CARD_RESULT_IOERROR:
    case CARD_RESULT_BROKEN:
        status = 5;
        break;
    case CARD_RESULT_ENCODING:
        status = 12;
        break;
    case CARD_RESULT_NOFILE:
        status = 9;
        break;
    default:
        status = 2;
        break;
    }
    field_0x1C = status;
    fn_8029B540();
}

bool UnkMemoryCard_8029BCC8::fn_8029B3E0() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;
    int state;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    switch (probe) {
    default:
    case CARD_RESULT_FATAL_ERROR:
        state = 2;
        break;
    case CARD_RESULT_BUSY:
    case CARD_RESULT_NOCARD:
        state = 3;
        break;
    case CARD_RESULT_WRONGDEVICE:
        state = 4;
        break;
    case CARD_RESULT_READY:
        state = 0;
        break;
    }
    field_0x8 = state;
    if (probe != CARD_RESULT_READY) {
        field_0x1C = field_0x8;
        fn_8029B540();
        return true;
    }
    return false;
}

void UnkMemoryCard_8029BCC8::fn_8029B320() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;
    int state;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    switch (probe) {
    default:
    case CARD_RESULT_FATAL_ERROR:
        state = 2;
        break;
    case CARD_RESULT_BUSY:
    case CARD_RESULT_NOCARD:
        state = 3;
        break;
    case CARD_RESULT_WRONGDEVICE:
        state = 4;
        break;
    case CARD_RESULT_READY:
        state = 0;
        break;
    }
    field_0x8 = state;
    if (probe == CARD_RESULT_READY) {
        fn_8029B62C(1);
    } else if (probe == CARD_RESULT_BUSY) {
        fn_8029B62C(2);
    }
}

void UnkMemoryCard_8029BCC8::fn_8029B278() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;
    int state;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    switch (probe) {
    default:
    case CARD_RESULT_FATAL_ERROR:
        state = 2;
        break;
    case CARD_RESULT_BUSY:
    case CARD_RESULT_NOCARD:
        state = 3;
        break;
    case CARD_RESULT_WRONGDEVICE:
        state = 4;
        break;
    case CARD_RESULT_READY:
        state = 0;
        break;
    }
    field_0x8 = state;
    if (probe != CARD_RESULT_READY) {
        fn_8029B62C(2);
    }
}

void UnkMemoryCard_8029BCC8::fn_8029B1D0() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;
    int state;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    switch (probe) {
    default:
    case CARD_RESULT_FATAL_ERROR:
        state = 2;
        break;
    case CARD_RESULT_BUSY:
    case CARD_RESULT_NOCARD:
        state = 3;
        break;
    case CARD_RESULT_WRONGDEVICE:
        state = 4;
        break;
    case CARD_RESULT_READY:
        state = 0;
        break;
    }
    field_0x8 = state;
    if (probe == CARD_RESULT_READY) {
        fn_8029B62C(1);
    }
}

bool UnkMemoryCard_8029BCC8::fn_8029B15C() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    if (probe != CARD_RESULT_READY) {
        return false;
    }
    return CARDMountAsync(channel, field_0x0->workArea, NULL, NULL) != CARD_RESULT_BUSY;
}

void UnkMemoryCard_8029BCC8::fn_8029B088() {
    s32 result;

    if (fn_8029B3E0()) {
        return;
    }
    result = CARDGetResultCode(channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    switch (result) {
    case CARD_RESULT_READY:
    case CARD_RESULT_BROKEN:
    case CARD_RESULT_ENCODING:
        field_0x20 |= 1;
        break;
    default:
        field_0x20 &= ~1;
        break;
    }
    if (result == CARD_RESULT_READY || result == CARD_RESULT_BROKEN) {
        fn_8029B62C(4);
    } else if (field_0x18 == 1 && result == CARD_RESULT_ENCODING) {
        fn_8029B62C(7);
    } else {
        fn_8029B498(result);
    }
}

bool UnkMemoryCard_8029BCC8::fn_8029B020() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    if (probe != CARD_RESULT_READY) {
        return false;
    }
    return CARDCheckAsync(channel, NULL) != CARD_RESULT_BUSY;
}

void UnkMemoryCard_8029BCC8::fn_8029AF10() {
    s32 result;

    if (fn_8029B3E0()) {
        return;
    }
    result = CARDGetResultCode(channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        switch (field_0x18) {
        case 0:
            field_0x1C = 2;
            fn_8029B540();
            break;
        case 1:
            fn_8029B62C(7);
            break;
        case 6:
            fn_8029B62C(12);
            break;
        case 4:
        case 5:
            fn_8029B62C(5);
            break;
        case 2:
            fn_8029B62C(8);
            break;
        case 3:
            fn_8029B62C(9);
            break;
        case 7:
            fn_8029B62C(14);
            break;
        }
#if defined(VERSION_GUPE8P)
    } else {
        /* USA treats every check error as a broken card. */
        if (field_0x18 == 1) {
            fn_8029B62C(7);
        } else {
            field_0x1C = 6;
            fn_8029B540();
        }
    }
#else
    } else if (result == CARD_RESULT_BROKEN) {
        if (field_0x18 == 1) {
            fn_8029B62C(7);
        } else {
            field_0x1C = 6;
            fn_8029B540();
        }
    } else {
        fn_8029B498(result);
    }
#endif
}

bool UnkMemoryCard_8029BCC8::fn_8029AE7C() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;
    s32 result;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    if (probe != CARD_RESULT_READY) {
        return false;
    }
    result = CARDOpen(channel, field_0x0->fileName, &field_0x0->fileInfo);
    if (result == CARD_RESULT_READY) {
        field_0x20 |= 2;
    } else {
        field_0x20 &= ~2;
    }
    return result != CARD_RESULT_BUSY;
}

void UnkMemoryCard_8029BCC8::fn_8029AD94() {
    s32 result;

    if (fn_8029B3E0()) {
        return;
    }
    if (field_0x20 & 2) {
        result = CARDGetResultCode(channel);
    } else {
        result = CARDOpen(channel, field_0x0->fileName, &field_0x0->fileInfo);
    }
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        field_0x20 |= 2;
        field_0x0->fileNo = CARDGetFileNo(&field_0x0->fileInfo);
        /* Only the read and write requests (kinds 4 and 5) go on from an open file. Kind 2 falls
         * to the default; the original lists 0, 1, 3 and 6 with it. */
        switch (field_0x18) {
        default:
        case 0:
        case 1:
        case 3:
        case 6:
            field_0x1C = 2;
            fn_8029B540();
            break;
        case 4:
        case 5:
            fn_8029B62C(6);
            break;
        }
    } else {
        fn_8029B498(result);
    }
}

bool UnkMemoryCard_8029BCC8::fn_8029AD00() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;
    s32 result;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    if (probe != CARD_RESULT_READY) {
        return false;
    }
    result = CARDGetStatus(channel, field_0x0->fileNo, &field_0x0->stat);
    if (result == CARD_RESULT_READY) {
        field_0x20 |= 4;
    } else {
        field_0x20 &= ~4;
    }
    return result != CARD_RESULT_BUSY;
}

void UnkMemoryCard_8029BCC8::fn_8029ABD4() {
    s32 result;

    if (fn_8029B3E0()) {
        return;
    }
    if (field_0x20 & 4) {
        result = CARDGetResultCode(channel);
    } else {
        result = CARDGetStatus(channel, field_0x0->fileNo, &field_0x0->stat);
    }
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        field_0x20 |= 4;
        switch (field_0x18) {
        default:
        case 3:
        case 6:
            field_0x1C = 2;
            fn_8029B540();
            break;
        case 2:
            fn_8029B62C(11);
            break;
        case 4:
        case 5:
            if (field_0x0->stat.iconAddr == 0xFFFFFFFF) {
                field_0x1C = 8;
                fn_8029B540();
            } else if (field_0x18 == 4) {
                fn_8029B62C(10);
            } else {
                fn_8029B62C(11);
            }
            break;
        }
    } else {
        fn_8029B498(result);
    }
}

bool UnkMemoryCard_8029BCC8::fn_8029AB6C() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    if (probe != CARD_RESULT_READY) {
        return false;
    }
    return CARDFormatAsync(channel, NULL) != CARD_RESULT_BUSY;
}

void UnkMemoryCard_8029BCC8::fn_8029AAE8() {
    s32 result;

    if (fn_8029B3E0()) {
        return;
    }
    result = CARDGetResultCode(channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        if (field_0x18 == 1) {
            fn_8029B5B4();
        } else {
            field_0x1C = 2;
            fn_8029B540();
        }
    } else {
        fn_8029B498(result);
    }
}

bool UnkMemoryCard_8029BCC8::fn_8029AA70() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;
    UnkMemoryCardFile_8029BCC8 *file;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    if (probe != CARD_RESULT_READY) {
        return false;
    }
    file = field_0x0;
    return CARDCreateAsync(channel, file->fileName, field_0x24, &file->fileInfo, NULL) !=
           CARD_RESULT_BUSY;
}

void UnkMemoryCard_8029BCC8::fn_8029A990() {
    s32 result;

    if (fn_8029B3E0()) {
        return;
    }
    result = CARDGetResultCode(channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        fn_8029B62C(6);
        field_0x20 |= 2;
        field_0x0->fileNo = CARDGetFileNo(&field_0x0->fileInfo);
        return;
    }
    switch (result) {
    case CARD_RESULT_EXIST:
        field_0x1C = 10;
        fn_8029B540();
        break;
    case CARD_RESULT_NOENT:
    case CARD_RESULT_INSSPACE:
        field_0x1C = 7;
        fn_8029B540();
        break;
    case CARD_RESULT_NAMETOOLONG:
        field_0x1C = 2;
        fn_8029B540();
        break;
    default:
        fn_8029B498(result);
        break;
    }
}

bool UnkMemoryCard_8029BCC8::fn_8029A920() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    if (probe != CARD_RESULT_READY) {
        return false;
    }
    return CARDDeleteAsync(channel, field_0x0->fileName, NULL) != CARD_RESULT_BUSY;
}

void UnkMemoryCard_8029BCC8::fn_8029A89C() {
    s32 result;

    if (fn_8029B3E0()) {
        return;
    }
    result = CARDGetResultCode(channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        if (field_0x18 == 3) {
            fn_8029B5B4();
        } else {
            field_0x1C = 2;
            fn_8029B540();
        }
    } else {
        fn_8029B498(result);
    }
}

bool UnkMemoryCard_8029BCC8::fn_8029A824() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    if (probe != CARD_RESULT_READY) {
        return false;
    }
    return CARDReadAsync(&field_0x0->fileInfo, field_0x28, field_0x24, 0, NULL) != CARD_RESULT_BUSY;
}

void UnkMemoryCard_8029BCC8::fn_8029A7A0() {
    s32 result;

    if (fn_8029B3E0()) {
        return;
    }
    result = CARDGetResultCode(channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        if (field_0x18 == 4) {
            fn_8029B5B4();
        } else {
            field_0x1C = 2;
            fn_8029B540();
        }
    } else {
        fn_8029B498(result);
    }
}

bool UnkMemoryCard_8029BCC8::fn_8029A728() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    if (probe != CARD_RESULT_READY) {
        return false;
    }
    return CARDWriteAsync(&field_0x0->fileInfo, field_0x28, field_0x24, 0, NULL) !=
           CARD_RESULT_BUSY;
}

void UnkMemoryCard_8029BCC8::fn_8029A5C0() {
    s32 result;

    if (fn_8029B3E0()) {
        return;
    }
    result = CARDGetResultCode(channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        if (field_0x18 == 2) {
            CARDStat *stat = &field_0x0->stat;
            int iconSpeed;
            int i;

            CARDSetCommentAddress(stat, field_0x2C->field_0x18);
            CARDSetBannerFormat(stat, field_0x2C->fn_8029BE70());
            CARDSetIconAddress(stat, field_0x2C->field_0x1C);
            iconSpeed = field_0x2C->fn_8029BE2C();
            for (i = 0; i < field_0x2C->field_0x24; i++) {
                CARDSetIconFormat(stat, i, field_0x2C->fn_8029BE5C());
                CARDSetIconSpeed(stat, i, iconSpeed);
            }
            CARDSetIconSpeed(stat, field_0x2C->field_0x24, CARD_STAT_SPEED_END);
            CARDSetIconAnim(stat, field_0x2C->fn_8029BE10());
            fn_8029B62C(13);
        } else if (field_0x18 == 5) {
            fn_8029B5B4();
        } else {
            field_0x1C = 2;
            fn_8029B540();
        }
    } else {
        fn_8029B498(result);
    }
}

bool UnkMemoryCard_8029BCC8::fn_8029A578() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    return probe == CARD_RESULT_READY;
}

void UnkMemoryCard_8029BCC8::fn_8029A4DC() {
    s32 bytesNotUsed;
    s32 filesNotUsed;
    s32 result;

    if (fn_8029B3E0()) {
        return;
    }
    result = CARDFreeBlocks(channel, &bytesNotUsed, &filesNotUsed);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        field_0x30 = bytesNotUsed;
        field_0x34 = filesNotUsed;
        if (field_0x18 == 6) {
            fn_8029B5B4();
        } else {
            field_0x1C = 2;
            fn_8029B540();
        }
    } else {
        fn_8029B498(result);
    }
}

bool UnkMemoryCard_8029BCC8::fn_8029A468() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;
    UnkMemoryCardFile_8029BCC8 *file;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    if (probe != CARD_RESULT_READY) {
        return false;
    }
    file = field_0x0;
    return CARDSetStatusAsync(channel, file->fileNo, &file->stat, NULL) != CARD_RESULT_BUSY;
}

void UnkMemoryCard_8029BCC8::fn_8029A3E4() {
    s32 result;

    if (fn_8029B3E0()) {
        return;
    }
    result = CARDGetResultCode(channel);
    if (result == CARD_RESULT_BUSY) {
        return;
    }
    if (result == CARD_RESULT_READY) {
        if (field_0x18 == 2) {
            fn_8029B5B4();
        } else {
            field_0x1C = 2;
            fn_8029B540();
        }
    } else {
        fn_8029B498(result);
    }
}

bool UnkMemoryCard_8029BCC8::fn_8029A39C() {
    s32 probe;
    s32 sectorSize;
    s32 memSize;

    do {
        probe = CARDProbeEx(channel, &memSize, &sectorSize);
    } while (probe == CARD_RESULT_BUSY);
    return probe == CARD_RESULT_READY;
}

#ifndef SHADOW_MATCHING
/* Whether a card file name contains part. Both are 32-byte fields that need not end in a
 * terminator, so they are searched as terminated copies. */
static bool CardNameContains(const char *name, const char *part) {
    char terminatedName[CARD_FILENAME_MAX + 1];
    char terminatedPart[CARD_FILENAME_MAX + 1];

    memcpy(terminatedName, name, CARD_FILENAME_MAX);
    terminatedName[CARD_FILENAME_MAX] = '\0';
    memcpy(terminatedPart, part, CARD_FILENAME_MAX);
    terminatedPart[CARD_FILENAME_MAX] = '\0';
    return strstr(terminatedName, terminatedPart) != NULL;
}
#endif

void UnkMemoryCard_8029BCC8::fn_8029A278() {
    if (fn_8029B3E0()) {
        return;
    }
    while (field_0x0->field_0xB0 != CARD_MAX_FILE) {
        UnkMemoryCardFile_8029BCC8 *file = field_0x0;
        s32 result = CARDGetStatus(channel, file->field_0xB0, &file->stat);

        if (result == CARD_RESULT_BUSY) {
            return;
        }
        //! @bug An empty slot gives CARD_RESULT_NOFILE without writing stat, so the codes below
        //! are compared with whatever stat held before: unset memory for a first empty slot.
        if (result != CARD_RESULT_NOPERM &&
            memcmp(field_0x0->company, field_0x0->stat.company, sizeof(field_0x0->company)) == 0 &&
            memcmp(field_0x0->gameName, field_0x0->stat.gameName, sizeof(field_0x0->gameName)) ==
                0) {
            switch (result) {
            case CARD_RESULT_READY:
#ifdef SHADOW_MATCHING
                //! @bug Both names are 32-byte fields without a guaranteed terminator, so
                //! strstr can read past them.
                if (strstr(field_0x0->stat.fileName, field_0x0->fileName) != NULL) {
                    field_0x0->field_0xAC++;
                }
#else
                if (CardNameContains(field_0x0->stat.fileName, field_0x0->fileName)) {
                    field_0x0->field_0xAC++;
                }
#endif
                break;
            case CARD_RESULT_NOFILE:
                break;
            default:
                field_0x0->field_0xAC = 0;
                fn_8029B498(result);
                return;
            }
        }
        field_0x0->field_0xB0++;
    }
    if (field_0x0->field_0xB0 == CARD_MAX_FILE) {
        fn_8029B5B4();
    }
}

void UnkMemoryCard_8029BCC8::fn_8029A228(const char *company, const char *game) {
    memcpy(field_0x0->company, company, sizeof(field_0x0->company));
    memcpy(field_0x0->gameName, game, sizeof(field_0x0->gameName));
}
