#ifndef GAME_GUNBIGFOOTAI_H
#define GAME_GUNBIGFOOTAI_H

#include "Game/EnemyBaseAI.h"
#include "layout_check.h"

namespace GunBigfoot {

class GunBigfoot;

/* Original RTTI name. Replaces EnemyBaseAI slots 0x38, 0x3C and 0x48 and the destructor. */
class GunBigfootAI : public EnemyBaseAI {
  public:
    virtual ~GunBigfootAI();
    virtual void fn_8019D4D8();
    virtual void fn_8019D428();
    virtual void fn_8019D1C8();

  protected:
    /* Requires the enemy to be bound already: constructed as the most-derived class it zeroes the
     * virtual EnemyReferer's pointer (USA 0x80185CAC), then loads it (0x80185CDC) and dereferences
     * it without a null test (0x80185CE0). The EnemyTemplate<GunBigfoot, GunBigfootAI> composite
     * (0x802872D0) constructs its enemy part first (0x8028732C) and then this part in base mode
     * (0x80287338). */
    GunBigfootAI();

  public:
    // The constructor stores a dynamic_cast of the enemy's display component to GunBigfoot here
    // (member names below inferred from GunBigfootAI.cpp).
    /* 0x74 */ GunBigfoot *m_bigfoot;
    // The constructor sets the swing direction from bit 0 of m_enemy->m_registrationId.
    // WaitHovering reverses it when m_hoverSwingOffset passes m_bigfoot->m_setData.offsetY
    // or its negative.
    /* 0x78 */ bool m_hoverSwingDir;
    // Zero after construction; WaitHovering adds or subtracts 20.0f * field_0x20 from it, as
    // m_hoverSwingDir selects.
    /* 0x7C */ float m_hoverSwingOffset;

  private:
    // Reconstruction safeguard: a copy would keep the state holder's pointer to the original AI
    // (EnemyBaseAI's constructor passes it to fn_8019F16C at 0x8019EE7C-0x8019EE8C, which stores
    // it at 0x8019F180).
    GunBigfootAI(const GunBigfootAI &);
    GunBigfootAI &operator=(const GunBigfootAI &);
};
CHECK_SIZEOF(GunBigfootAI, 0x84);

} // namespace GunBigfoot

#endif
