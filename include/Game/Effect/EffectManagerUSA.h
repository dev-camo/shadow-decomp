#ifndef GAME_EFFECT_EFFECTMANAGERUSA_H
#define GAME_EFFECT_EFFECTMANAGERUSA_H

#include "Game/Effect/EffectManagerRW3.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Defined in VolumeShadowParam.h. */
struct VolumeShadowParam;
class VolumeShadowManager;

/* SonicteamUSA::System::Effect::EffectManagerUSA (class name and bases from RTTI): vtable
 * 0x8051CA58, whose destructor slot holds an out-of-line copy (0x80028C3C) of the inline destructor
 * that Effect::PJS::EffectManagerPJS's destructor expands. Its constructor is inline too. Of its
 * virtual functions only the two RW3 slots it overrides are declared (implementations 0x80028BA4
 * and 0x80027770). Neither the constructor nor the destructor touches the volume-shadow manager at
 * 0x54; only the functions that the RC1 prototype (disc ID GUPP8P) keeps create and destroy it. */
class EffectManagerUSA : public ::Effect::RW3::EffectManagerRW3 {
  public:
    EffectManagerUSA() {}
    virtual ~EffectManagerUSA() {}
    /* Declared before CreateElement: this makes DrawVolumeShadow, which is defined with the
     * class's other out-of-line members, the first non-inline virtual function, so the vtable and
     * RTTI are emitted in that file (USA (GUPE8P) 0x8051CA58) and not in CreateElement's. Both are
     * overrides, so the order leaves the vtable layout unchanged. */
    virtual void DrawVolumeShadow(RpClump *clump, bool add, int overlapMax, const RwRGBA &color);
    virtual ::Effect::System::EffectElement *
    CreateElement(::Effect::System::EffectElementDefinition *definition,
                  ::Effect::System::EffectLaunchInfo *info);
    /* Returns the volume-shadow parameters, or a default-constructed record when there is no
     * volume-shadow manager. */
    VolumeShadowParam GetVolumeShadowParam();
    /* Sets the volume-shadow parameters; does nothing when there is no volume-shadow manager. */
    void SetVolumeShadowParam(const VolumeShadowParam &parameters);
    /* The volume-shadow manager's lifetime and drawing. Only the RC1 prototype keeps these three
     * (its 0x80028EA0, 0x80028ECC and 0x80028F10); the retail builds strip them. Names inferred. */
    void RenderVolumeShadows();
    void DestroyVolumeShadows();
    void CreateVolumeShadows();

    /* The seven render passes, one per effect draw task, each rendering one group (names inferred
     * from the task classes that call them, EffectDrawOpaqTask through EffectDrawShimmerTask). */
    void DrawOpaq();
    void DrawPunch();
    void DrawTrans();
    void DrawAdd();
    void DrawSub();
    /* Renders RENDER_GROUP_GLARE inside an update of the effect system's camera; does nothing
     * unless the effect system is an EffectSystemUSA and the camera update begins. */
    void DrawGlare();
    void DrawShimmer();

    /* Created by CreateVolumeShadows, deleted and cleared by DestroyVolumeShadows. The constructor
     * does not set it; what clears it before the first test is not recovered. */
    /* 0x54 */ VolumeShadowManager *m_volumeShadows;

  private:
    EffectManagerUSA(const EffectManagerUSA &);
    EffectManagerUSA &operator=(const EffectManagerUSA &);
};
CHECK_SIZEOF_GC(EffectManagerUSA, 0x58);
/* PS2 release (SLUS_212.61): SetVolumeShadowParam (0x4839D8) loads m_volumeShadows from 0x4C, and
 * EffectManagerPJS's RTTI base list (offset word at 0x8073B4) places Singleton at offset 0x50. */
CHECK_OFFSETOF_PS2(EffectManagerUSA, m_volumeShadows, 0x4C);
CHECK_SIZEOF_PS2(EffectManagerUSA, 0x50);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
