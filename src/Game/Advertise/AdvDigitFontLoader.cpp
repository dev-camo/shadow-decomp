/* Advertise-mode digit-font loader/unloader (USA (GUPE8P) 0x80353808..0x80353AE8; class, method
 * and file names inferred). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Advertise/AdvDigitFontLoader.h"
#include "Game/System/TextureManager.h"
#include "Game/System/RasterCache.h"

AdvDigitFontLoader::AdvDigitFontLoader() : m_font(), m_txd(0) {}

bool AdvDigitFontLoader::Initialize() {
    return Load();
}

bool AdvDigitFontLoader::Finalize() {
    return Unload();
}

bool AdvDigitFontLoader::Load() {
    m_txd = TextureManagerSingleton::Instance()->LoadTexDictionaryFile("number.txd");
    if (m_txd == 0) {
        return false;
    }
    m_font = boost::shared_ptr<TGiNumberDisplay>(new TGiNumberDisplay());
    m_font->FindTexture(m_txd, "ad_hpasc1");
    m_font->SetupGlyphs(64, 64, 16, 18, 4);
    return true;
}

bool AdvDigitFontLoader::Unload() {
    m_font.reset();
    if (m_txd) {
        RasterCacheDestroyTexDictionary(m_txd);
        m_txd = 0;
    }
    return true;
}
