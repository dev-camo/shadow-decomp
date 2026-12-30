#ifndef GAME_EFFECTPARTICLERW3_H
#define GAME_EFFECTPARTICLERW3_H

#include "Game/EffectParticle.h"

struct RpAtomic;
struct RpWorld;
struct RwFrame;

namespace Effect {
namespace System {
struct EffectParticleDefinition;
}
namespace RW3 {

/* Class/base names come from RTTI. Method roles, member names/types and parameter qualifiers
 * are inferred from their users. */
class EffectParticleRW3 : public System::EffectParticle {
  public:
    EffectParticleRW3(System::EffectElementDefinition *definition, System::EffectLaunchInfo *info,
                      System::EffectManager *manager);
    virtual ~EffectParticleRW3();
    virtual void Update(float deltaTime);
    virtual void Render();

    /* 0x13C */ RpAtomic *m_atomic;
    /* 0x140 */ RwFrame *m_frame;
    /* Inferred from the sister classes: the effect draws m_atomic itself only while this is null,
     * as EffectParticle3DRW3 does with its clumps. Nothing sets it after the constructor. */
    /* 0x144 */ RpWorld *m_world;
};
CHECK_SIZEOF(EffectParticleRW3, 0x148);

} // namespace RW3
} // namespace Effect

#endif
