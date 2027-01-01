#ifndef GAME_EFFECT_EFFECTRAYEXECUNIT_H
#define GAME_EFFECT_EFFECTRAYEXECUNIT_H

#include "Game/Math/Geometry.h"
#include "Game/Effect/EffectSystem.h"
#include "layout_check.h"

namespace Effect {
namespace System {

class EffectCommandExec;
struct EffectCommandData;
struct EffectPool;
struct EffectRayDefinition;

/* Class name comes from RTTI; method/member names, signature types and qualifiers are inferred. */
class EffectRayExecUnit {
  public:
    EffectRayExecUnit(const EffectRayDefinition *definition, EffectPool *commandPool);
    virtual ~EffectRayExecUnit();

    void ParseCommands();
    /* Member function in the North American Xbox release (0x393330); name inferred. */
    void UpdateCommands(float deltaTime);

    /* The original allocation and constructor-cleanup paths use the current pool. */
    static void *operator new(size_t size) throw() {
        return EffectSystem::GetInstance()->AllocFromPool();
    }
    static void operator delete(void *block) {
        EffectSystem::GetInstance()->FreeToPool(block);
    }

    /* 0x04 */ Vector3 m_position;
    /* 0x10 */ Vector3 m_origin;
    /* 0x1C */ Vector3 m_velocity;
    /* 0x28 */ unsigned int m_flags;
    /* 0x2C */ float m_elapsed;
    /* 0x30 */ float m_length;
    /* 0x34 */ float m_width;
    /* 0x38 */ int m_color[3];
    /* 0x44 */ int m_alpha;
    /* 0x48 */ int m_topColor[3];
    /* 0x54 */ int m_topAlpha;
    /* 0x58 */ int m_lastColor[3];
    /* 0x64 */ int m_lastAlpha;
    /* 0x68 */ EffectRayExecUnit *m_prev;
    /* 0x6C */ EffectRayExecUnit *m_next;
    /* 0x70 */ const EffectCommandData *m_command;
    /* 0x74 */ EffectCommandExec *m_commandHead;
    /* 0x78 */ EffectCommandExec *m_commandTail;
    /* 0x7C */ EffectPool *m_commandPool;

  private:
    /* Reconstructed-interface limit: copying this node's owned command list is unrecovered. */
    EffectRayExecUnit(const EffectRayExecUnit &);
    EffectRayExecUnit &operator=(const EffectRayExecUnit &);
};
CHECK_SIZEOF_GC(EffectRayExecUnit, 0x80);

} // namespace System
} // namespace Effect

#endif
