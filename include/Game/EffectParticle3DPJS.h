#ifndef GAME_EFFECTPARTICLE3DPJS_H
#define GAME_EFFECTPARTICLE3DPJS_H

#include "Game/EffectParticle3DRW3.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct Unk801A35ACParameters;

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* SonicteamUSA::System::Effect::EffectParticle3DUSA (class name and base from RTTI). Its
 * constructor (USA (GUPE8P) 0x80028034) subtracts the base contribution of 0x17C from m_size and
 * adds 0x188, and zeroes field_0x180 and field_0x184; its destructor (0x80027FA0) deletes both
 * arrays with operator delete[]. */
class EffectParticle3DUSA : public ::Effect::RW3::EffectParticle3DRW3 {
  public:
    EffectParticle3DUSA(const ::Effect::System::UnkEffectElementData5 *definition,
                        ::Effect::System::EffectLaunchInfo *info,
                        ::Effect::System::EffectManager *manager);
    virtual ~EffectParticle3DUSA();
    virtual void Update(float deltaTime);

    /* Saves and restores EffectElement::field_0x30 in Update (0x80027F5C, 0x80027F78). */
    /* 0x17C */ int field_0x17C;
    /* Per-particle parameter array constructed with Unk801A35ACParameters (0x80028230-0x80028254)
     * and passed to fn_80038198 in Update (0x80027F0C). */
    /* 0x180 */ Unk801A35ACParameters *field_0x180;
    /* Per-particle byte array read with sign extension in Update (0x80027EF0-0x80027EF4). */
    /* 0x184 */ s8 *field_0x184;
};
CHECK_SIZEOF(EffectParticle3DUSA, 0x188);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

namespace Effect {
namespace PJS {

/* Effect::PJS::EffectParticle3DPJS (class name and base from RTTI). Adds no members;
 * EffectManagerPJS::CreateElement allocates 0x188 bytes (USA (GUPE8P) 0x801D0C28). */
class EffectParticle3DPJS : public SonicteamUSA::System::Effect::EffectParticle3DUSA {
  public:
    /* When ELEMENT_ACTIVE is set and m_clump is non-null with a non-zero fn_80169364(m_clump),
     * replaces m_world with the world table entry for fn_80169350(fn_80169364(m_clump)). */
    EffectParticle3DPJS(const System::UnkEffectElementData5 *definition,
                        System::EffectLaunchInfo *info, System::EffectManager *manager);
    virtual ~EffectParticle3DPJS();
};
CHECK_SIZEOF(EffectParticle3DPJS, 0x188);

} // namespace PJS
} // namespace Effect

#endif
