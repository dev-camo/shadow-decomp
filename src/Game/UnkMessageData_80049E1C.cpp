/* UnkMessageData_80049E1C (placeholder name; USA .text 0x80049BC0..0x8004AC50). Loads localized
 * .fnt message tables and RenderWare 2D fonts, looks up entries by ID, and renders UTF-16
 * message strings. Definitions are in reverse address order because the C++ compiler emits them
 * in reverse definition order.
 *
 * NonMatching: 15/21 functions have identical instructions (fn_8004A074, fn_80049FB8, fn_80049F68,
 * fn_80049F2C, fn_8004A47C, fn_8004A534, fn_8004A560, fn_8004A584, fn_8004A604, fn_8004AAE4,
 * fn_8004AB28, fn_80049EC4, __ct__, __dt__, fn_8004AC3C); the remaining 6 have small register
 * diffs (fn_80049BC0, fn_80049D38, fn_80049E1C, fn_8004A684, fn_8004A7B4, fn_8004A86C). Data
 * sections match in bytes (.rodata, .sdata2, .sbss, .sbss2), with 8-byte section-tail padding
 * differences on .rodata (0x5D vs 0x60), .bss (0x81C vs 0x820) and .sdata (0x4 vs 0x8), plus 8
 * bytes of weak Singleton<UnkObject_80014534> statics in .sbss discarded at link time. */
#include "Game/UnkMessageData_80049E1C.h"
#include "Game/TGameDefaultParam.h"
#include "Game/TMovieManager.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkFilePath_80051810.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_80014534.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/fn_80043C58.h"
#include "Game/fn_80305BE8.h"
#include "rw/rt2d.h"
#include "rw/rwcore.h"
#include <cstdint>
#include <cstdio>
#include <cstring>

struct UnkMessageDrawCache_80573340 {
    /* 0x000 */ const u16 *text;
    /* 0x004 */ s32 cursor;
    /* 0x008 */ s32 length;
    /* 0x00C */ Rt2dFont *fonts[512];
    /* 0x80C */ RwV2d origin;
    /* 0x814 */ float width;
    /* 0x818 */ float height;
};
CHECK_SIZEOF(UnkMessageDrawCache_80573340, 0x81C);

static UnkMessageDrawCache_80573340 lbl_80573340;
static u16 lbl_805E38C8[2] = {0, 0};
static u32 lbl_805EE184;
static u32 lbl_805EE188;
static u32 lbl_805EE18C;

extern "C" {
void fn_8004AB28(UnkMessageData_80049E1C *self);
void fn_8004AAE4(UnkMessageData_80049E1C *self);
bool fn_8004A86C(UnkMessageData_80049E1C *self, const char *name);
void fn_8004A7B4(UnkMessageData_80049E1C *self);
bool fn_8004A684(UnkMessageData_80049E1C *self, const char *path);
Rt2dFont *fn_8004A604(UnkMessageData_80049E1C *self, const char *path);
Rt2dFont *fn_8004A584(UnkMessageData_80049E1C *self, RwStream *stream);
void fn_8004A560(UnkMessageData_80049E1C *self, RwV2d origin, float width, float height);
void fn_8004A534(UnkMessageData_80049E1C *self, RwV2d *origin, float *width, float *height);
void fn_8004A47C(UnkMessageData_80049E1C *self, const u16 *text);
bool fn_8004A074(UnkMessageData_80049E1C *self, const u16 *text, float x, float y);
bool fn_80049FB8(UnkMessageData_80049E1C *self, u16 ch, RwV2d *pos, bool draw);
bool fn_80049F68(UnkMessageData_80049E1C *self, Rt2dFont *font);
int fn_80049F2C(UnkMessageData_80049E1C *self);
void fn_80049EC4(UnkMessageData_80049E1C *self);
const u16 *fn_80049D38(UnkMessageData_80049E1C *self, int arg1, int arg2, int arg3,
                       s32 *outDuration, s32 *outVoiceId);
}

extern "C" RwTexture *fn_8004AC3C(RwTexture *texture, void *data) {
    (void)data;
    texture->filterAddressing = (texture->filterAddressing & ~0xFFu) | 2u;
    return texture;
}

