#ifndef GAME_EFFECT_VOLUMESHADOWPARAM_H
#define GAME_EFFECT_VOLUMESHADOWPARAM_H

#include "rw/rwcore.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* How the volume shadows are drawn. EffectGlobalParamUSA keeps two of these records. The name of
 * the type is inferred from the sister types of EffectScreenParamsRW3.h; those of the members
 * are the labels in the variable editor of the E3 2005 prototype (G9SJ8P), whose group
 * "VolumeShadow(General)" has Enable, Add, Overlap Max, R, G and B (0x8003AFC0-0x8003B118).
 *
 * The constructor is inline: its white constant precedes EffectManagerUSA::DrawVolumeShadow's in
 * .sdata2 (USA (GUPE8P) 0x805F19B0), so it was compiled before that file's first function, and its
 * out-of-line copy (0x8002893C) follows GetVolumeShadowParam, its first caller. */
struct VolumeShadowParam {
    VolumeShadowParam() : m_enable(false), m_add(false), m_overlapMax(8) {
        RwRGBA white = {0xFF, 0xFF, 0xFF, 0xFF};
        m_color = white;
    }

    /* 0x00 */ bool m_enable;
    /* The shadows' colour is added to the picture when set, otherwise subtracted from it. */
    /* 0x01 */ bool m_add;
    /* How many shadows may lie over each other: above 1, each is drawn with the grey level 0x100 /
     * m_overlapMax, as the RC1 prototype (disc ID GUPP8P) shows (EffectManagerUSA::EndVolumeShadows
     * makes up for it). */
    /* 0x04 */ int m_overlapMax;
    /* 0x08 */ RwRGBA m_color;
};
CHECK_SIZEOF(VolumeShadowParam, 0xC);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
