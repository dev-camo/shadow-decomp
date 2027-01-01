#ifndef GAME_ENEMY_ENEMYWALKERCOMMON_H
#define GAME_ENEMY_ENEMYWALKERCOMMON_H

#include "Game/Enemy/EnemyCommonBase.h"
#include "Game/Collision/CollisionEffect.h"
#include "Game/Enemy/EnemyDispCommon.h"
#include "Game/Enemy/EnemyMoveWalker.h"
#include "Game/Enemy/EnemySetBase.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* Original RTTI name. Adds the display (0x1A8), walking movement (0x1E8) and set (0x250)
 * components and the CollisionEffect at 0x268. Its vtable replaces EnemyDispCommon's slot 0x10
 * (UpdateDisplay) and adds no slots of its own.
 * Each inline method survives in the first file that calls it. In USA (GUPE8P), BkSoldier
 * supplies the constructor, destructor and thunks (0x8018EE90, 0x8018E82C and 0x8018FAC8).
 * EggPawn supplies the other four. PlayFootstepEffect follows its caller. PlayDashEffect,
 * IsGroundEffectActive and UpdateDisplay (0x8017CC7C) follow EggPawnBase::UpdateDisplay in
 * reverse call order, where this compiler emits copies of inline functions. */
class EnemyWalkerCommon : public TEnemyCommonBase,
                          public EnemyDispCommon,
                          public EnemyMoveWalker,
                          public TEnemySetBase {
  public:
    EnemyWalkerCommon(EnemyKind kind) : TEnemyCommonBase(kind) {
        SetEnemy(this);
        SetDisplay(this);
        SetMovement(this);
        SetPlacement(this);
        m_groundEffect = boost::shared_ptr<CollisionEffect>(new CollisionEffect);
    }
    virtual ~EnemyWalkerCommon() {}
    /* Update the collision effect after the model unless the enemy is hidden. */
    virtual void UpdateDisplay(float dt) {
        EnemyDispCommon::UpdateDisplay(dt);
        if (!IsHidden() && m_groundEffect) {
            m_groundEffect->Update(dt);
        }
    }

    /* Both effects use the enemy's position and the normal and kind of the ground below it. */
    void PlayFootstepEffect() {
        if (m_groundEffect) {
            m_groundEffect->PlayOneShot(&GetPosition(), m_enemy->m_movement->GetGroundNormal(), 0,
                                        m_enemy->m_movement->GetGroundKind());
        }
    }
    void PlayDashEffect() {
        if (m_groundEffect) {
            m_groundEffect->PlayContinuous(&GetPosition(), m_enemy->m_movement->GetGroundNormal(),
                                           0, m_enemy->m_movement->GetGroundKind());
        }
    }
    /* With const, the compiler loads m_groundEffect before storing the return address
     * on the stack, as in the original. Without const it reverses those two instructions. */
    bool IsGroundEffectActive() const {
        if (m_groundEffect) {
            return m_groundEffect->IsActive();
        }
        return false;
    }

    /* 0x268 */ boost::shared_ptr<CollisionEffect> m_groundEffect;
};
CHECK_SIZEOF_GC(EnemyWalkerCommon, 0x274);

#endif
