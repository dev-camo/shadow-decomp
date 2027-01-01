#ifndef GAME_ENEMY_FLYERCOMMONBASE_H
#define GAME_ENEMY_FLYERCOMMONBASE_H

#include "Game/Enemy/EnemyFlyerCommon.h"
#include "Game/Enemy/EnemySetData.h"
#include "Game/Enemy/EnemyPath.h"
#include "layout_check.h"

/* Placement parameters of the flying enemies (type name inferred): the common enemy block followed
 * by the entries that the parameter tables of all three have. The constructor stores the defaults
 * of those tables. */
struct FlyerSetData : public EnemySetData {
    FlyerSetData()
        : appearType(0), actionType(0), directionOrPath(0), floatWidth(0.0f), attackStart(0.4f),
          attackEnd(0.6f), pathMirror(0) {}

    /* 0x1C */ int appearType; /* a FlyerCommonBase::AppearType */
    /* 0x20 */ int actionType; /* each enemy has its own ActionType */
    /* The tables have no name for this entry. The labels of the E3 2005 prototype (G9SJ8P) show
     * that its meaning depends on appearType: with APPEAR_FLOAT it is a FloatDirection ("Dir :
     * LR"), with APPEAR_PATH the number of the path in EnemyPath.one, 0 to 8 ("Path %d"). */
    /* 0x24 */ int directionOrPath;
    /* 0x28 */ float floatWidth;
    /* The section of the path on which the enemy attacks, in parts of the path's length. */
    /* 0x2C */ float attackStart;
    /* 0x30 */ float attackEnd;
    /* 0x34 */ int pathMirror;
};
CHECK_SIZEOF(FlyerSetData, 0x38);

/* Original RTTI name. What BkWingLargeBase, BkWingSmallBase and GunBeetleBase share: an enemy that
 * floats at its place or follows a path. It overrides EnemyStatusCommon::CheckAppearance and adds
 * five virtual functions, whose return types follow the implementations here. All names of members
 * and functions are inferred. */
class FlyerCommonBase : public EnemyFlyerCommon {
  public:
    /* The values of FlyerSetData::appearType, named after the labels of the E3 2005 prototype
     * (G9SJ8P), "AppearType : FLOAT" and "AppearType : PATH" (0x804281AC and 0x804281C0). */
    enum AppearType { APPEAR_FLOAT = 0, APPEAR_PATH = 1 };

    /* The direction in which a floating enemy swings, the side that it goes to first in front. The
     * prototype has the labels "Dir : LR", "UD", "RL" and "DU" (0x80428200 to 0x80428224). It is an
     * enumeration because the PS2 release (SLUS-21261) stores it as one byte (0x422704). */
    enum FloatDirection {
        FLOAT_LEFT_RIGHT = 0,
        FLOAT_UP_DOWN = 1,
        FLOAT_RIGHT_LEFT = 2,
        FLOAT_DOWN_UP = 3
    };

    /* The values of m_pathState. */
    enum PathState {
        PATH_STATE_FOLLOW = 0,
        PATH_STATE_LEAVE = 1 /* past the end: straight on in the last direction */
    };

    /* Defined in the class: the original's copy (0x80190800, USA) is among the inline copies in
     * BkWingLarge's file. */
    FlyerCommonBase(EnemyKind kind) : EnemyFlyerCommon(kind), m_movingOnPath(false) {
        m_floatDirection = FLOAT_LEFT_RIGHT;
        m_floatWidth = 0.0f;
        m_pathSpeed = 0.0f;
        m_pathDistance = 0.0f;
        m_attackStart = -1.0f;
        m_attackEnd = -1.0f;
        m_attackDuration = 0.0f;
        m_rotationBlend = 0.0f;
        m_rotationBlendRate = 0.0f;
    }
    /* Defined in the class: the original emits FlyerCommonBase's vtable and type records with
     * CheckAppearance in the file at 0x80193434, while the destructor's copy (0x8019055C) is among
     * the inline copies in BkWingLarge.cpp. */
    virtual ~FlyerCommonBase() {}
    virtual void CheckAppearance();
    // The five in-class slots have copies in FlyerCommonAI (USA 0x80183A58, 0x80183AC4,
    // 0x80183ACC, 0x80183AD4 and 0x80183EB4), behind the functions there that call them.
    /* Whether the enemy follows a path (APPEAR_PATH) and does not float. */
    virtual bool FollowsPath() {
        return false;
    }
    /* Whether it attacks: a floating enemy a target that comes into its boundary, one on a path on
     * the section from m_attackStart to m_attackEnd. */
    virtual bool CanAttack() {
        return false;
    }
    /* The speed of the swing of a floating enemy. */
    virtual float GetFloatSpeed() {
        return 20.0f;
    }
    virtual void StartAttack() {}
    virtual void StopAttack() {}

