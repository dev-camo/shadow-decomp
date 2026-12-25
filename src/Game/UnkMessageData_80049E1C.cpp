/* TMessageDisp (placeholder name; USA .text 0x80049BC0..0x8004AC50). Loads localized
 * .fnt message tables and RenderWare 2D fonts, looks up entries by ID, and renders UTF-16
 * message strings. Definitions are in reverse address order because the C++ compiler emits them
 * in reverse definition order.
 *
 * NonMatching: 15/21 functions have identical instructions (fn_8004A074, fn_80049FB8, fn_80049F68,
 * fn_80049F2C, fn_8004A47C, fn_8004A534, fn_8004A560, fn_8004A584, fn_8004A604, fn_8004AAE4,
 * fn_8004AB28, fn_80049EC4, __ct__, __dt__, fn_8004AC3C); the remaining 6 have small register
 * diffs (fn_80049BC0, fn_80049D38, fn_80049E1C, fn_8004A684, fn_8004A7B4, fn_8004A86C). Data
 * sections match in bytes (.rodata, .sdata2, .sbss, .sbss2), with 8-byte section-tail padding
 * differences on .rodata (0x5D vs 0x60), .bss (0x81C vs 0x820) and .sdata (0x4 vs 0x8). The link
 * discards the object's other definitions: the accessors and statics of the singletons it uses. */
#include "Game/TMessageDisp.h"
#include "Game/TMovieManager.h"
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/RsFramework.h"
#include "Game/GameState.h"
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
void fn_8004AB28(TMessageDisp *self);
void fn_8004AAE4(TMessageDisp *self);
bool fn_8004A86C(TMessageDisp *self, const char *name);
void fn_8004A7B4(TMessageDisp *self);
bool fn_8004A684(TMessageDisp *self, const char *path);
Rt2dFont *fn_8004A604(TMessageDisp *self, const char *path);
Rt2dFont *fn_8004A584(TMessageDisp *self, RwStream *stream);
void fn_8004A560(TMessageDisp *self, RwV2d origin, float width, float height);
void fn_8004A534(TMessageDisp *self, RwV2d *origin, float *width, float *height);
void fn_8004A47C(TMessageDisp *self, const u16 *text);
bool fn_8004A074(TMessageDisp *self, const u16 *text, float x, float y);
bool fn_80049FB8(TMessageDisp *self, u16 ch, RwV2d *pos, bool draw);
bool fn_80049F68(TMessageDisp *self, Rt2dFont *font);
int fn_80049F2C(TMessageDisp *self);
void fn_80049EC4(TMessageDisp *self);
const u16 *fn_80049D38(TMessageDisp *self, int arg1, int arg2, int arg3, s32 *outDuration,
                       s32 *outVoiceId);
}

extern "C" RwTexture *fn_8004AC3C(RwTexture *texture, void *data) {
    (void)data;
    texture->filterAddressing = (texture->filterAddressing & ~0xFFu) | 2u;
    return texture;
}