UnkMessageData_80049E1C::UnkMessageData_80049E1C(const char *name, bool arg1) {
    (void)arg1;
    m_txd = NULL;
    m_brush = NULL;
    field_0x61 = false;
    fn_8004AB28(this);
    fn_8004A86C(this, name);
    field_0x64 = 0.05f;
    field_0x68 = 0.0f;
    field_0x6C = 0.05f;
    field_0x70 = 2;
}

UnkMessageData_80049E1C::~UnkMessageData_80049E1C() {
    fn_8004AAE4(this);
}

extern "C" void fn_8004AB28(UnkMessageData_80049E1C *self) {
    RwCamera *cam = fn_8000DCC0()->field_0x0;
    fn_80474228(1.01f * cam->nearPlane);
    self->m_activeFont = NULL;
    memset(self->m_fonts, 0, sizeof(self->m_fonts));
    fn_80049EC4(self);
}

extern "C" void fn_8004AAE4(UnkMessageData_80049E1C *self) {
    fn_8004A7B4(self);
    if (self->m_brush != NULL) {
        fn_80470620(self->m_brush);
        self->m_brush = NULL;
    }
}

extern "C" bool fn_8004A86C(UnkMessageData_80049E1C *self, const char *name) {
    if (name == NULL) {
        return false;
    }

    char path[0x100];
    sprintf(path, "fonts/%s/%s%s", name, name, lbl_8051D528[lbl_805EE180]);
    if (!fn_8004A684(self, path)) {
        return false;
    }

    sprintf(path, "fonts/%s/%s%s.txd", name, name, lbl_8051D528[lbl_805EE180]);
    self->m_txd = fn_80039650(
        Sonicteam::System::Singleton<
            UnkObject_80014534, Sonicteam::System::CreateStatic<UnkObject_80014534> >::Instance(),
        path);
    if (self->m_txd == NULL) {
        return false;
    }

    fn_8048CBE0(self->m_txd, fn_8004AC3C, NULL);
    fn_80473E8C(self->m_txd);

    if (self->field_0x61) {
        sprintf(path, "fonts/%s/%s%s.fnb", name, name, lbl_8051D528[lbl_805EE180]);
        RwMemory mem;
        u32 size;
        mem.start = static_cast<RwUInt8 *>(fn_800371D8()->Load(path, &size));
        mem.length = size;
        RwStream *stream = fn_80481368(rwSTREAMMEMORY, rwSTREAMREAD, &mem);
        if (stream == NULL) {
            return false;
        }
        while (fn_8047CF50(stream, 0x199, NULL, NULL) != 0) {
            fn_8004A584(self, stream);
        }
        fn_8048124C(stream, NULL);
        fn_80049B34(mem.start);
    } else {
        int idx = 0;
        sprintf(path, "%s/%s%s%02d", name, name, lbl_8051D528[lbl_805EE180], 0);
        char metPath[0x100];
        do {
            if (fn_8004A604(self, path) == NULL) {
                return false;
            }
            idx++;
            sprintf(path, "%s/%s%s%02d", name, name, lbl_8051D528[lbl_805EE180], idx);
            sprintf(metPath, "fonts/%s.met", path);
        } while (fn_800371D8()->m_exists(metPath));
    }

    memset(&lbl_80573340, 0, sizeof(lbl_80573340));
    return true;
}

extern "C" void fn_8004A7B4(UnkMessageData_80049E1C *self) {
    for (int i = 0; i < 10; i++) {
        if (self->m_fonts[i].font != NULL) {
            fn_804736CC(self->m_fonts[i].font);
            self->m_fonts[i].font = NULL;
            if (self->m_fonts[i].charTable != NULL) {
                fn_80049B34(self->m_fonts[i].charTable);
                self->m_fonts[i].charTable = NULL;
            }
        }
    }
    //! @bug Stores null into m_activeFont only when it is already null (matches original bne).
    if (self->m_activeFont == NULL) {
        self->m_activeFont = NULL;
    }
    if (self->m_txd != NULL) {
        fn_802E0600(self->m_txd);
        self->m_txd = NULL;
    }
    if (self->m_table != NULL) {
        fn_80049B34(self->m_table);
        self->m_table = NULL;
    }
}

