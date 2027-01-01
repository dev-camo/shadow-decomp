#ifndef GAME_ENEMY_BKWINGLARGE_H
#define GAME_ENEMY_BKWINGLARGE_H

#include "Game/Enemy/AI/BkWingLargeAI.h"
#include "Game/Enemy/EnemyTemplate.h"
#include "Game/Enemy/FlyerCommonBase.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "layout_check.h"

class Task;
class SetAdapter;

/* BK_WINGLARGE adds the hexadecimal parameter "Type" to the common flyer
 * parameters. BkWingLargeBase copies 0x3C bytes. The type name is inferred. */
struct BkWingLargeSetData : public FlyerSetData {
    /* Defined in the class: the DOL keeps a copy (0x80190770 in USA (GUPE8P), 0x80190AE8 in Japan
     * (GUPJ8P), 0x80190B24 in PAL (GUPP8P)) after its only caller (0x80190714, USA), followed by
     * the weak copy of the shared constructor it calls. */
    BkWingLargeSetData() : type(0) {}

    /* The low nibble enables DeadToAirWing when nonzero. Bits 4-7 select
     * AirWing when zero and AirBolt otherwise, both for the model and the vehicle. */
    /* 0x38 */ unsigned int type;
};
CHECK_SIZEOF(BkWingLargeSetData, 0x3C);

/* Original RTTI name; EnemyTemplate<BkWingLargeBase, BkWingLargeAI> combines it with BkWingLargeAI,
 * whose constructor casts the enemy's display component to it. Its type record (base list
 * 0x8052E0E8, USA) places the shared EnemyReferer base, the last 4 bytes, at 0x368. */
class BkWingLargeBase : public FlyerCommonBase {
  public:
    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants like those of the other enemies. */
    static const int MOTION_WAIT = 0;
    static const int MOTION_ATTACK = 1;
    static const int MOTION_DAMAGE = 2;
    static const int MOTION_RESIST_VACUUM = 3;
    static const int MOTION_DEAD = 4;

    /* The values of FlyerSetData::actionType, named after the labels of the E3 2005 prototype
     * (G9SJ8P), "ActionType : NONE" and "ActionType : AIR_ATTACK" (0x804281D4 and 0x804281E8). */
    enum ActionType { ACTION_NONE = 0, ACTION_AIR_ATTACK = 1 };

    BkWingLargeBase();
    /* Stops the wing sound when it is playing. */
    virtual ~BkWingLargeBase();
    // Defined in the class: the DOL keeps the BkWingLargeAI file's copies (0x801815A8 and
    // 0x8018141C, USA), each after its first caller there.
    virtual bool FollowsPath() {
        return m_setData.appearType == APPEAR_PATH;
    }
    virtual bool CanAttack() {
        return m_setData.actionType == ACTION_AIR_ATTACK;
    }
    virtual void StartAttack();
    virtual void StopAttack();
    virtual ScoreId GetScoreId();
    /* Whether the dead enemy becomes a vehicle (the low four bits of the parameter Type). */
    virtual bool ShouldDeferDeathCount();
    virtual void CreateRender();
    virtual void UpdateDisplay(float dt);
    virtual void PlayAppearEffect();
    virtual int GetWaitMotion() const;
    virtual int GetMoveMotion();
    virtual int GetFallMotion();
    virtual int GetCautionMotion() const;
    virtual int GetAttackMotion();
    virtual int GetDamageMotion() const;
    virtual int GetDeadMotion() const;
    virtual void ResetFromSetData(SetAdapter *owner);
    virtual void LoadSetData(SetAdapter *owner);
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);
    virtual float GetGravity() const;

    /* 0x310 */ BkWingLargeSetData m_setData;
    /* 0x34C */ AudioLoopHandle m_wingSound; /* plays while m_movingOnPath is set */
};
CHECK_SIZEOF_GC(BkWingLargeBase, 0x36C);

class BkWingLarge : public EnemyTemplate<BkWingLargeBase, BkWingLargeAI> {
  public:
    BkWingLarge(Task *parent, SetAdapter *owner);
    virtual ~BkWingLarge();
    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF_GC(BkWingLarge, 0x430);
CHECK_SIZEOF_PS2(BkWingLarge, 0x520);

#endif
