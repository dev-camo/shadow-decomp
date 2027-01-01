#ifndef GAME_ENEMY_AI_BKNINJAAI_H
#define GAME_ENEMY_AI_BKNINJAAI_H

#include "Game/Enemy/EnemyBaseAI.h"
#include "layout_check.h"

namespace BkNinja {

class BkNinja;

/* BkNinja::BkNinjaAI (class name from RTTI). Warp and air saucer appearances use
 * WaitWarp for both OnStart and OnWait. Otherwise the ninja starts with GoHome. */
class BkNinjaAI : public EnemyBaseAI {
  public:
    virtual ~BkNinjaAI();
    virtual void OnStart();
    virtual void OnWait();
    virtual void OnAttack();

  protected:
    /* Requires the enemy to be bound already, like BkWormAI's: the composite constructs its enemy
     * part first and then this part in base mode. */
    BkNinjaAI();

  public:
    // The constructor stores a dynamic_cast to BkNinja here (name inferred).
    /* 0x74 */ BkNinja *m_ninja;
    // The shots fired in the current GunAttack: its Enter clears it, its Update counts each shot
    // and moves on to MoveDisappear when it reaches the set data's shoot count (name inferred).
    /* 0x78 */ int m_shotCount;

  private:
    // Reconstruction safeguard: a copy would keep the state holder's pointer to the original AI
    // (see BkWormAI).
    BkNinjaAI(const BkNinjaAI &);
    BkNinjaAI &operator=(const BkNinjaAI &);
};
CHECK_SIZEOF_GC(BkNinjaAI, 0x80);

} // namespace BkNinja

#endif
