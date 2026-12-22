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
 * (fn_8019B3A8) and adds no slots of its own. The EggPawn file defines fn_8019B3A8 and
 * fn_8017CA2C (0x8017CC7C and 0x8017CA2C, USA). */
class EnemyWalkerCommon : public TEnemyCommonBase,
                          public EnemyDispCommon,
                          public EnemyMoveWalker,
                          public TEnemySetBase {
  public:
    /* The original (0x8018EE90) also creates the CollisionEffect with new and stores it at
     * 0x268. */
    EnemyWalkerCommon(UnkEnemyKind kind);
    virtual ~EnemyWalkerCommon();
    /* The original (0x8017CC7C) runs EnemyDispCommon's slot first; then, when status slot 0x40
     * returns false and field_0x268 holds an object, it passes dt to that object (0x80344528). */
    virtual void fn_8019B3A8(float dt);

    /* When field_0x268 holds an object, pass it the enemy's position (fn_8017C690), the vector that
     * slot 0x30 of the enemy's movement component returns, 0 and the word that its slot 0x2C
     * returns (fn_80344504). */
    void fn_8017CA2C();
    /* fn_8017CBAC and fn_8017CC40 are inferred inline helpers. The DOL's calls to them go to the
     * copies in the EggPawn file (0x8017CBAC and 0x8017CC40, USA), between their first caller
     * there, EggPawnBase::fn_8019B3A8, and that caller's copy of EnemyDispFunc's fn_8017CC74, the
     * place where this compiler emits an inline function's out-of-line copy. Matching workaround:
     * plain definitions at that place in the file are emitted after the fn_8017CC74 copy instead
     * (measured). Revisit if a copy in another file is identified. The calls stay out of line
     * because, with the game's inline options this compiler calls an inline function out of
     * line when its body makes a further inline call (here the smart pointer's operator->).
     * fn_8017CBAC passes the same arguments to fn_803444E0. */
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