    /* Takes over the placement parameters: loads the path and puts the enemy on its beginning, or
     * sets the direction and the width of the swing. The pointer is not to const: the original
     * loads attackStart and attackEnd again after its stores to m_attackStart and m_attackEnd,
     * which this compiler does for a pointer to non-const data only (measured: with a pointer to
     * const, this function has 88 words and omits the two reloads; with this pointer it has the
     * original's 90). */
    void ApplySetData(FlyerSetData *setData);
    /* Stores the place on the path at which the attack section ends in position. Its only caller
     * (0x80181CA0, USA) ignores any result, so it returns nothing (inferred). */
    void GetAttackEndPosition(Vector3 *position);
    /* Moves the enemy along its path for dt seconds. The two states MoveOnPath, FlyerCommonAI's and
     * BkWingSmallAI's, call it in every update. */
    void MoveOnPath(float dt);
    /* Whether the enemy attacks and is on the attack section of its path. */
    bool IsInAttackSection();
    /* The time that the enemy needs for the attack section, 0 when it does not follow a path or
     * does not attack. Defined in the class: the DOL keeps the FlyerCommonAI file's copy
     * (0x80183A5C, USA) among the copies behind its one caller, the path state's Update. */
    float GetAttackDuration() {
        if (FollowsPath() && CanAttack()) {
            return m_attackDuration;
        }
        return 0.0f;
    }
    /* The width of the floating state's swing.
     *
     * Matching workaround: the function and its name are inferred, and no release has a copy. The
     * floating state stores the stepped offset and compares it with the width in one condition.
     * There the original does not read the AI's pointer again after the store (USA (GUPE8P)
     * 0x80183CC0 and 0x80183CEC), which the compiler does with m_floatWidth itself in its place. A
     * local copy of that pointer matches as well, but the North American Xbox release reads it
     * again (0x12F08E and 0x12F0B5). Revisit if a copy turns up. */
    float GetFloatWidth() const {
        return m_floatWidth;
    }

    /* 0x268 */ EnemyPath m_path;
    /* Nothing reads or writes it. It is a member of this class and not the end of EnemyPath: in the
     * PS2 release (SLUS-21261), where the vector at the end of EnemyPath starts at a multiple of 16
     * bytes, it lies behind the padded size of that class (at 0x390, with the path at 0x320). */
    /* 0x2D4 */ unsigned char field_0x2D4[0x2D8 - 0x2D4];
    /* For an enemy that floats: the direction of its swing, and how far it swings to each side. */
    /* 0x2D8 */ FloatDirection m_floatDirection;
    /* 0x2DC */ float m_floatWidth;
    /* The other members are for an enemy that follows a path. Its speed is GetMoveSpeed times the
     * placement's moveSpeedRatio, its distance the way from the beginning of the path so far. */
    /* 0x2E0 */ float m_pathSpeed;
    /* 0x2E4 */ float m_pathDistance;
    /* The attack section, as distances from the beginning of the path; -1 without one. */
    /* 0x2E8 */ float m_attackStart;
    /* 0x2EC */ float m_attackEnd;
    /* 0x2F0 */ float m_attackDuration; /* in seconds; 1 when m_pathSpeed is not above 0.1 */
    /* 0x2F4 */ int m_pathState;        /* a PathState */
    /* The part of its own rotation that the enemy keeps while it turns into the direction of the
     * path: 1 when the path state begins and on the attack section, then it falls by the rate per
     * second. */
    /* 0x2F8 */ float m_rotationBlend;
    /* 0x2FC */ float m_rotationBlendRate;
    /* The step towards the current place on the path; when the enemy leaves the path, its
     * direction. */
    /* 0x300 */ Vector3 m_pathMovement;
    /* 0x30C */ bool m_movingOnPath; /* set while FlyerCommonAI's path state is active */
};
CHECK_OFFSETOF_GC(FlyerCommonBase, m_path, 0x268);
CHECK_OFFSETOF_GC(FlyerCommonBase, field_0x2D4, 0x2D4);
CHECK_OFFSETOF_GC(FlyerCommonBase, m_floatDirection, 0x2D8);
CHECK_OFFSETOF_GC(FlyerCommonBase, m_floatWidth, 0x2DC);
CHECK_OFFSETOF_GC(FlyerCommonBase, m_pathSpeed, 0x2E0);
CHECK_OFFSETOF_GC(FlyerCommonBase, m_pathDistance, 0x2E4);
CHECK_OFFSETOF_GC(FlyerCommonBase, m_attackStart, 0x2E8);
CHECK_OFFSETOF_GC(FlyerCommonBase, m_attackEnd, 0x2EC);
CHECK_OFFSETOF_GC(FlyerCommonBase, m_attackDuration, 0x2F0);
CHECK_OFFSETOF_GC(FlyerCommonBase, m_pathState, 0x2F4);
CHECK_OFFSETOF_GC(FlyerCommonBase, m_rotationBlend, 0x2F8);
CHECK_OFFSETOF_GC(FlyerCommonBase, m_rotationBlendRate, 0x2FC);
CHECK_OFFSETOF_GC(FlyerCommonBase, m_pathMovement, 0x300);
CHECK_OFFSETOF_GC(FlyerCommonBase, m_movingOnPath, 0x30C);
CHECK_SIZEOF_GC(FlyerCommonBase, 0x314);

#endif
