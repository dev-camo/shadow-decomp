#ifndef GAME_ENEMYWALKERCOMMON_H
#define GAME_ENEMYWALKERCOMMON_H

#include "Game/TEnemyCommonBase.h"
#include "Game/CollisionEffect.h"
#include "Game/EnemyDispCommon.h"
#include "Game/EnemyMoveWalker.h"
#include "Game/TEnemySetBase.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* Original RTTI name. Adds the display (0x1A8), walking movement (0x1E8) and set (0x250)
 * components and the CollisionEffect at 0x268. Its vtable replaces EnemyDispCommon's slot 0x10
 * (fn_8019B3A8) and adds no slots of its own.
 * All of its functions are inline: the DOL has one copy of each, in the first file that calls it.
 * The constructor, the destructor and the vtable's thunks are in BkSoldier's file (0x8018EE90,
 * 0x8018E82C and 0x8018FAC8, USA (GUPE8P)), the other four in EggPawn's. There fn_8017CA2C stands
 * behind its caller, and fn_8017CBAC, fn_8017CC40 and fn_8019B3A8 (0x8017CC7C) stand behind
 * EggPawnBase's fn_8019B3A8 in the reverse order of its calls, which is where this compiler puts
 * the copies of inline functions. */
class EnemyWalkerCommon : public TEnemyCommonBase,
                          public EnemyDispCommon,
                          public EnemyMoveWalker,
                          public TEnemySetBase {
  public:
    EnemyWalkerCommon(UnkEnemyKind kind) : TEnemyCommonBase(kind) {
        m_enemy = this;
        m_display = this;
        m_movement = this;
        m_set = this;
        field_0x268 = boost::shared_ptr<CollisionEffect>(new CollisionEffect);
    }
    virtual ~EnemyWalkerCommon() {}
    /* Runs EnemyDispCommon's slot first; then, when status slot 0x40 returns false and field_0x268
     * holds an object, passes dt to that object. */
    virtual void fn_8019B3A8(float dt) {
        EnemyDispCommon::fn_8019B3A8(dt);
        if (!fn_8017B728() && field_0x268) {
            field_0x268->fn_80344528(dt);
        }
    }

    /* fn_8017CA2C and fn_8017CBAC pass the object at field_0x268, when there is one, the enemy's
     * position (fn_8017C690), the vector that slot 0x30 of the enemy's movement component returns,
     * 0 and the word that its slot 0x2C returns. */
    void fn_8017CA2C() {
        if (field_0x268) {
            field_0x268->fn_80344504(fn_8017C690(this), m_enemy->m_movement->fn_8017CAC8(), 0,
                                     m_enemy->m_movement->fn_8017CAC0());
        }
    }
    void fn_8017CBAC() {
        if (field_0x268) {
            field_0x268->fn_803444E0(fn_8017C690(this), m_enemy->m_movement->fn_8017CAC8(), 0,
                                     m_enemy->m_movement->fn_8017CAC0());
        }
    }
    /* The result of the object's fn_803444B0, or false when field_0x268 is empty. const inferred:
     * the copy loads field_0x268 before it saves the link register; compiled with a non-const this
     * it saves the register first. */
    bool fn_8017CC40() const {
        if (field_0x268) {
            return field_0x268->fn_803444B0();
        }
        return false;
    }

    /* 0x268 */ boost::shared_ptr<CollisionEffect> field_0x268;
};
CHECK_SIZEOF(EnemyWalkerCommon, 0x274);

#endif
