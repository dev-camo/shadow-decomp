/* Localized message lookup and drawing with RenderWare 2D. The .fnt table and the fonts share a
 * language suffix. The file name is inferred from the class name, without its T (see
 * VehicleCar.cpp). */
#include "Game/System/MessageDisp.h"
#include "Game/System/Memory.h"
#include "Game/System/Endian.h"
#include "Game/System/FileManager.h"
#include "Game/GameState/GameState.h"
#include "Game/GameState/LanguageSettings.h"
#include "Game/System/RsFramework.h"
#include "Game/System/MovieManager.h"
#include "Game/System/TextureManager.h"
#include "Game/System/RasterCache.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Advertise/PalSel.h"
#include "rw/rt2d.h"
#include "rw/rwcore.h"
#include <cstdint>
#include <cstdio>
#include <cstring>

using SonicteamUSA::System::Camera::CameraScreenManager;

/* Header only. The count is followed by that many MessageEntry records, then their text. */
struct MessageTable {
    std::int32_t count;
};
CHECK_SIZEOF(MessageTable, 4);

/* Shared by all displays. Each non-newline character takes one slot, even if it has
 * no glyph. The longest shipped message uses 279 slots. */
struct MessageDrawCache {
    /* 0x000 */ const u16 *text;
    /* 0x004 */ int cursor;
    /* 0x008 */ int length;
    /* 0x00C */ Rt2dFont *fonts[512];
    /* 0x80C */ RwV2d origin;
    /* 0x814 */ float width;
    /* 0x818 */ float height;
};
CHECK_SIZEOF(MessageDrawCache, 0x81C);

/* The six suffixes immediately precede the display constants in each release. */
const char *g_languageSuffixes[6] = {"_JP", "_EN", "_FR", "_SP", "_GE", "_IT"};
Language g_textLanguage;

static MessageDrawCache s_drawCache;
static u16 s_character[2] = {0, 0};
static RwInt32 s_srcBlend;
static RwInt32 s_destBlend;
static RwInt32 s_cullMode;

static RwTexture *SetLinearFilter(RwTexture *texture, void *data) {
    (void)data;
    RwTextureSetFilterMode(texture, rwFILTERLINEAR);
    return texture;
}

TMessageDisp::TMessageDisp(const char *name, bool arg1) {
    (void)arg1;
    m_txd = NULL;
    m_brush = NULL;
    m_useFontBank = false;
    Init();
    Load(name);
    m_fontHeight = 0.05f;
    field_0x68 = 0.0f;
    m_lineSpacing = 0.05f;
    m_alignment = ALIGN_CENTER;
}

TMessageDisp::~TMessageDisp() {
    Shutdown();
}

void TMessageDisp::Init() {
    RwCamera *cam = CameraScreenManager::Instance()->m_camera;
    Rt2dDeviceSetFlat(1.01f * cam->nearPlane);
    m_activeFont = NULL;
    memset(m_fonts, 0, sizeof(m_fonts));
    CreateBrush();
}

/* Matching workaround: inferred inline member. Shutdown and CreateBrush both release
 * and clear the brush, also in the PS2 release (SLUS-21261, 0x46DAB0 and 0x46CC70).
 * Writing out the cleanup makes Init expand CreateBrush and grow by 56 bytes. Revisit
 * if a release keeps a separate copy of the cleanup. */
inline void TMessageDisp::DestroyBrush() {
    if (m_brush) {
        Rt2dBrushDestroy(m_brush);
        m_brush = NULL;
    }
}

void TMessageDisp::Shutdown() {
    Unload();
    DestroyBrush();
}

