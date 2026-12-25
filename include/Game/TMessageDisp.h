#ifndef GAME_TMESSAGEDISP_H
#define GAME_TMESSAGEDISP_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include <cstdint>
#include "layout_check.h"

struct RwStream;
struct RwTexDictionary;
struct RwV2d;
struct Rt2dBrush;
struct Rt2dFont;
struct MessageTable;

/* The records in a .fnt file follow the count in key order. Field names are inferred
 * from the lookup in TMessageDisp and the queue and voice playback in MessageTask. */
struct MessageEntry {
    /* Only the original loader replaces the offset with a pointer. Every translation unit
     * needs the same record layout, including those compiled without SHADOW_MATCHING. */
#ifdef __MWERKS__
    union {
        /* 0x00 */ std::uint32_t textOffset;
        /* 0x00 */ u16 *text;
    };
#else
    /* 0x00 */ std::uint32_t textOffset;
#endif
    /* 0x04 */ std::int32_t key;
    /* 0x08 */ std::int32_t priority;
    /* 0x0C */ std::int32_t duration; // 60ths of a second. MessageTask uses 180 for zero.
    /* 0x10 */ std::int32_t voiceId;  // Negative when there is no voice to play.
};
CHECK_OFFSETOF(MessageEntry, key, 0x04);
CHECK_OFFSETOF(MessageEntry, voiceId, 0x10);
CHECK_SIZEOF(MessageEntry, 0x14);

/* TMessageDisp loads a set of fonts and a table of localized messages. StageManager's
 * shared_ptr deleter names TMessageDisp in its RTTI. The other names and signatures are
 * inferred from their use here and in the North American Xbox release. */
class TMessageDisp {
  public:
    enum { MAX_FONTS = 10 };

    struct FontSlot {
        /* 0x0 */ Rt2dFont *font;
        /* 0x4 */ int *charTable;
    };

    /* The PS2 release (SLUS-21261) reads a byte at 0x70. The GameCube reads a word.
     * ALIGN_LEFT and ALIGN_CENTER both center the lines vertically. */
    enum Alignment { ALIGN_NONE = 0, ALIGN_LEFT = 1, ALIGN_CENTER = 2 };

    /* The base name must be non-null and fit twice in the 256-byte path together with the
     * directory, language suffix, font number and extension. The longest base name in
     * the game is "Advertise". */
    TMessageDisp(const char *name, bool arg1);
    ~TMessageDisp();

    /* The three parts of the key select a message, a branch and an entry within it.
     * The returned entry belongs to the display and stays valid until the table is unloaded. */
    const MessageEntry *FindEntry(int id, int branch, int index) const;

    /* Retries with branch zero if the requested entry is absent. Returns null if the
     * game hides messages or neither lookup succeeds. MessageTask passes a flag for a
     * change of message ID. DrawMessage ignores it. */
    const MessageEntry *DrawMessage(int id, int branch, int index, float x, float y,
                                    s32 *outVoiceId, u8 idChanged);

    /* 0x00 */ RwTexDictionary *m_txd;
    /* 0x04 */ FontSlot m_fonts[MAX_FONTS];
    /* 0x54 */ Rt2dFont *m_activeFont;
    /* 0x58 */ Rt2dBrush *m_brush;
    /* 0x5C */ MessageTable *m_table;
    /* 0x60 */ u8 field_0x60;
    /* 0x61 */ bool m_useFontBank;
    /* 0x62 */ u8 field_0x62[2];
    /* 0x64 */ float m_fontHeight;
    /* 0x68 */ float field_0x68;
    /* 0x6C */ float m_lineSpacing;
    /* 0x70 */ Alignment m_alignment;

  private:
    void Init();
    void Shutdown();
    bool Load(const char *name);
    void Unload();
    bool LoadTable(const char *path);
    Rt2dFont *LoadFont(const char *path);
    Rt2dFont *ReadFont(RwStream *stream);
    void ReleaseFont(Rt2dFont *font);
    int FindFontSlot(Rt2dFont *font) const;
    int FindFreeFontSlot() const;
    Rt2dFont *FindFontForChar(u16 ch) const;
    bool SetFont(Rt2dFont *font);
    void CreateBrush();
    void DestroyBrush();

    const u16 *GetText(int id, int branch, int index, s32 *outDuration, s32 *outVoiceId) const;
    void CacheFonts(const u16 *text);
    void SetBounds(RwV2d origin, float width, float height);
    void GetBounds(RwV2d *origin, float *width, float *height) const;
    bool DrawText(float x, float y, const u16 *text);
    bool DrawCharacter(u16 ch, RwV2d *pos, bool draw);

    /* The display owns the table, font slots and brush. */
    TMessageDisp(const TMessageDisp &);
    TMessageDisp &operator=(const TMessageDisp &);
};
CHECK_SIZEOF(TMessageDisp::FontSlot, 0x8);
CHECK_OFFSETOF(TMessageDisp, m_table, 0x5C);
CHECK_OFFSETOF(TMessageDisp, m_fontHeight, 0x64);
CHECK_OFFSETOF(TMessageDisp, m_alignment, 0x70);
CHECK_SIZEOF(TMessageDisp, 0x74);

extern "C" {
/* Loads the message data called name, or the current stage's "stgNNNN" data when name is null,
 * into the current StageManager, starts showing it and returns it (USA 0x8017792C). */
boost::shared_ptr<TMessageDisp> fn_8017792C(const char *name);
/* Returns a copy of the current StageManager's message data, or an empty pointer when there is
 * no current StageManager (USA 0x80177C80). */
boost::shared_ptr<TMessageDisp> fn_80177C80(void);
}

#endif
