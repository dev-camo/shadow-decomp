#ifndef GAME_ENEMY_AI_GUNBIGFOOTAI_H
#define GAME_ENEMY_AI_GUNBIGFOOTAI_H

#include "Game/Enemy/EnemyBaseAI.h"
#include "layout_check.h"

namespace GunBigfoot {

class GunBigfoot;

/* Original RTTI name. The appearance type determines the starting state. The current
 * hovering flag determines how Bigfoot waits and attacks. */
class GunBigfootAI : public EnemyBaseAI {
  public:
    virtual ~GunBigfootAI();
    virtual void OnStart();
    virtual void OnWait();
    virtual void OnAttack();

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
    // Starts at zero. WaitHovering adds or subtracts 20.0f * m_deltaTime according to
    // m_hoverSwingDir.
    /* 0x7C */ float m_hoverSwingOffset;

  private:
    // Copying is disabled for the same reason as in EnemyBaseAI.
    GunBigfootAI(const GunBigfootAI &);
    GunBigfootAI &operator=(const GunBigfootAI &);
};
CHECK_SIZEOF_GC(GunBigfootAI, 0x84);

} // namespace GunBigfoot

#endif