TMessageDisp::TMessageDisp(const char *name, bool arg1) {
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

TMessageDisp::~TMessageDisp() {
    fn_8004AAE4(this);
}

extern "C" void fn_8004AB28(TMessageDisp *self) {
    RwCamera *cam = UnkSingleton_8000DCC0::Instance()->field_0x0;
    Rt2dDeviceSetFlat(1.01f * cam->nearPlane);
    self->m_activeFont = NULL;
    memset(self->m_fonts, 0, sizeof(self->m_fonts));
    fn_80049EC4(self);
}

extern "C" void fn_8004AAE4(TMessageDisp *self) {
    fn_8004A7B4(self);
    if (self->m_brush != NULL) {
        Rt2dBrushDestroy(self->m_brush);
        self->m_brush = NULL;
    }
}

extern "C" bool fn_8004A86C(TMessageDisp *self, const char *name) {
    if (name == NULL) {
        return false;
    }

    char path[0x100];
    sprintf(path, "fonts/%s/%s%s", name, name, g_languageSuffixes[g_textLanguage]);
    if (!fn_8004A684(self, path)) {
        return false;
    }

    sprintf(path, "fonts/%s/%s%s.txd", name, name, g_languageSuffixes[g_textLanguage]);
    self->m_txd = fn_80039650(
        Sonicteam::System::Singleton<
            UnkObject_80014534, Sonicteam::System::CreateStatic<UnkObject_80014534> >::Instance(),
        path);
    if (self->m_txd == NULL) {
        return false;
    }

    RwTexDictionaryForAllTextures(self->m_txd, fn_8004AC3C, NULL);
    fn_80473E8C(self->m_txd);

    if (self->field_0x61) {
        sprintf(path, "fonts/%s/%s%s.fnb", name, name, g_languageSuffixes[g_textLanguage]);
        RwMemory mem;
        u32 size;
        mem.start = static_cast<RwUInt8 *>(FileManager::Instance()->Load(path, &size));
        mem.length = size;
        RwStream *stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &mem);
        if (stream == NULL) {
            return false;
        }
        while (RwStreamFindChunk(stream, 0x199, NULL, NULL) != 0) {
            fn_8004A584(self, stream);
        }
        RwStreamClose(stream, NULL);
        FreeMemory(mem.start);
    } else {
        int idx = 0;
        sprintf(path, "%s/%s%s%02d", name, name, g_languageSuffixes[g_textLanguage], 0);
        char metPath[0x100];
        do {
            if (fn_8004A604(self, path) == NULL) {
                return false;
            }
            idx++;
            sprintf(path, "%s/%s%s%02d", name, name, g_languageSuffixes[g_textLanguage], idx);
            sprintf(metPath, "fonts/%s.met", path);
        } while (FileManager::Instance()->m_exists(metPath));
    }

    memset(&lbl_80573340, 0, sizeof(lbl_80573340));
    return true;
}