extern "C" bool fn_8004A684(UnkMessageData_80049E1C *self, const char *path) {
    char *fontPath = fn_80051810("./fonts/");
    fn_80473460(fontPath);
    fn_80051830(fontPath);

    char fntPath[0x100];
    sprintf(fntPath, "%s.fnt", path);
    self->m_table = static_cast<UnkMessageTable_80049E1C *>(fn_800371D8()->Load(fntPath, NULL));
    if (self->m_table == NULL) {
        return false;
    }

    fn_80043D0C(&self->m_table->count, 4);
    UnkMessageEntry_80049BC0 *entries = self->m_table->entries;
    for (int i = 0; i < self->m_table->count; i++) {
        UnkMessageEntry_80049BC0 *entry = &entries[i];
        fn_80043D0C(&entry->field_0x0, 4);
        fn_80043D0C(&entry->field_0x4, 4);
        fn_80043D0C(&entry->field_0x8, 4);
        fn_80043D0C(&entry->field_0xC, 4);
        fn_80043D0C(&entry->field_0x10, 4);

        entry->field_0x0 =
            reinterpret_cast<u16 *>(reinterpret_cast<std::uintptr_t>(entry->field_0x0) +
                                    reinterpret_cast<std::uintptr_t>(self->m_table));
        s16 *text = reinterpret_cast<s16 *>(entry->field_0x0);
        for (;;) {
            fn_80043CE4(text, 2);
            if (*text == 0) {
                break;
            }
            text++;
        }
    }
    return true;
}

extern "C" Rt2dFont *fn_8004A604(UnkMessageData_80049E1C *self, const char *path) {
    int slot = fn_80049F2C(self);
    if (slot < 0) {
        return NULL;
    }
    Rt2dFont *font = fn_80473CE0(path);
    if (font != NULL) {
        self->m_fonts[slot].font = font;
        self->m_fonts[slot].charTable = static_cast<int *>(fn_80049B60(0x400, 1, 1));
        fn_80473D38(self->m_fonts[slot].font, self->m_fonts[slot].charTable);
    }
    return font;
}

extern "C" Rt2dFont *fn_8004A584(UnkMessageData_80049E1C *self, RwStream *stream) {
    int slot = fn_80049F2C(self);
    if (slot < 0) {
        return NULL;
    }
    Rt2dFont *font = fn_80472C14(stream);
    if (font != NULL) {
        self->m_fonts[slot].font = font;
        self->m_fonts[slot].charTable = static_cast<int *>(fn_80049B60(0x400, 1, 1));
        fn_80473D38(self->m_fonts[slot].font, self->m_fonts[slot].charTable);
    }
    return font;
}

extern "C" void fn_8004A560(UnkMessageData_80049E1C *self, RwV2d origin, float width,
                            float height) {
    (void)self;
    lbl_80573340.origin = origin;
    lbl_80573340.width = width;
    lbl_80573340.height = height;
}

extern "C" void fn_8004A534(UnkMessageData_80049E1C *self, RwV2d *origin, float *width,
                            float *height) {
    (void)self;
    *origin = lbl_80573340.origin;
    *width = lbl_80573340.width;
    *height = lbl_80573340.height;
}

/* Matching workaround: inferred inline helper (name inferred). Its early return from both loops
 * is needed to match fn_8004A47C (writing the loops directly gives 75.6% with goto or 65.2% with
 * a flag). */
static inline Rt2dFont *FindFontForChar(UnkMessageData_80049E1C *self, u16 ch) {
    for (int i = 0; i < 10; i++) {
        int *table = self->m_fonts[i].charTable;
        if (table != NULL) {
            for (int j = 0; table[j] != 0; j++) {
                if (ch == self->m_fonts[i].charTable[j]) {
                    return self->m_fonts[i].font;
                }
            }
        }
    }
    return NULL;
}

extern "C" void fn_8004A47C(UnkMessageData_80049E1C *self, const u16 *text) {
    lbl_80573340.length = 0;
    lbl_80573340.text = text;
    Rt2dFont **outFont = lbl_80573340.fonts;
    while (*text != 0) {
        if (*text != '\n') {
            lbl_80573340.length++;
            *outFont++ = FindFontForChar(self, *text);
        }
        text++;
    }
    lbl_80573340.cursor = 0;
}

