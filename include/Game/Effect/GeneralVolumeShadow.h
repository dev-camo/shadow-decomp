#ifndef GAME_EFFECT_GENERALVOLUMESHADOW_H
#define GAME_EFFECT_GENERALVOLUMESHADOW_H

#include "layout_check.h"

struct RwRGBA;

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* SonicteamUSA::System::Effect::GeneralVolumeShadow (class name from RTTI in the RC1 prototype
 * (disc ID GUPP8P); the retail builds keep no trace of it). The volume-shadow manager of
 * EffectVolumeShadowUSA.cpp keeps a list of these and uses them through GeneralVolumeShadowBase.
 * The prototype links no object of either class (it has no virtual table for them), so their
 * virtual functions are known only from the two slots that the manager calls; the five slots before
 * those are unknown, and whether they belong to this class or to GeneralVolumeShadowBase is not
 * known either. */
class GeneralVolumeShadow {
  public:
    virtual void UnkSlot0();
    virtual void UnkSlot1();
    virtual void UnkSlot2();
    virtual void UnkSlot3();
    virtual void UnkSlot4();
};

/* SonicteamUSA::System::Effect::GeneralVolumeShadowBase (class name and its base
 * GeneralVolumeShadow from the RC1 prototype's RTTI: despite the names, this class derives from
 * GeneralVolumeShadow). Member names are inferred from the manager's use. */
class GeneralVolumeShadowBase : public GeneralVolumeShadow {
  public:
    /* Draws the shadow volume (slot 0x1C): the manager calls it once in each of its two passes,
     * inside an update of the effect camera. */
    virtual void Render();
    /* Sets the colour the shadow is drawn with (slot 0x20): the manager passes the colour it
     * builds from its parameters before the passes. */
    virtual void SetColor(const RwRGBA &color);

    /* When set, the manager removes the shadow from its list instead of drawing it. */
    /* 0x04 */ bool m_finished;
};
CHECK_OFFSETOF(GeneralVolumeShadowBase, m_finished, 0x4);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
