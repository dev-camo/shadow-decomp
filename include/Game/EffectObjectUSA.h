#ifndef GAME_EFFECTOBJECTUSA_H
#define GAME_EFFECTOBJECTUSA_H

#include "Game/EffectObjectRW3.h"
#include "Game/fn_80027D5C.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* SonicteamUSA::System::Effect::EffectObjectUSA (class name and base from RTTI): an effect object
 * that loads its model from the resource file and keeps one material parameter record for it. */
class EffectObjectUSA : public ::Effect::RW3::EffectObjectRW3 {
  public:
    EffectObjectUSA(::Effect::System::UnkEffectElementData4 *definition,
                    ::Effect::System::EffectLaunchInfo *info,
                    ::Effect::System::EffectManager *manager);
    virtual ~EffectObjectUSA();
    virtual void Update(float deltaTime);

    /* Material parameters applied to m_clump with fn_80038198. */
    /* 0x134 */ Unk801A35ACParameters field_0x134;
};
CHECK_SIZEOF(EffectObjectUSA, 0x160);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