extern "C" bool fn_8004A074(UnkMessageData_80049E1C *self, const u16 *text, float x, float y) {
    static const RwV2d kWideScale = {1.0f, 1.0f};
    static const RwV2d kScale = {1.0666667f, 1.0f};
    x *= kScale.x;
    y *= kScale.y;
    bool rebuilt = true;
    if (fn_80305BE8() != 0) {
        x *= kWideScale.x;
        y *= kWideScale.y;
    }

    fn_804747A0();
    fn_80473ECC();

    if (text != lbl_80573340.text) {
        fn_8004A47C(self, text);
    } else {
        rebuilt = false;
    }

    RwV2d origin = {0.0f, 0.0f};
    origin.x = x;
    origin.y = y;
    float maxWidth = 0.0f;
    float totalHeight = 0.0f;

    if (rebuilt) {
        RwV2d measurePos = {0.0f, -1.0f};
        lbl_80573340.cursor = 0;
        const u16 *p = text;
        while (*p != 0) {
            if (*p != '\n') {
                fn_80049FB8(self, *p, &measurePos, true);
            } else {
                if (maxWidth < measurePos.x) {
                    maxWidth = measurePos.x;
                }
                measurePos.x = 0.0f;
                measurePos.y -= self->field_0x6C;
                totalHeight -= self->field_0x6C;
            }
            p++;
        }
        if (maxWidth < measurePos.x) {
            maxWidth = measurePos.x;
        }
        fn_8004A560(self, origin, maxWidth, totalHeight);
    } else {
        fn_8004A534(self, &origin, &maxWidth, &totalHeight);
    }

    RwRenderStateGet(rwRENDERSTATESRCBLEND, &lbl_805EE184);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &lbl_805EE188);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &lbl_805EE18C);

    switch (self->field_0x70) {
    case 0:
        break;
    case 1:
        origin.x = x;
        origin.y = y - totalHeight * 0.5f;
        break;
    case 2:
        origin.x = x - maxWidth * 0.5f;
        origin.y = y - totalHeight * 0.5f;
        break;
    default:
        break;
    }

    RwV2d drawPos = {0.0f, 0.0f};
    drawPos.x = origin.x + 0.005f;
    drawPos.y = origin.y - 0.005f;
    const u16 *p = text;
    if (lbl_805EE0B0 == NULL) {
        lbl_80573340.cursor = 0;
        RwRenderStateSet(rwRENDERSTATESRCBLEND, reinterpret_cast<void *>(rwBLENDZERO));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, reinterpret_cast<void *>(rwBLENDINVSRCCOLOR));
        while (*p != 0) {
            if (*p != '\n') {
                fn_80049FB8(self, *p, &drawPos, true);
            } else {
                drawPos.x = origin.x + 0.005f;
                drawPos.y -= self->field_0x6C;
            }
            p++;
        }
    }

    RwRenderStateSet(rwRENDERSTATESRCBLEND, reinterpret_cast<void *>(rwBLENDONE));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, reinterpret_cast<void *>(rwBLENDONE));
    drawPos.x = origin.x;
    drawPos.y = origin.y;
    lbl_80573340.cursor = 0;
    while (*text != 0) {
        if (*text != '\n') {
            fn_80049FB8(self, *text, &drawPos, true);
        } else {
            drawPos.x = origin.x;
            drawPos.y -= self->field_0x6C;
        }
        text++;
    }

    RwRenderStateSet(rwRENDERSTATESRCBLEND, reinterpret_cast<void *>(lbl_805EE184));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, reinterpret_cast<void *>(lbl_805EE188));
    RwRenderStateSet(rwRENDERSTATECULLMODE, reinterpret_cast<void *>(lbl_805EE18C));
    fn_804748C8();
    return true;
}

extern "C" bool fn_80049FB8(UnkMessageData_80049E1C *self, u16 ch, RwV2d *pos, bool draw) {
    Rt2dFont *font = lbl_80573340.fonts[lbl_80573340.cursor];
    lbl_80573340.cursor++;
    if (font == NULL) {
        return false;
    }
    fn_80049F68(self, font);
    lbl_805E38C8[0] = ch;
    if (draw) {
        fn_80473D10(self->m_activeFont, reinterpret_cast<const char *>(lbl_805E38C8),
                    self->field_0x64, pos, self->m_brush);
    }
    float height = fn_8047353C(font);
    float width =
        fn_80473584(font, reinterpret_cast<const char *>(lbl_805E38C8), self->field_0x64 * height);
    pos->x += width;
    return true;
}

