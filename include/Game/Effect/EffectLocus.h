#ifndef GAME_EFFECT_EFFECTLOCUS_H
#define GAME_EFFECT_EFFECTLOCUS_H

#include "Game/Effect/EffectElement.h"
#include "layout_check.h"

namespace Effect {
namespace System {

class EffectCommandExec;
class EffectLocusExecUnit;
struct EffectCommandData;
struct EffectPool;

/* Class and base names come from RTTI; member and non-placeholder method names are inferred. */
class EffectLocus : public EffectElement {
  public:
    EffectLocus(EffectElementDefinition *definition, EffectLaunchInfo *info,
                EffectManager *manager);
    virtual ~EffectLocus();
    virtual void Update(float deltaTime);

    void EmitUnits(float deltaTime);
    void ParseCommands();

    /* 0xFC */ EffectLocusExecUnit *m_head;
    /* 0x100 */ EffectLocusExecUnit *m_tail;
    /* 0x104 */ EffectLocusExecUnit *m_previousUnit;
    /* 0x108 */ unsigned int m_commandFlags;
    /* Signed: EffectLocusRW3::BuildVertices tests (m_definitionFlags & EFFECT_DEF_LINK_TRANSFORM)
     * with cmpwi (USA (GUPE8P) 0x80439EE8). */
    /* 0x10C */ int m_definitionFlags;
    /* s32 (not int): EffectLocusRW3::BuildVertices keeps row - 1 and pointIndex + 1 in separate
     * registers through the int-to-long conversions that s32 members bring in. */
    /* 0x110 */ s32 m_capacity;
    /* 0x114 */ s32 m_unitCount;
    /* 0x118 */ s32 m_addedCount;
    /* 0x11C */ s32 m_removedCount;
    /* 0x120 */ s32 m_pointCount;
    /* 0x124 */ float m_interval;
    /* 0x128 */ float m_accumulatedTime;
    /* 0x12C */ int m_color[3];
    /* 0x138 */ int m_alpha;
    /* 0x13C */ int m_topColor[3];
    /* 0x148 */ int m_topAlpha;
    /* 0x14C */ int m_lastColor[3];
    /* 0x158 */ int m_lastAlpha;
    /* 0x15C */ const EffectCommandData *m_command;
    /* 0x160 */ EffectCommandExec *m_commandHead;
    /* 0x164 */ EffectCommandExec *m_commandTail;
    /* 0x168 */ EffectPool *m_commandPool;
    /* 0x16C */ EffectPool *m_nodePool;

  private:
    /* Member functions in the North American Xbox release (0x38CE80, 0x38E3E0, 0x38E550);
     * names inferred. */
    void UpdateCommands(float deltaTime);
    void DrainUnits(float deltaTime);
    void ExpireUnits(float deltaTime);
};
CHECK_SIZEOF_GC(EffectLocus, 0x170);

} // namespace System
} // namespace Effect

#endif
