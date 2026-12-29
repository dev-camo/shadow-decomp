#ifndef GAME_BKWINGLARGE_H
#define GAME_BKWINGLARGE_H

#include "Game/BkWingLargeAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/FlyerCommonBase.h"
#include "Game/AudioLoopHandle.h"
#include "layout_check.h"

class Task;
class SetAdapter;

/* BK_WINGLARGE adds the hexadecimal parameter "Type" to the common flyer
 * parameters. BkWingLargeBase copies 0x3C bytes. The type name is inferred. */
struct BkWingLargeSetData : public UnkFlyerSetData_801907A8 {
    /* Defined in the class: the DOL keeps a copy (0x80190770 in USA (GUPE8P), 0x80190AE8 in Japan
     * (GUPJ8P), 0x80190B24 in PAL (GUPP8P)) after its only caller (0x80190714, USA), followed by
     * the weak copy of the shared constructor it calls. */
    BkWingLargeSetData() : type(0) {}

    /* The low nibble enables DeadToAirWing when nonzero. Bits 4-7 select
     * AirWing when zero and AirBolt otherwise, both for the model and the vehicle. */
    /* 0x38 */ unsigned int type;
};
CHECK_SIZEOF(BkWingLargeSetData, 0x3C);

/* Original RTTI name; EnemyTemplate<BkWingLargeBase, BkWingLargeAI> combines it with
 * BkWingLargeAI, whose constructor casts the enemy's display component to it. Only the destructor
 * and the members that BkWingLargeAI uses are declared; the rest of its storage is not classified.
 * Its type record (base list 0x8052E0E8, USA) places the shared EnemyReferer base, the last 4
 * bytes, at 0x368. */
class BkWingLargeBase : public FlyerCommonBase {
  public:
    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants like those of the other enemies. */
    static const int MOTION_WAIT = 0;
    static const int MOTION_ATTACK = 1;
    static const int MOTION_DAMAGE = 2;
    static const int MOTION_RESIST_VACUUM = 3;
    static const int MOTION_DEAD = 4;

    BkWingLargeBase();
    /* Stops the wing sound when it is playing. */
    virtual ~BkWingLargeBase();
    // Defined in the class: the DOL keeps the BkWingLargeAI file's copies (0x801815A8 and
    // 0x8018141C, USA), each after its first caller there.
    virtual bool fn_80183ACC() {
        return m_setData.appearType == 1;
    }
    virtual bool fn_80183AC4() {
        return m_setData.actionType == 1;
    }
    virtual void fn_80183AD4();
    virtual void fn_80183A58();
    virtual ScoreId GetScoreId();
    /* 1 when the low four bits of the placement word are set, else 0 (meaning unknown). */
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
    /* The wing sound, played while the byte at 0x30C is set. */
    /* 0x34C */ AudioLoopHandle m_wingSound;
};
CHECK_SIZEOF(BkWingLargeBase, 0x36C);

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
CHECK_SIZEOF(BkWingLarge, 0x430);

#endif
