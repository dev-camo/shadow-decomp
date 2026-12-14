/* RenderWare Dolphin/GameCube platform skeleton (original filename "gcn.c" from OSPanic at
 * USA (GUPE8P) 0x80050F08; USA .text 0x80050EBC..0x80051528). */
#include <dolphin/dvd.h>
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <dolphin/types.h>
#include <dolphin/vi.h>

#include "Game/UnkAppGlobal_80575CF0.h"
#include "Game/fn_80050BA0.h"
#include "Game/fn_80051850.h"
#include "Game/fn_8032BAF8.h"
#include "Game/gcn.h"
#include "rw/rtcharset.h"
#include "rw/rtfsyst.h"
#include "rw/rtgcnfs.h"
#include "rw/rwcore.h"
#include "layout_check.h"

/* Partial view of the GameCube display/open parameters struct at USA (GUPE8P) 0x80573CC0
 * (0x20 bytes; renderMode name inferred from fn_80050F3C). */
typedef struct UnkGcnDisplayParams_80573CC0 {
    /* 0x00 */ GXRenderModeObj *renderMode;
    /* 0x04 */ u32 field_0x04;
    /* 0x08 */ u32 field_0x08;
    /* 0x0C */ u8 field_0x0C[0x14];
} UnkGcnDisplayParams_80573CC0;
CHECK_SIZEOF(UnkGcnDisplayParams_80573CC0, 0x20);

extern void fn_8032BD7C(RwInt32 error, void *data);
extern void fn_8032BDEC(void);
extern void fn_8032CCFC(void);

static UnkGcnDisplayParams_80573CC0 lbl_80573CC0;
static u8 lbl_80573CE0[0x2000];

int fn_80050EBC(int command, void *payload) {
    switch (command) {
    case 0x1E:
        if (!fn_80050BA0((RwMemoryFunctions *)payload)) {
            return 0;
        }
        break;
    default:
        break;
    }
    return 2;
}

int fn_80050F00(int arg) {
    (void)arg;
    return 1;
}

void fn_80050F08(void) {
    OSPanic("gcn.c", 0x318, "The End.");
}

int fn_80050F3C(void) {
    GXSetMisc(GX_MT_XF_FLUSH, 8);
    OSInit();
    DVDInit();
    VIInit();

    switch (VIGetTvFormat()) {
    case VI_NTSC:
        lbl_80573CC0.renderMode = &GXNtsc480IntDf;
        break;
    case VI_PAL:
        lbl_80573CC0.renderMode = &GXPal528IntDf;
        break;
    case VI_MPAL:
        lbl_80573CC0.renderMode = &GXMpal480IntDf;
        break;
    default:
        break;
    }
    return 1;
}

int main(int argc, char **argv) {
    int i;
    RwVideoMode videoMode;
    RwRect rect;

    DVDSetAutoFatalMessaging(TRUE);

    lbl_80573CC0.field_0x04 = 0;
    lbl_80573CC0.field_0x08 = 0x40000;

    if (!fn_80051850(0x10, 0)) {
        return 0;
    }

    for (i = 1; i < argc; i++) {
        fn_80051850(0x1C, argv[i]);
    }

    if (!fn_80051850(0x0D, &lbl_80573CC0)) {
        fn_80051850(0x11, 0);
        return 0;
    }

    for (i = 1; i < argc; i++) {
        fn_80051850(0x01, argv[i]);
    }

    fn_80485DE4(&videoMode, fn_80485E70());

    lbl_80575CF0.field_0x04 = videoMode.width;
    lbl_80575CF0.field_0x08 = videoMode.height;

    rect.x = 0;
    rect.y = 0;
    rect.w = lbl_80575CF0.field_0x04;
    rect.h = lbl_80575CF0.field_0x08;

    fn_80051850(0x00, &rect);

    while (!lbl_80575CF0.quit) {
        fn_80051850(0x12, 0);
        fn_8032BDEC();
    }

    fn_80051850(0x0E, 0);
    fn_80051850(0x11, 0);

    return 0;
}

int fn_80051144(void) {
    return 1;
}

/* Residual (NonMatching, 6 of 35 words): the argument setup order before fn_8047B40C differs.
 * The original builds the cache address through r3 (lis r3; addi r4, r3) and sets r6/r7
 * ("dvd:", "dvd") before li r3, 4 and li r5, 0x800; ours loads r3 = 4 second and builds the
 * cache address in r4. */
int fn_8005114C(void) {
    RtFileSystem *fs = fn_8047B40C(4, lbl_80573CE0, 0x800, "dvd:", "dvd");
    if (fs != 0) {
        fn_8032CCFC();
        fs->errorCallBack = fn_8032BD7C;
        if (!fn_80479BAC(fs)) {
            return 0;
        }
        fn_8047A168(fs);
    } else {
        return 0;
    }
    fn_8032BAF8();
    return 1;
}

void fn_800511D8(char *path) {
    if (path != 0) {
        fn_80480530()->rwfree(path);
    }
}

/* Residual (NonMatching, 18 of 68 words): MWCC allocates r29..r31 (0x20 frame) for path/len/dst
 * instead of coalescing len and dst into r30 with path in r31 (0x10 frame). */
char *fn_80051218(const char *path) {
    size_t len = rwstrlen(path) + 1;
    char *dst = (char *)fn_80480530()->rwmalloc(len, 0);
    if (dst != 0) {
        char *p;
        if (path[0] == '.') {
            path++;
        }
        if (path[0] == '/') {
            path++;
        }
        if (path[0] == '\\') {
            path++;
        }
        if (path[0] == ':') {
            path++;
        }
        rwstrcpy(dst, path);
        while ((p = rwstrchr(dst, '\\')) != 0) {
            *p = '/';
        }
        while ((p = rwstrchr(dst, ':')) != 0) {
            *p = '/';
        }
    }
    return dst;
}

s64 fn_80051328(void) {
    return OSTicksToMicroseconds(OSGetTime());
}

u32 fn_80051374(void) {
    return OSTicksToMilliseconds(OSGetTime());
}

void fn_800513B4(RwCamera *camera) {
    fn_80485808(camera, 0, 0);
}

void fn_800513DC(void) {}

void *fn_800513E0(const RwChar *name, const RwChar *access) {
    return fn_8047A178(name, access);
}

/* Draws str at character-cell coordinates (col, row), scaled to pixels in place. Flag bits: 1/2
 * add a 5-column inset on the left/right, 4/8 add a 2- or 5-row inset at the top/bottom, and an
 * axis with no flag (flags 0, 1, 2 vertically; 0, 4, 8 horizontally) is centred. */
void fn_80051400(RtCharset *charset, const RwChar *str, int col, int row, int flags) {
    RtCharsetDesc desc;
    u32 width = ((RwCamera *)lbl_805F15B4->curCamera)->frameBuffer->width;
    u32 height = ((RwCamera *)lbl_805F15B4->curCamera)->frameBuffer->height;
    int len;

    fn_80478B5C(charset, &desc);
    len = (int)rwstrlen(str);

    col *= desc.width;
    row *= desc.height;

    if (flags & 1) {
        col += desc.width * 5;
    } else if (flags & 2) {
        col += width - desc.width * (len + 5);
    }

    if (flags == 1 || flags == 2 || flags == 0) {
        row += (height - desc.height) / 2;
    }

    if (flags & 4) {
        row += desc.height * 2;
    } else if (flags & 8) {
        row += height - desc.height * 5;
    }

    if (flags == 4 || flags == 8 || flags == 0) {
        col += (width - desc.width * len) / 2;
    }

    fn_80478AC8(charset, str, col, row);
}
