#ifndef GAME_EFFECT_EFFECTPARTICLE_H
#define GAME_EFFECT_EFFECTPARTICLE_H

#include "Game/Effect/EffectElement.h"
#include "layout_check.h"

namespace Effect {
namespace System {

class EffectCommandExec;
struct EffectCommandData;
struct EffectPool;
struct EffectEmitterParam;
struct EffectParticleParam;
struct EffectParticleDefinition;
struct EffectParticle3DDefinition;

/* Class name comes from RTTI; method roles, member names/types and parameter qualifiers
 * are inferred from their users. */
class EffectParticleExecUnit {
  public:
    EffectParticleExecUnit(const EffectParticle3DDefinition *definition, EffectPool *commandPool);
    EffectParticleExecUnit(const EffectParticleDefinition *definition, EffectPool *commandPool);
    virtual ~EffectParticleExecUnit();

    void ParseCommands();
    /* Member function in the North American Xbox release (0x390860); name inferred. */
    void UpdateCommands(float deltaTime);

    /* The node allocation and constructor-cleanup paths use the allocator's current pool. */
    static void *operator new(size_t size) throw() {
        return EffectSystem::GetInstance()->AllocFromPool();
    }
    static void operator delete(void *block) {
        EffectSystem::GetInstance()->FreeToPool(block);
    }

    /* 0x04 */ Vector3 m_position;
    /* 0x10 */ Vector3 m_rotation;
    /* 0x1C */ Vector3 m_velocity;
    /* 0x28 */ Vector3 m_scale;
    /* Vector3 (z unused): the North American Xbox constructor (0x390690) calls
     * Vector3::Vector3(float, float, float) (0x1DBE0) on +0x34 with (0, 0, 0) and on +0x40 with
     * (1, 1, 1). */
    /* 0x34 */ Vector3 m_uvLower;
    /* 0x40 */ Vector3 m_uvUpper;
    /* 0x4C */ unsigned int m_flags;
    /* 0x50 */ float m_elapsed;
    /* Color/alpha executors update signed channels with 22 fractional bits; renderers
     * extract each channel byte with an unsigned shift. */
    /* 0x54 */ int m_color[4];
    /* 0x64 */ EffectParticleExecUnit *m_prev;
    /* 0x68 */ EffectParticleExecUnit *m_next;
    /* 0x6C */ const EffectCommandData *m_command;
    /* 0x70 */ EffectCommandExec *m_commandHead;
    /* 0x74 */ EffectCommandExec *m_commandTail;
    /* 0x78 */ EffectPool *m_commandPool;
};
CHECK_SIZEOF_GC(EffectParticleExecUnit, 0x7C);

/* Class/base names come from RTTI. Method roles, member names/types and parameter qualifiers
 * are inferred from their users. */
class EffectParticle : public EffectElement {
  public:
    EffectParticle(EffectElementDefinition *definition, EffectLaunchInfo *info,
                   EffectManager *manager);
    virtual ~EffectParticle();
    virtual void Update(float deltaTime);

    void UpdateParticles(float deltaTime);
    void EmitParticles(float deltaTime);
    void ParseCommands();

    /* 0xFC */ EffectParticleExecUnit *m_head;
    /* 0x100 */ EffectParticleExecUnit *m_tail;
    /* 0x104 */ unsigned int m_commandFlags;
    /* 0x108 */ unsigned int m_definitionFlags;
    /* 0x10C */ int m_maxCount;
    /* 0x110 */ int m_count;
    /* 0x114 */ float m_gravity;
    /* 0x118 */ float m_friction;
    /* 0x11C */ float m_genQuantity;
    /* Borrowed definition views have measured prefixes; full serialized extents are unknown. */
    /* 0x120 */ const EffectEmitterParam *m_emitterData;
    /* 0x124 */ const EffectParticleParam *m_particleData;
    /* 0x128 */ const EffectCommandData *m_command;
    /* 0x12C */ EffectCommandExec *m_commandHead;
    /* 0x130 */ EffectCommandExec *m_commandTail;
    /* 0x134 */ EffectPool *m_commandPool;
    /* 0x138 */ EffectPool *m_particlePool;

  private:
    /* Member function in the North American Xbox release (0x391770); name inferred. */
    void UpdateCommands(float deltaTime);
};
CHECK_SIZEOF_GC(EffectParticle, 0x13C);

} // namespace System
} // namespace Effect

#endif
