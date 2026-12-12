#ifndef GAME_FN_80353808_H
#define GAME_FN_80353808_H

#include "Game/TGiNumberDisplay.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct RwTexDictionary;

/* Digit-font loader/owner (placeholder class name; original class name unknown, 0xC bytes):
 * loads "number.txd" via fn_80039650(UnkObjectSingleton_80014534::Instance(), "number.txd") and owns a heap-allocated
 * TGiNumberDisplay configured for the "ad_hpasc1" texture (64x64, 16x18 glyphs, 4 columns). */
class UnkDigitFontLoader_80353AB0 {
  public:
    UnkDigitFontLoader_80353AB0();

    /* Forwards to fn_803538BC(). */
    bool fn_80353A90();
    /* Forwards to fn_80353808(). */
    bool fn_80353A70();

    /* Loads "number.txd" through UnkObjectSingleton_80014534::Instance() (requires UnkObjectSingleton_80014534::Instance() non-null), allocates an
     * TGiNumberDisplay (requires allocation to succeed; dereferences m_font unconditionally
     * after assignment), binds texture "ad_hpasc1", and sets layout (64, 64, 16, 18, 4). Returns
     * false without allocating if fn_80039650 returns null; otherwise returns true even if
     * fn_800BCEA8 or fn_800BCC54 returns false (a usable font requires "ad_hpasc1" to exist in
     * "number.txd" and both setup calls to succeed). Calling again without fn_80353808()
     * overwrites m_txd without releasing the previous dictionary. */
    bool fn_803538BC();
    /* Resets m_font and releases m_txd via fn_802E0600 if non-null, clearing m_txd. Always
     * returns true. Because TGiNumberDisplay borrows its texture and raster from m_txd and
     * the implicit destructor only destroys m_font, callers must unload explicitly before dropping
     * a loaded owner and must stop drawing through any retained copy of m_font before unload
     * releases m_txd. */
    bool fn_80353808();

    /* 0x0 */ boost::shared_ptr<TGiNumberDisplay> m_font;
    /* 0x8 */ RwTexDictionary *m_txd;
};
CHECK_SIZEOF(UnkDigitFontLoader_80353AB0, 0xC);

#endif
