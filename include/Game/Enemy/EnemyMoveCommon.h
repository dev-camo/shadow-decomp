#ifndef GAME_ENEMY_ENEMYMOVECOMMON_H
#define GAME_ENEMY_ENEMYMOVECOMMON_H

#include "Game/Enemy/EnemyMoveFunc.h"
#include "Game/Enemy/EnemyReferer.h"
#include "Game/Enemy/EnemyWallProbe.h"
#include "layout_check.h"

/* Original RTTI name. Method and field names inferred. The virtual EnemyReferer base
 * is at 0x64, with its compiler link at 0x4. */
class EnemyMoveCommon : public virtual EnemyReferer, public EnemyMoveFunc {
  public:
    EnemyMoveCommon();

    virtual void SetupMovement();
    virtual void UpdateMovement(float deltaTime);
    virtual bool IsOnDeadlyGround() {
        return m_onDeadlyGround;
    }
    virtual bool IsOverDeadlyGround() {
        return m_overDeadlyGround;
    }
    // Gaps of less than five units still count as ground contact.
    virtual bool IsOnGround();
    virtual bool IsTouchingWall();
    virtual float GetGroundHeight() {
        return m_groundHeight;
    }
    virtual unsigned int GetGroundKind() {
        return m_groundKind;
    }
    virtual const Vector3 *GetGroundNormal() {
        return &m_groundNormal;
    }
    virtual void StartKnockback();

    Vector3 UpdateKnockback(float deltaTime);

    /* The PS2 release (SLUS-21261) calls this setter at 0x420B60 when constructing a flyer.
     * It stores a byte at 0x420C44. The name is inferred. */
    void SetWallCheckEnabled(bool enabled) {
        m_wallCheckEnabled = enabled;
    }

    /* 0x08 */ EnemyWallProbe m_wallProbe;
    /* 0x2C */ Vector3 m_nextPosition;
    /* Distance above the surface before subtracting the ground probe offset. */
    /* 0x38 */ float m_heightAboveGround;
    /* 0x3C */ float m_groundHeight;
    /* 0x40 */ Vector3 m_groundNormal;
    /* 0x4C */ unsigned int m_groundKind; /* High four bits of the range flags, or 15 on a miss. */
    /* 0x50 */ Vector3 m_knockbackVelocity;
    /* 0x5C */ bool m_wallCheckEnabled;
    /* 0x5D */ bool m_knockbackActive;
    /* 0x5E */ bool m_firstKnockbackFrame;
    /* 0x5F */ bool m_onDeadlyGround;
    /* 0x60 */ bool m_overDeadlyGround;
};
CHECK_SIZEOF_GC(EnemyMoveCommon, 0x68);

#endif
