#ifndef GAME_ENEMY_BKWINGSMALL_H
#define GAME_ENEMY_BKWINGSMALL_H

#include "Game/Enemy/FlyerCommonBase.h"
#include "Game/Enemy/AI/BkWingSmallAI.h"
#include "Game/Enemy/EnemyTemplate.h"
#include "layout_check.h"

class Task;
class SetAdapter;

/* BkWingSmallBase's placement parameters (type name inferred): the shared flyer layout with no
 * additions; its own constructor only runs the shared one. */
struct BkWingSmallSetData : public FlyerSetData {};
CHECK_SIZEOF(BkWingSmallSetData, 0x38);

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

    /* The values of FlyerSetData::actionType, named after the labels of the E3 2005 prototype
     * (G9SJ8P), "ActionType : NONE" and "ActionType : ATTACK" (0x804285BC and 0x804285D0). */
    enum ActionType { ACTION_NONE = 0, ACTION_ATTACK = 1 };

    BkWingSmallBase();
    virtual ~BkWingSmallBase();
    // Defined in the class: the DOL keeps the BkWingSmallAI file's copy (0x80181F30, USA), which
    // follows the Attack state's Update, its first caller there in output order, and the other
    // copies emitted after it (both callers there go through the vtable).
    virtual bool FollowsPath() {
        return m_setData.appearType == APPEAR_PATH;
    }
    virtual bool CanAttack() {
        return m_setData.actionType == ACTION_ATTACK;
    }
    virtual void StartAttack();
    virtual void StopAttack();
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

    /* The speed of the dive in the state Attack (name inferred). */
    float GetAttackSpeed();

    /* 0x310 */ BkWingSmallSetData m_setData;
    /* The time to the next SE_EN062_BKFVOICE1, 8 to 12 seconds. It runs while the target is inside
     * the enemy's boundary (name inferred). */
    /* 0x348 */ float m_voiceTimer;
};
CHECK_SIZEOF_GC(BkWingSmallBase, 0x350);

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
CHECK_SIZEOF_GC(BkWingSmall, 0x420);
CHECK_SIZEOF_PS2(BkWingSmall, 0x510);

#endif