bool TMessageDisp::Load(const char *name) {
    if (!name) {
        return false;
    }

    char path[0x100];
    sprintf(path, "fonts/%s/%s%s", name, name, g_languageSuffixes[g_textLanguage]);
    if (!LoadTable(path)) {
        return false;
    }

    sprintf(path, "fonts/%s/%s%s.txd", name, name, g_languageSuffixes[g_textLanguage]);
    m_txd = TextureManagerSingleton::Instance()->LoadTexDictionaryFile(path);
    if (!m_txd) {
        return false;
    }

    RwTexDictionaryForAllTextures(m_txd, SetLinearFilter, NULL);
    fn_80473E8C(m_txd);

    if (m_useFontBank) {
        sprintf(path, "fonts/%s/%s%s.fnb", name, name, g_languageSuffixes[g_textLanguage]);
        RwMemory mem;
        u32 size;
        mem.start = static_cast<RwUInt8 *>(FileManager::Instance()->Load(path, &size));
        mem.length = size;
        RwStream *stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &mem);
        if (!stream) {
            return false;
        }
        while (RwStreamFindChunk(stream, rwID_2DFONT, NULL, NULL) != 0) {
            ReadFont(stream);
        }
        RwStreamClose(stream, NULL);
        FreeMemory(mem.start);
    } else {
        int index = 0;
        sprintf(path, "%s/%s%s%02d", name, name, g_languageSuffixes[g_textLanguage], index);
        char metPath[0x100];
        for (;;) {
            if (!LoadFont(path)) {
                return false;
            }
            index++;
            sprintf(path, "%s/%s%s%02d", name, name, g_languageSuffixes[g_textLanguage], index);
            sprintf(metPath, "fonts/%s.met", path);
            if (!FileManager::Instance()->HasFile(metPath)) {
                break;
            }
        }
    }

    memset(&s_drawCache, 0, sizeof(s_drawCache));
    return true;
}

void TMessageDisp::Unload() {
    ReleaseFont(NULL);

    if (m_txd) {
        RasterCacheDestroyTexDictionary(m_txd);
        m_txd = NULL;
    }
    if (m_table) {
        FreeMemory(m_table);
        m_table = NULL;
    }
}

/* All three releases store little-endian words and UTF-16 code units in .fnt files.
 * The original SwapWords expects a big-endian host with 32-bit unsigned long. */
static inline void ReadMessageWord(void *address) {
#ifdef PLATFORM_PS2
    /* The word has the PS2's byte order already. */
#elif defined(SHADOW_MATCHING)
    SwapWords(address, 4);
#else
    const u8 *bytes = static_cast<const u8 *>(address);
    std::uint32_t word = bytes[0] | (bytes[1] << 8) | (bytes[2] << 16) |
                         (static_cast<std::uint32_t>(bytes[3]) << 24);
    memcpy(address, &word, sizeof(word));
#endif
}

#ifndef SHADOW_MATCHING
static u16 *MessageText(MessageTable *table, const MessageEntry &entry) {
    return reinterpret_cast<u16 *>(reinterpret_cast<u8 *>(table) + entry.textOffset);
}
#endif

bool TMessageDisp::LoadTable(const char *path) {
    char *fontPath = RsPathnameCreate("./fonts/");
    Rt2dFontSetPath(fontPath);
    RsPathnameDestroy(fontPath);

    char fntPath[0x100];
    sprintf(fntPath, "%s.fnt", path);
    m_table = static_cast<MessageTable *>(FileManager::Instance()->Load(fntPath, NULL));
    if (!m_table) {
        return false;
    }

    ReadMessageWord(&m_table->count);

    int i = 0;
    MessageEntry *entries = reinterpret_cast<MessageEntry *>(m_table + 1);
    while (i < m_table->count) {
        ReadMessageWord(&entries[i].textOffset);
        ReadMessageWord(&entries[i].key);
        ReadMessageWord(&entries[i].priority);
        ReadMessageWord(&entries[i].duration);
        ReadMessageWord(&entries[i].voiceId);

#ifdef SHADOW_MATCHING
        const std::uint32_t offset = entries[i].textOffset;
        entries[i].text =
            reinterpret_cast<u16 *>(offset + reinterpret_cast<std::uintptr_t>(m_table));
#ifndef PLATFORM_PS2
        /* The original tests each swapped code unit as a signed halfword. */
        s16 *text = reinterpret_cast<s16 *>(entries[i].text);
        for (;;) {
            SwapHalfwords(text, 2);
            if (*text == 0) {
                break;
            }
            text++;
        }
#endif
#else
        u16 *text = MessageText(m_table, entries[i]);
        do {
            const u8 *bytes = reinterpret_cast<const u8 *>(text);
            *text = bytes[0] | (bytes[1] << 8);
        } while (*text++ != 0);
#endif
        i++;
    }
    return true;
}

