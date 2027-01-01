#ifndef GAME_ENEMY_AI_BKGIANTAI_H
#define GAME_ENEMY_AI_BKGIANTAI_H

#include "Game/Enemy/EnemyBaseAI.h"
#include "layout_check.h"

namespace BkGiant {

class BkGiant;

/* Original RTTI name. Defined in BkGiantAI.cpp with its four states. OnGuard can
 * interrupt WaitFinishDamaged by unlocking the state machine first. */
class BkGiantAI : public EnemyBaseAI {
  public:
    virtual ~BkGiantAI();
    virtual void PreUpdate();
    virtual void OnStart();
    virtual void OnWait();
    virtual void OnAttack();
    virtual void OnGuard();

  protected:
    /* 0x8028EC8C, USA. Like GunBigfootAI's constructor, it requires the enemy to be bound
     * already: it reads the virtual EnemyReferer's enemy to fill m_giant. */
    BkGiantAI();

  public:
    // The constructor stores a dynamic_cast of the enemy's display component to BkGiant here (name
    // inferred).
    /* 0x74 */ BkGiant *m_giant;

  private:
    // Reconstruction safeguard, as in GunBigfootAI: a copy would keep the state holder's
    // pointer to the original AI.
    BkGiantAI(const BkGiantAI &);
    BkGiantAI &operator=(const BkGiantAI &);
};
CHECK_SIZEOF_GC(BkGiantAI, 0x7C);

} // namespace BkGiant

#endif
