#ifndef GAME_BKWINGSMALL_H
#define GAME_BKWINGSMALL_H

#include "Game/FlyerCommonBase.h"
#include "Game/BkWingSmallAI.h"
#include "Game/EnemyTemplate.h"
#include "layout_check.h"

class Task;
class SetAdapter;

/* BkWingSmallBase's placement parameters (placeholder type name): the shared flyer layout with no
 * additions; its own constructor only runs the shared one. */
struct UnkBkWingSmallSetData_80191BD0 : public UnkFlyerSetData_801907A8 {};
CHECK_SIZEOF(UnkBkWingSmallSetData_80191BD0, 0x38);

/* Original RTTI name. Method names are those of the classes that introduce them; the declaration
 * order of the overrides reached through secondary bases is the order of their entries appended to
 * the primary vtable. */
class BkWingSmallBase : public FlyerCommonBase {
  public:
    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants like those of the other enemies. */
    static const int MOTION_WAIT = 0;
    static const int MOTION_CAUTION = 1;
    static const int MOTION_ATTACK = 2;
    static const int MOTION_DAMAGE = 3;

    BkWingSmallBase();
    virtual ~BkWingSmallBase();
    // Defined in the class: the DOL keeps the BkWingSmallAI file's copy (0x80181F30, USA), which
    // follows the Attack state's Update, its first caller there in output order, and the other
    // copies emitted after it (both callers there go through the vtable).
    virtual bool fn_80183ACC() {
        return m_setData.appearType == 1;
    }
    virtual bool fn_80183AC4() {
        return m_setData.actionType == 1;
    }
    virtual void fn_80183AD4();
    virtual void fn_80183A58();
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);
    virtual void ResetFromSetData(SetAdapter *owner);
    virtual void LoadSetData(SetAdapter *owner);
    virtual ScoreId GetScoreId();
    virtual void CreateRender();
    virtual void UpdateDisplay(float dt);
    virtual void PlayAppearEffect();
    virtual void PlayDamageEffect(const Vector3 &position, const Vector3 &direction);
    virtual int GetWaitMotion() const;
    virtual int GetMoveMotion();
    virtual int GetFallMotion();
    virtual int GetCautionMotion() const;
    virtual int GetAttackMotion();
    virtual int GetDamageMotion() const;
    virtual int GetDeadMotion() const;

    /* Returns a constant 120.0f; its caller (0x80181CF4) is in the enemy AI code. */
    float fn_8019166C();

    /* 0x310 */ UnkBkWingSmallSetData_80191BD0 m_setData;
    /* 0x348 */ float field_0x348; // counts down by dt; reset to a random 8-12 when it expires
};
CHECK_SIZEOF(BkWingSmallBase, 0x350);

/* Original RTTI name: the BK_WINGSMALL gadget. */
class BkWingSmall : public EnemyTemplate<BkWingSmallBase, BkWingSmallAI> {
  public:
    BkWingSmall(Task *parent, SetAdapter *owner);
    virtual ~BkWingSmall();
    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF(BkWingSmall, 0x420);

#endif
