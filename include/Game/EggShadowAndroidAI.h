#ifndef GAME_EGGSHADOWANDROIDAI_H
#define GAME_EGGSHADOWANDROIDAI_H

#include "Game/EnemyBaseAI.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace EggShadowAndroid {

class EggShadowAndroid;

/* EggShadowAndroid::EggShadowAndroidAI (class name from RTTI): the AI of the boss. Replaces the
 * destructor and EnemyBaseAI's fn_8019DC9C, fn_8019D4D8, fn_8019D428 and fn_8019D1C8 slots. */
class EggShadowAndroidAI : public EnemyBaseAI {
  public:
    virtual ~EggShadowAndroidAI();
    /* An AnnounceAttackCommand (id 0x16) whose field_0x1C is 0 stores its sender in m_target,
     * marks the command as received and starts the Jump state; every other command goes to
     * EnemyBaseAI's handler. */
    virtual void fn_8019DC9C(CharCommand &command);
    /* Starts EnemyBaseAI's Wait state when the enemy's appearType is APPEAR_STAND, its GoHome
     * state otherwise. */
    virtual void fn_8019D4D8();
    /* Starts EnemyBaseAI's Wait state. */
    virtual void fn_8019D428();
    /* Starts the MissileAttack state. */
    virtual void fn_8019D1C8();

  protected:
    /* Requires the enemy to be bound already, as BkWormAI's constructor does: it reads the
     * virtual EnemyReferer's pointer (USA (GUPE8P) 0x8029F264) and dereferences it without a null
     * test. */
    EggShadowAndroidAI();

  public:
    // The constructor (0x8029F218) stores a dynamic_cast to EggShadowAndroid here (name inferred).
    /* 0x74 */ EggShadowAndroid *m_android;
    /* The character that announced an attack (fn_8019DC9C). The RejectHoming and Jump states turn
     * the enemy toward it; the Jump state switches to RejectHoming when it is less than 5 above the
     * enemy and is in a homing attack (IsPlayerInHomingAttack; name inferred). */
    /* 0x78 */ boost::weak_ptr<CharInfo> m_target;

  private:
    // Reconstruction safeguard, as in BkWormAI: a copy would keep the state holder's pointer to
    // the original AI.
    EggShadowAndroidAI(const EggShadowAndroidAI &);
    EggShadowAndroidAI &operator=(const EggShadowAndroidAI &);
};
CHECK_SIZEOF(EggShadowAndroidAI, 0x84);

} // namespace EggShadowAndroid

#endif
