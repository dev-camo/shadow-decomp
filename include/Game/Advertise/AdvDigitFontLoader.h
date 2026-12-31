#ifndef GAME_ADVERTISE_ADVDIGITFONTLOADER_H
#define GAME_ADVERTISE_ADVDIGITFONTLOADER_H

#include "Game/GameInfo/TGiNumberDisplay.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

struct RwTexDictionary;

/* Advertise-mode digit-font loader/owner (class, method and file names inferred, 0xC bytes): loads
 * "number.txd" with TextureManager::LoadTexDictionaryFile and owns a heap-allocated
 * TGiNumberDisplay configured for the "ad_hpasc1" texture (64x64, 16x18 glyphs, 4 columns). */
class AdvDigitFontLoader {
  public:
    AdvDigitFontLoader();

    /* Forwards to Load(). */
    bool Initialize();
    /* Forwards to Unload(). */
    bool Finalize();

    /* Loads "number.txd" with TextureManager::LoadTexDictionaryFile, allocates a TGiNumberDisplay
     * (requires allocation to succeed; dereferences m_font unconditionally after assignment), binds
     * texture "ad_hpasc1", and sets layout (64, 64, 16, 18, 4). Returns false without allocating if
     * LoadTexDictionaryFile returns null; otherwise returns true even if FindTexture or SetupGlyphs
     * returns false (a usable font requires "ad_hpasc1" to exist in "number.txd" and both setup
     * calls to succeed). Calling again without Unload() overwrites m_txd without releasing the
     * previous dictionary. */
    bool Load();
    /* Resets m_font and releases m_txd via RasterCacheDestroyTexDictionary if non-null, clearing
     * m_txd. Always returns true. Because TGiNumberDisplay borrows its texture and raster from
     * m_txd and the implicit destructor only destroys m_font, callers must unload explicitly
     * before dropping a loaded owner and must stop drawing through any retained copy of m_font
     * before unload releases m_txd. */
    bool Unload();

    /* 0x0 */ boost::shared_ptr<TGiNumberDisplay> m_font;
    /* 0x8 */ RwTexDictionary *m_txd;
};
CHECK_SIZEOF(AdvDigitFontLoader, 0xC);

#endif