extern "C" void fn_8004A7B4(TMessageDisp *self) {
    for (int i = 0; i < 10; i++) {
        if (self->m_fonts[i].font != NULL) {
            Rt2dFontDestroy(self->m_fonts[i].font);
            self->m_fonts[i].font = NULL;
            if (self->m_fonts[i].charTable != NULL) {
                FreeMemory(self->m_fonts[i].charTable);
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
        FreeMemory(self->m_table);
        self->m_table = NULL;
    }
}

extern "C" bool fn_8004A684(TMessageDisp *self, const char *path) {
    char *fontPath = RsPathnameCreate("./fonts/");
    Rt2dFontSetPath(fontPath);
    RsPathnameDestroy(fontPath);

    char fntPath[0x100];
    sprintf(fntPath, "%s.fnt", path);
    self->m_table =
        static_cast<UnkMessageTable_80049E1C *>(FileManager::Instance()->Load(fntPath, NULL));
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

extern "C" Rt2dFont *fn_8004A604(TMessageDisp *self, const char *path) {
    int slot = fn_80049F2C(self);
    if (slot < 0) {
        return NULL;
    }
    Rt2dFont *font = Rt2dFontRead(path);
    if (font != NULL) {
        self->m_fonts[slot].font = font;
        self->m_fonts[slot].charTable =
            static_cast<int *>(AllocateClearedMemory(0x400, 1, HEAP_EVENT));
        fn_80473D38(self->m_fonts[slot].font, self->m_fonts[slot].charTable);
    }
    return font;
}

extern "C" Rt2dFont *fn_8004A584(TMessageDisp *self, RwStream *stream) {
    int slot = fn_80049F2C(self);
    if (slot < 0) {
        return NULL;
    }
    Rt2dFont *font = fn_80472C14(stream);
    if (font != NULL) {
        self->m_fonts[slot].font = font;
        self->m_fonts[slot].charTable =
            static_cast<int *>(AllocateClearedMemory(0x400, 1, HEAP_EVENT));
        fn_80473D38(self->m_fonts[slot].font, self->m_fonts[slot].charTable);
    }
    return font;
}

extern "C" void fn_8004A560(TMessageDisp *self, RwV2d origin, float width, float height) {
    (void)self;
    lbl_80573340.origin = origin;
    lbl_80573340.width = width;
    lbl_80573340.height = height;
}

extern "C" void fn_8004A534(TMessageDisp *self, RwV2d *origin, float *width, float *height) {
    (void)self;
    *origin = lbl_80573340.origin;
    *width = lbl_80573340.width;
    *height = lbl_80573340.height;
}

/* Matching workaround: inferred inline helper (name inferred). Its early return from both loops
 * is needed to match fn_8004A47C (writing the loops directly gives 75.6% with goto or 65.2% with
 * a flag). */
static inline Rt2dFont *FindFontForChar(TMessageDisp *self, u16 ch) {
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

extern "C" void fn_8004A47C(TMessageDisp *self, const u16 *text) {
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

extern "C" bool fn_8004A074(TMessageDisp *self, const u16 *text, float x, float y) {
    static const RwV2d kWideScale = {1.0f, 1.0f};
    static const RwV2d kScale = {1.0666667f, 1.0f};
    x *= kScale.x;
    y *= kScale.y;
    bool rebuilt = true;
    if (fn_80305BE8() != 0) {
        x *= kWideScale.x;
        y *= kWideScale.y;
    }

    Rt2dCTMPush();
    Rt2dCTMSetIdentity();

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
        origin.y = y - totalHeight / 2.0f;
        break;
    case 2:
        origin.x = x - maxWidth / 2.0f;
        origin.y = y - totalHeight / 2.0f;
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
    Rt2dCTMPop();
    return true;
}

extern "C" bool fn_80049FB8(TMessageDisp *self, u16 ch, RwV2d *pos, bool draw) {
    Rt2dFont *font = lbl_80573340.fonts[lbl_80573340.cursor];
    lbl_80573340.cursor++;
    if (font == NULL) {
        return false;
    }
    fn_80049F68(self, font);
    lbl_805E38C8[0] = ch;
    if (draw) {
        Rt2dFontShow(self->m_activeFont, reinterpret_cast<const char *>(lbl_805E38C8),
                     self->field_0x64, pos, self->m_brush);
    }
    float height = Rt2dFontGetHeight(font);
    float width = Rt2dFontGetStringWidth(font, reinterpret_cast<const char *>(lbl_805E38C8),
                                         self->field_0x64 * height);
    pos->x += width;
    return true;
}

/* Matching workaround: inferred inline helper (name inferred). Expanded in fn_80049F68 and
 * fn_80049F2C; without it, direct loops give 80.9% in fn_80049F68 and 74.5%..87.9% in
 * fn_80049F2C. */
static inline int FindFontSlot(TMessageDisp *self, Rt2dFont *font) {
    for (int i = 0; i < 10; i++) {
        if (self->m_fonts[i].font == font) {
            return i;
        }
    }
    return -1;
}

extern "C" bool fn_80049F68(TMessageDisp *self, Rt2dFont *font) {
    if (FindFontSlot(self, font) < 0) {
        return false;
    }
    self->m_activeFont = font;
    return true;
}

extern "C" int fn_80049F2C(TMessageDisp *self) {
    return FindFontSlot(self, NULL);
}

extern "C" void fn_80049EC4(TMessageDisp *self) {
    RwRGBA color = {0xFE, 0xFE, 0xFE, 0xFE};
    if (self->m_brush != NULL) {
        Rt2dBrushDestroy(self->m_brush);
        self->m_brush = NULL;
    }
    self->m_brush = Rt2dBrushCreate();
    Rt2dBrushSetRGBA(self->m_brush, &color, &color, &color, &color);
}

/* Matching workaround: inferred inline helper (name inferred). Its body is the whole of
 * fn_80049E1C and is expanded again in fn_80049D38 and fn_80049BC0. */
static inline UnkMessageEntry_80049BC0 *FindMessageEntry(TMessageDisp *self, int arg1, int arg2,
                                                         int arg3) {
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

extern "C" UnkMessageEntry_80049BC0 *fn_80049E1C(TMessageDisp *data, int arg1, int arg2, int arg3) {
    return FindMessageEntry(data, arg1, arg2, arg3);
}

extern "C" const u16 *fn_80049D38(TMessageDisp *self, int arg1, int arg2, int arg3,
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

extern "C" UnkMessageEntry_80049BC0 *fn_80049BC0(TMessageDisp *data, int arg1, int arg2, int arg3,
                                                 s32 *arg4, float arg5, float arg6, int arg7) {
    (void)arg7;
    if (!g_gameState.showsMessages) {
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
