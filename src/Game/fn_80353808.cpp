/* Digit-font loader/unloader (USA (GUPE8P) 0x80353808..0x80353AE8; original file name unknown).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/fn_80353808.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "Game/UnkObject_80014534.h"

UnkDigitFontLoader_80353AB0::UnkDigitFontLoader_80353AB0() : m_font(), m_txd(0) {}

bool UnkDigitFontLoader_80353AB0::fn_80353A90() {
    return fn_803538BC();
}

bool UnkDigitFontLoader_80353AB0::fn_80353A70() {
    return fn_80353808();
}

bool UnkDigitFontLoader_80353AB0::fn_803538BC() {
    m_txd = fn_80039650(UnkObjectSingleton_80014534::Instance(), "number.txd");
    if (m_txd == 0) {
        return false;
    }
    m_font = boost::shared_ptr<TGiNumberDisplay>(new TGiNumberDisplay());
    m_font->fn_800BCEA8(m_txd, "ad_hpasc1");
    m_font->fn_800BCC54(64, 64, 16, 18, 4);
    return true;
}

bool UnkDigitFontLoader_80353AB0::fn_80353808() {
    m_font.reset();
    if (m_txd != 0) {
        fn_802E0600(m_txd);
        m_txd = 0;
    }
    return true;
}
