#ifndef GAME_EFFECTPARTICLE3DRW3_H
#define GAME_EFFECTPARTICLE3DRW3_H

#include "Game/EffectParticle.h"
#include "rw/rwcore.h"
#include "layout_check.h"

struct RpClump;
struct RwTexture;
struct RpWorld;

namespace Effect {
namespace System {
struct EffectParticle3DDefinition;
}
namespace RW3 {

/* Per-particle render storage for EffectParticle3DRW3 (struct and member names inferred from the
 * vertex and clump operations). */
struct EffectParticle3DRW3Data {
    /* 0x00 */ RwIm3DVertex vertices[4];
    /* 0x90 */ RpClump *clump;
    /* 0x94 */ unsigned char inWorld;
};
CHECK_SIZEOF(EffectParticle3DRW3Data, 0x98);

/* Class/base names come from RTTI. Method roles, member names/types and parameter qualifiers
 * are inferred from their users. */
class EffectParticle3DRW3 : public System::EffectParticle {
  public:
    EffectParticle3DRW3(System::EffectParticle3DDefinition *definition,
                        System::EffectLaunchInfo *info, System::EffectManager *manager);
    virtual ~EffectParticle3DRW3();
    virtual void Update(float deltaTime);
    virtual void Render();

    /* 0x13C */ EffectParticle3DRW3Data *m_particles;
    /* 0x140 */ RpClump *m_clump;     // Borrowed template for the per-particle clones.
    /* 0x144 */ RwTexture *m_texture; // Borrowed.
    /* 0x148 */ RpWorld *m_world;     // Borrowed.
    /* 0x14C */ Vector3 m_corners[4];
};
CHECK_SIZEOF(EffectParticle3DRW3, 0x17C);

} // namespace RW3
} // namespace Effect

#endif