Rt2dFont *TMessageDisp::LoadFont(const char *path) {
    int slot = FindFreeFontSlot();
    if (slot < 0) {
        return NULL;
    }
    Rt2dFont *font = Rt2dFontRead(path);
    if (font) {
        m_fonts[slot].font = font;
        m_fonts[slot].charTable =
            static_cast<int *>(AllocateClearedMemory(256 * sizeof(int), 1, HEAP_EVENT));
        fn_80473D38(m_fonts[slot].font, m_fonts[slot].charTable);
    }
    return font;
}

Rt2dFont *TMessageDisp::ReadFont(RwStream *stream) {
    int slot = FindFreeFontSlot();
    if (slot < 0) {
        return NULL;
    }
    Rt2dFont *font = fn_80472C14(stream);
    if (font) {
        m_fonts[slot].font = font;
        m_fonts[slot].charTable =
            static_cast<int *>(AllocateClearedMemory(256 * sizeof(int), 1, HEAP_EVENT));
        fn_80473D38(m_fonts[slot].font, m_fonts[slot].charTable);
    }
    return font;
}

/* Null selects all fonts. The PS2 release (SLUS-21261, 0x46D440) and the North American
 * Xbox release (0x1E030) keep the single-font path as well. */
void TMessageDisp::ReleaseFont(Rt2dFont *font) {
    for (int i = 0; i < MAX_FONTS; i++) {
        if (m_fonts[i].font && (!font || m_fonts[i].font == font)) {
            Rt2dFontDestroy(m_fonts[i].font);
            m_fonts[i].font = NULL;
            if (m_fonts[i].charTable) {
                FreeMemory(m_fonts[i].charTable);
                m_fonts[i].charTable = NULL;
            }
        }
    }
    //! @bug Releasing all fonts leaves a non-null active font pointing at freed storage.
    if (m_activeFont == font) {
        m_activeFont = NULL;
    }
}

void TMessageDisp::SetBounds(RwV2d origin, float width, float height) {
    s_drawCache.origin = origin;
    s_drawCache.width = width;
    s_drawCache.height = height;
}

void TMessageDisp::GetBounds(RwV2d *origin, float *width, float *height) const {
    *origin = s_drawCache.origin;
    *width = s_drawCache.width;
    *height = s_drawCache.height;
}

/* The North American Xbox release calls this lookup at 0x1E090. The character list
 * ends at the first zero left by the cleared allocation in LoadFont or ReadFont. */
inline Rt2dFont *TMessageDisp::FindFontForChar(u16 ch) const {
    for (int i = 0; i < MAX_FONTS; i++) {
        if (!m_fonts[i].charTable) {
            continue;
        }
        for (int j = 0; m_fonts[i].charTable[j] != 0; j++) {
            if (ch == m_fonts[i].charTable[j]) {
                return m_fonts[i].font;
            }
        }
    }
    return NULL;
}

void TMessageDisp::CacheFonts(const u16 *text) {
    s_drawCache.length = 0;
    s_drawCache.text = text;
    Rt2dFont **outFont = s_drawCache.fonts;
    while (*text != 0) {
        if (*text != '\n') {
            s_drawCache.length++;
            *outFont++ = FindFontForChar(*text);
        }
        text++;
    }
    s_drawCache.cursor = 0;
}

