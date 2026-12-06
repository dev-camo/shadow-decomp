#ifndef GAME_EFFECTSYSTEMUSA_H
#define GAME_EFFECTSYSTEMUSA_H

#include "Game/EffectSystemRW3.h"
#include "layout_check.h"

namespace Sonicteam {
namespace System {
class Heap;
}
} // namespace Sonicteam

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* SonicteamUSA::System::Effect::EffectSystemUSA (class and base names from RTTI): the effect
 * system's services on top of a Sonicteam::System::Heap over the buffer that Init receives. The
 * eight functions are defined in another file (USA (GUPE8P) 0x80028730-0x800288D8); the member
 * names are inferred from them. */
class EffectSystemUSA : public ::Effect::RW3::EffectSystemRW3 {
  public:
    virtual void Init(void *buffer, unsigned int size);
    virtual void *Finish();
    virtual void *Allocate(unsigned int size) throw();
    virtual void Free(void *block);
    virtual void Fill(void *destination, signed char value, unsigned int size);
    virtual void Copy(void *destination, const void *source, unsigned int size);
    virtual float Random();
    virtual RwCamera *GetCamera();

    /* 0x08 */ void *m_buffer;
    /* 0x0C */ Sonicteam::System::Heap *m_heap;
};
CHECK_SIZEOF(EffectSystemUSA, 0x10);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

namespace Effect {
namespace PJS {

/* Effect::PJS::EffectSystemPJS (class and base names from RTTI): the effect system that
 * fn_801E2234 creates. It adds no members (it is allocated with 0x10 bytes) and overrides
 * nothing: every slot of its virtual table holds EffectSystemUSA's function. */
class EffectSystemPJS : public SonicteamUSA::System::Effect::EffectSystemUSA {};
CHECK_SIZEOF(EffectSystemPJS, 0x10);

} // namespace PJS
} // namespace Effect

#endif
