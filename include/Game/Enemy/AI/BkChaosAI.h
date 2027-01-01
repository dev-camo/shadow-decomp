#ifndef GAME_ENEMY_AI_BKCHAOSAI_H
#define GAME_ENEMY_AI_BKCHAOSAI_H

#include "Game/Enemy/EnemyBaseAI.h"
#include "layout_check.h"

namespace BkChaos {

class BkChaos;

/* BkChaos::BkChaosAI (class name from RTTI): the AI half of the BK_CHAOS enemy, with the states
 * Wait, WaitChibi, Caution, AttackRolling and AttackStrech (RTTI names). The overrides are declared
 * in the order of their EnemyBaseAI slots. */
class BkChaosAI : public EnemyBaseAI {
  public:
    virtual ~BkChaosAI();
    virtual void OnCommand(CharCommand &command);
    virtual void OnStart();
    virtual void OnWait();
    virtual void OnCaution();
    virtual void OnAttack();
    virtual void OnDefeat();

  protected:
    /* Requires the enemy to be bound already, like BkNinjaAI's: the composite constructs its enemy
     * part first and then this part in base mode. */
    BkChaosAI();

  public:
    // The constructor stores a dynamic_cast to BkChaos here (name inferred).
    /* 0x74 */ BkChaos *m_chaos;

  private:
    // Reconstruction safeguard: a copy would keep the state holder's pointer to the original AI
    // (see BkWormAI).
    BkChaosAI(const BkChaosAI &);
    BkChaosAI &operator=(const BkChaosAI &);
};
CHECK_SIZEOF_GC(BkChaosAI, 0x7C);

} // namespace BkChaos

#endif