bool TMessageDisp::DrawText(float x, float y, const u16 *text) {
    static const RwV2d kPal50Scale = {1.0f, 1.0f};
    static const RwV2d kScale = {1.0666667f, 1.0f};
    x *= kScale.x;
    y *= kScale.y;

    bool rebuilt = true;
    if (IsPal50Hz() != 0) {
        x *= kPal50Scale.x;
        y *= kPal50Scale.y;
    }

    Rt2dCTMPush();
    Rt2dCTMSetIdentity();

    if (text != s_drawCache.text) {
        CacheFonts(text);
    } else {
        rebuilt = false;
    }

    RwV2d origin = {x, y};
    float maxWidth = 0.0f;
    float totalHeight = 0.0f;

    /* On a cache miss the first pass draws below the screen to measure the text. */
    if (rebuilt) {
        RwV2d measurePos = {0.0f, -1.0f};
        s_drawCache.cursor = 0;
        const u16 *p = text;
        while (*p != 0) {
            if (*p != '\n') {
                DrawCharacter(*p, &measurePos, true);
            } else {
                if (maxWidth < measurePos.x) {
                    maxWidth = measurePos.x;
                }
                measurePos.x = 0.0f;
                measurePos.y -= m_lineSpacing;
                totalHeight -= m_lineSpacing;
            }
            p++;
        }
        if (maxWidth < measurePos.x) {
            maxWidth = measurePos.x;
        }
        SetBounds(origin, maxWidth, totalHeight);
    } else {
        GetBounds(&origin, &maxWidth, &totalHeight);
    }

    RwRenderStateGet(rwRENDERSTATESRCBLEND, &s_srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &s_destBlend);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &s_cullMode);

    switch (m_alignment) {
    case ALIGN_NONE:
        break;
    case ALIGN_LEFT:
        origin.x = x;
        origin.y = y - totalHeight / 2.0f;
        break;
    case ALIGN_CENTER:
        origin.x = x - maxWidth / 2.0f;
        origin.y = y - totalHeight / 2.0f;
        break;
    default:
        break;
    }

    RwV2d drawPos = {origin.x + 0.005f, origin.y - 0.005f};
    const u16 *p = text;

    /* Skip the shadow pass while the movie manager is active. */
    if (!g_movieManager) {
        s_drawCache.cursor = 0;
        RwRenderStateSet(rwRENDERSTATESRCBLEND, reinterpret_cast<void *>(rwBLENDZERO));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, reinterpret_cast<void *>(rwBLENDINVSRCCOLOR));
        while (*p != 0) {
            if (*p != '\n') {
                DrawCharacter(*p, &drawPos, true);
            } else {
                drawPos.x = origin.x + 0.005f;
                drawPos.y -= m_lineSpacing;
            }
            p++;
        }
    }

    RwRenderStateSet(rwRENDERSTATESRCBLEND, reinterpret_cast<void *>(rwBLENDONE));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, reinterpret_cast<void *>(rwBLENDONE));
    drawPos.x = origin.x;
    drawPos.y = origin.y;
    s_drawCache.cursor = 0;
    while (*text != 0) {
        if (*text != '\n') {
            DrawCharacter(*text, &drawPos, true);
        } else {
            drawPos.x = origin.x;
            drawPos.y -= m_lineSpacing;
        }
        text++;
    }

    RwRenderStateSet(rwRENDERSTATESRCBLEND,
                     reinterpret_cast<void *>(static_cast<std::uintptr_t>(s_srcBlend)));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                     reinterpret_cast<void *>(static_cast<std::uintptr_t>(s_destBlend)));
    RwRenderStateSet(rwRENDERSTATECULLMODE,
                     reinterpret_cast<void *>(static_cast<std::uintptr_t>(s_cullMode)));
    Rt2dCTMPop();
    return true;
}

