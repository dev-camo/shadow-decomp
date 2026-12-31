#ifndef GAME_EFFECT_EFFECTSYSTEM_H
#define GAME_EFFECT_EFFECTSYSTEM_H

#include "layout_check.h"

namespace Effect {
namespace System {

struct EffectPool;

/* Class name from RTTI; virtual method, static/pool method and member names are inferred from
 * their uses. The original interface has seven virtual methods and no virtual destructor.
 * SetPool, AllocFromPool and FreeToPool are member functions (they take this in ecx in the North
 * American Xbox release); SetInstance and GetInstance access the static instance beside them. */
class EffectSystem {
  public:
    virtual void Init(void *buffer, unsigned int size) = 0;
    virtual void *Finish() = 0;
    virtual void *Allocate(unsigned int size) throw() = 0;
    virtual void Free(void *block) = 0;
    virtual void Fill(void *destination, signed char value, unsigned int size) = 0;
    virtual void Copy(void *destination, const void *source, unsigned int size) = 0;
    virtual float Random() = 0;

    static void SetInstance(EffectSystem *system);
    static EffectSystem *GetInstance() throw();
    /* Changes the allocator's current pool and returns its previous pool (inferred). */
    EffectPool *SetPool(EffectPool *pool);
    void *AllocFromPool() throw();
    void FreeToPool(void *block);

    static EffectSystem *s_instance;

    /* 0x04 */ EffectPool *m_pool;
};
CHECK_SIZEOF(EffectSystem, 0x8);

} // namespace System
} // namespace Effect

#endif
