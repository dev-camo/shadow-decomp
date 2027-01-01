#ifndef GAME_ENEMY_AI_EGGSHADOWANDROIDAI_H
#define GAME_ENEMY_AI_EGGSHADOWANDROIDAI_H

#include "Game/Enemy/EnemyBaseAI.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace EggShadowAndroid {

class EggShadowAndroid;

/* EggShadowAndroid::EggShadowAndroidAI (class name from RTTI). OnStart selects Wait
 * for APPEAR_STAND and GoHome otherwise. OnWait always selects Wait. */
class EggShadowAndroidAI : public EnemyBaseAI {
  public:
    virtual ~EggShadowAndroidAI();
    /* An AnnounceAttackCommand for a homing attack stores its sender in m_target, marks the command
     * as received and starts the Jump state; every other command goes to EnemyBaseAI's handler. */
    virtual void OnCommand(CharCommand &command);
    /* Starts EnemyBaseAI's Wait state when the enemy's appearType is APPEAR_STAND, its GoHome
     * state otherwise. */
    virtual void OnStart();
    /* Starts EnemyBaseAI's Wait state. */
    virtual void OnWait();
    /* Starts the MissileAttack state. */
    virtual void OnAttack();

    /* In the PS2 release (SLUS-21261), Jump and RejectHoming call the getter at 0x555320
     * before checking whether the target has expired. It returns the address of the weak
     * pointer at 0x88 in that build. Name and const qualifiers inferred. */
    const boost::weak_ptr<CharInfo> &GetTarget() const {
        return m_target;
    }

  protected:
    /* Requires the enemy to be bound already, as BkWormAI's constructor does: it reads the
     * virtual EnemyReferer's pointer (USA (GUPE8P) 0x8029F264) and dereferences it without a null
     * test. */
    EggShadowAndroidAI();

  public:
    // The constructor (0x8029F218) stores a dynamic_cast to EggShadowAndroid here (name inferred).
    /* 0x74 */ EggShadowAndroid *m_android;
    /* The character that announced an attack (OnCommand). The RejectHoming and Jump states turn
     * the enemy toward it; the Jump state switches to RejectHoming when it is less than 5 above the
     * enemy and is in a homing attack (IsPlayerInHomingAttack; name inferred). */
    /* 0x78 */ boost::weak_ptr<CharInfo> m_target;

  private:
    // Reconstruction safeguard, as in BkWormAI: a copy would keep the state holder's pointer to
    // the original AI.
    EggShadowAndroidAI(const EggShadowAndroidAI &);
    EggShadowAndroidAI &operator=(const EggShadowAndroidAI &);
};
CHECK_SIZEOF_GC(EggShadowAndroidAI, 0x84);

} // namespace EggShadowAndroid

#endif