bool TMessageDisp::DrawCharacter(u16 ch, RwV2d *pos, bool draw) {
    Rt2dFont *font = s_drawCache.fonts[s_drawCache.cursor];
    s_drawCache.cursor++;
    if (!font) {
        return false;
    }
    SetFont(font);

    /* All the shipped message fonts use wide characters. Rt2dFontGetStringWidth and
     * the texture callback read the high byte first, regardless of the host byte order. */
#ifdef SHADOW_MATCHING
    s_character[0] = ch;
#else
    u8 *bytes = reinterpret_cast<u8 *>(s_character);
    bytes[0] = static_cast<u8>(ch >> 8);
    bytes[1] = static_cast<u8>(ch);
#endif
    if (draw) {
        Rt2dFontShow(m_activeFont, reinterpret_cast<const char *>(s_character), m_fontHeight, pos,
                     m_brush);
    }
    float height = Rt2dFontGetHeight(font);
    float width = Rt2dFontGetStringWidth(font, reinterpret_cast<const char *>(s_character),
                                         m_fontHeight * height);
    pos->x += width;
    return true;
}

/* Matching workaround: inferred inline search. Both callers test the slots in order.
 * SetFont checks for a negative index after a hit in the North American Xbox release
 * (0x1E1F3). Direct loops change both return paths and let the compiler expand SetFont
 * and FindFreeFontSlot. Revisit if a release keeps this search as a separate function. */
inline int TMessageDisp::FindFontSlot(Rt2dFont *font) const {
    for (int i = 0; i < MAX_FONTS; i++) {
        if (m_fonts[i].font == font) {
            return i;
        }
    }
    return -1;
}

bool TMessageDisp::SetFont(Rt2dFont *font) {
    if (FindFontSlot(font) < 0) {
        return false;
    }
    m_activeFont = font;
    return true;
}

int TMessageDisp::FindFreeFontSlot() const {
    return FindFontSlot(NULL);
}

void TMessageDisp::CreateBrush() {
    RwRGBA color = {0xFE, 0xFE, 0xFE, 0xFE};
    DestroyBrush();
    m_brush = Rt2dBrushCreate();
    Rt2dBrushSetRGBA(m_brush, &color, &color, &color, &color);
}

const MessageEntry *TMessageDisp::FindEntry(int id, int branch, int index) const {
    if (!m_table) {
        return NULL;
    }

    const int key = id * 1000 + branch * 100 + index;
    const MessageEntry *entries = reinterpret_cast<const MessageEntry *>(m_table + 1);

    /* Keep both endpoints. Every shipped table has at least two entries. */
    int low = 0;
    int high = m_table->count - 1;
    for (;;) {
        if (high - low <= 1) {
            break;
        }
        const int mid = (low + high) / 2;
        if (entries[mid].key < key) {
            low = mid;
        } else if (entries[mid].key > key) {
            high = mid;
        } else {
            return &entries[mid];
        }
    }

    if (key == entries[low].key) {
        return &entries[low];
    }
    return key == entries[high].key ? &entries[high] : NULL;
}

inline const u16 *TMessageDisp::GetText(int id, int branch, int index, s32 *outDuration,
                                        s32 *outVoiceId) const {
    const MessageEntry *entry = FindEntry(id, branch, index);
    if (entry) {
        if (outDuration) {
            *outDuration = entry->duration;
        }
        if (outVoiceId) {
            *outVoiceId = entry->voiceId;
        }
#ifdef SHADOW_MATCHING
        return entry->text;
#else
        return MessageText(m_table, *entry);
#endif
    }
    return NULL;
}

const MessageEntry *TMessageDisp::DrawMessage(int id, int branch, int index, float x, float y,
                                              s32 *outVoiceId, int idChanged) {
    if (!g_gameState.showsMessages) {
        return NULL;
    }

    int selectedBranch = branch;
    const u16 *text = GetText(id, selectedBranch, index, NULL, outVoiceId);
    if (!text && selectedBranch != 0) {
        selectedBranch = 0;
        text = GetText(id, selectedBranch, index, NULL, outVoiceId);
    }
    if (!text) {
        return NULL;
    }

    DrawText(x, y, text);
    return FindEntry(id, selectedBranch, index);
}