/* Matching workaround: inferred inline helper (name inferred). Expanded in fn_80049F68 and
 * fn_80049F2C; without it, direct loops give 80.9% in fn_80049F68 and 74.5%..87.9% in
 * fn_80049F2C. */
static inline int FindFontSlot(UnkMessageData_80049E1C *self, Rt2dFont *font) {
    for (int i = 0; i < 10; i++) {
        if (self->m_fonts[i].font == font) {
            return i;
        }
    }
    return -1;
}

extern "C" bool fn_80049F68(UnkMessageData_80049E1C *self, Rt2dFont *font) {
    if (FindFontSlot(self, font) < 0) {
        return false;
    }
    self->m_activeFont = font;
    return true;
}

extern "C" int fn_80049F2C(UnkMessageData_80049E1C *self) {
    return FindFontSlot(self, NULL);
}

extern "C" void fn_80049EC4(UnkMessageData_80049E1C *self) {
    RwRGBA color = {0xFE, 0xFE, 0xFE, 0xFE};
    if (self->m_brush != NULL) {
        fn_80470620(self->m_brush);
        self->m_brush = NULL;
    }
    self->m_brush = fn_8047054C();
    fn_80470694(self->m_brush, &color, &color, &color, &color);
}

/* Matching workaround: inferred inline helper (name inferred). Its body is the whole of
 * fn_80049E1C and is expanded again in fn_80049D38 and fn_80049BC0. */
static inline UnkMessageEntry_80049BC0 *FindMessageEntry(UnkMessageData_80049E1C *self, int arg1,
                                                         int arg2, int arg3) {
    if (self->m_table == NULL) {
        return NULL;
    }
    int key = arg1 * 1000 + arg2 * 100 + arg3;
    int high = self->m_table->count - 1;
    int low = 0;
    UnkMessageEntry_80049BC0 *entries = self->m_table->entries;
    for (;;) {
        if (high - low <= 1) {
            break;
        }
        int mid = (low + high) / 2;
        if (entries[mid].field_0x4 < key) {
            low = mid;
        } else if (entries[mid].field_0x4 > key) {
            high = mid;
        } else {
            return &entries[mid];
        }
    }
    if (key == entries[low].field_0x4) {
        return &entries[low];
    }
    if (key == entries[high].field_0x4) {
        return &entries[high];
    }
    return NULL;
}

extern "C" UnkMessageEntry_80049BC0 *fn_80049E1C(UnkMessageData_80049E1C *data, int arg1, int arg2,
                                                 int arg3) {
    return FindMessageEntry(data, arg1, arg2, arg3);
}

extern "C" const u16 *fn_80049D38(UnkMessageData_80049E1C *self, int arg1, int arg2, int arg3,
                                  s32 *outDuration, s32 *outVoiceId) {
    UnkMessageEntry_80049BC0 *entry = FindMessageEntry(self, arg1, arg2, arg3);
    if (entry != NULL) {
        if (outDuration != NULL) {
            *outDuration = entry->field_0xC;
        }
        if (outVoiceId != NULL) {
            *outVoiceId = entry->field_0x10;
        }
        return entry->field_0x0;
    }
    return NULL;
}

extern "C" UnkMessageEntry_80049BC0 *fn_80049BC0(UnkMessageData_80049E1C *data, int arg1, int arg2,
                                                 int arg3, s32 *arg4, float arg5, float arg6,
                                                 int arg7) {
    (void)arg7;
    if (lbl_8057D6A0.field_0xA == 0) {
        return NULL;
    }
    const u16 *text = fn_80049D38(data, arg1, arg2, arg3, NULL, arg4);
    if (text == NULL && arg2 != 0) {
        arg2 = 0;
        text = fn_80049D38(data, arg1, 0, arg3, NULL, arg4);
    }
    if (text == NULL) {
        return NULL;
    }
    fn_8004A074(data, text, arg5, arg6);
    return FindMessageEntry(data, arg1, arg2, arg3);
}
