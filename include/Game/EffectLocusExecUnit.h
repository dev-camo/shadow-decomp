#ifndef GAME_EFFECTLOCUSEXECUNIT_H
#define GAME_EFFECTLOCUSEXECUNIT_H

#include "Game/fn_8040_vector_types.h"
#include "Game/EffectSystem.h"
#include "layout_check.h"

namespace Effect {
namespace System {

/* Class name comes from RTTI; member names are inferred from matrix and list operations. */
class EffectLocusExecUnit {
  public:
    EffectLocusExecUnit();
    virtual ~EffectLocusExecUnit();

    static void *operator new(unsigned long) throw() {
        return EffectSystem::GetInstance()->AllocFromPool();
    }

    static void operator delete(void *block) {
        EffectSystem::GetInstance()->FreeToPool(block);
    }

    /* 0x04 */ Matrix34 m_transform;
    /* 0x34 */ float m_age;
    /* 0x38 */ EffectLocusExecUnit *m_prev;
    /* 0x3C */ EffectLocusExecUnit *m_next;
};
CHECK_SIZEOF(EffectLocusExecUnit, 0x40);

} // namespace System
} // namespace Effect

#endif
