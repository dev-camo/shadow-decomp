#ifndef GAME_ENEMY_EGGPAWN_H
#define GAME_ENEMY_EGGPAWN_H

#include "Game/Enemy/EnemyWalker.h"
#include "Game/Enemy/AI/EggPawnAI.h"
// Before EnemyTemplate.h, for the original's function order (see WaitActParam).
#include "Game/Player/WaitActParam.h"
#include "Game/Enemy/EnemyTemplate.h"
#include "Game/Enemy/EnemySetData.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class EnemyShield;
class EnemyWeapon;
class Task;
class SetAdapter;

/* EggPawnBase's placement parameters (name inferred): the common enemy entries, then the
 * EGG_PAWN table's MoveSpeedRatio to Pos2_MoveSpeedRatio entries, named after the table. The
 * three positions 0 to 2 of the wait action each have an action time, action type and move speed
 * ratio. GetWaitActPosition adds the X and Z offsets of points 1 and 2 to the placement
 * position. */
struct EggPawnSetData : public EnemySetDataCommon {
    /* Repeats EnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in EggPawnBase's (see EnemySetData). */
    EggPawnSetData() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        haveShield = 0;
        weaponType = 0;
        appearType = 0;
        offsetPosX = 0.0f;
        offsetPosZ = 0.0f;
        offsetPosY = 0.0f;
        waitActMoveType = 0;
        pos0ActionTime = 3.0f;
        pos0ActionType = 0;
        pos0MoveSpeedRatio = 1.0f;
        pos1.x = 0.0f;
        pos1.z = 0.0f;
        pos1.actionTime = 3.0f;
        pos1.actionType = 0;
        pos1.moveSpeedRatio = 1.0f;
        pos2.x = 0.0f;
        pos2.z = 0.0f;
        pos2.actionTime = 3.0f;
        pos2.actionType = 0;
        pos2.moveSpeedRatio = 1.0f;
    }

    /* 0x18 */ float moveSpeedRatio;
    /* 0x1C */ int haveShield;
    /* 0x20 */ int weaponType; /* 0 to 3: NONE, AUTORIFLE, BAZOOKA, LANCE (the table's labels) */
    /* 0x24 */ int appearType; /* 0 to 3: WAIT_ACT, OFFSET, WARP, DASH */
    /* 0x28 */ float offsetPosX;
    /* 0x2C */ float offsetPosZ;
    /* 0x30 */ float offsetPosY;
    /* 0x34 */ int waitActMoveType; /* 0 to 3: STAND, LINEAR, TRIANGLE, RANDOM */
    /* 0x38 */ float pos0ActionTime;
    /* 0x3C */ int pos0ActionType; /* 0 to 2: NONE, ATTACK, HIDE */
    /* 0x40 */ float pos0MoveSpeedRatio;
    /* 0x44 */ WaitActPoint pos1;
    /* 0x58 */ WaitActPoint pos2;
};
CHECK_SIZEOF(EggPawnSetData, 0x6C);

/* Original RTTI name. The wait and dash methods override EnemyWalker's slots. The
 * overrides reached through secondary bases follow the order of their entries at
 * 0x258 to 0x2A0 in the USA (GUPE8P) primary vtable, 0x8052D034. */
class EggPawnBase : public EnemyWalker {
  public:
    // Inferred from the WeaponType and AppearType labels in EGG_PAWN.
    enum WeaponType { WEAPON_NONE = 0, WEAPON_AUTORIFLE = 1, WEAPON_BAZOOKA = 2, WEAPON_LANCE = 3 };
    enum AppearType { APPEAR_WAIT_ACT = 0, APPEAR_OFFSET = 1, APPEAR_WARP = 2, APPEAR_DASH = 3 };

    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants and not an enum because the original has no branch in the
     * functions that return one of two. The motions with GUN in their names are for the gun and the
     * bazooka, those with YARI (Japanese for spear) and TUKI (thrust) for the spear. Nothing asks
     * for number 16, which plays the waiting motion too. */
    static const int MOTION_MOVE = 0;
    static const int MOTION_MOVE_GUN = 1;
    static const int MOTION_MOVE_SHIELD = 2;
    static const int MOTION_MOVE_GUN_SHIELD = 3;
    static const int MOTION_DASH = 4;
    static const int MOTION_FALL = 5;
    static const int MOTION_WAIT = 6;
    static const int MOTION_WAIT_GUN = 7;
    static const int MOTION_WAIT_SHIELD = 8;
    static const int MOTION_WAIT_GUN_SHIELD = 9;
    static const int MOTION_GUN_ATTACK = 10;
    static const int MOTION_GUN_ATTACK_SHIELD = 11;
    static const int MOTION_YARI_ATTACK = 12;
    static const int MOTION_YARI_ATTACK_SHIELD = 13;
    static const int MOTION_TUKI_ATTACK = 14;
    static const int MOTION_GUARD = 15;
    static const int MOTION_DAMAGE_FRONT = 17;
    static const int MOTION_DAMAGE_BACK = 18;
    static const int MOTION_DEAD_FRONT = 19;
    static const int MOTION_DEAD_BACK = 20;

    EggPawnBase();
    virtual ~EggPawnBase();
    virtual void UpdateDisplay(float dt);
    virtual float GetWaitActMoveSpeedRatio(WaitActPointIndex index);
    virtual int GetWaitActType(WaitActPointIndex index);
    virtual float GetWaitActTime(WaitActPointIndex index);
    virtual Vector3 GetWaitActPosition(WaitActPointIndex index) const;
    virtual float GetRandomMoveRange() const;
    virtual int GetWaitActMotion(WaitActPointIndex index);
    virtual WaitActMoveType GetWaitActMoveType();
    virtual int GetDashMotion() const;
    virtual ScoreId GetScoreId();
    virtual void OnDeath();
    virtual void LoadSetData(SetAdapter *owner);
    virtual void ResetFromSetData(SetAdapter *owner);
    virtual void CheckAppearance();
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual int GetWaitMotion() const;
    virtual int GetMoveMotion();
    virtual int GetFallMotion();
    virtual int GetCautionMotion() const;
    virtual int GetAttackMotion();
    virtual int GetDamageMotion() const;
    virtual int GetGuardMotion();
    virtual int GetDeadMotion() const;
    virtual float GetMoveSpeed() const;
    virtual void SetupDisplay();
    virtual void CreateRender();
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);
    virtual void OnMotionEvent(EnemyMotionEventArg &event);

    bool HasShield() const;
    /* Index into s_weaponKinds. PS2 (SLUS-21261, 0x48F310) reads a byte from the 32-bit field.
     * The USA GameCube (GUPE8P, 0x8017C8BC) and North American Xbox releases (0x1409A0) read
     * the whole word. Name and return type inferred. */
    WeaponType GetWeaponType() const;
    AppearType GetAppearType() const;
    /* The shield (EGGSHIELD.DFF) attaches to pos_shield on the pawn. */
    boost::weak_ptr<EnemyShield> CreateShield();

    /* Set from HaveShield before the model is built. A hit that breaks the shield clears it. */
    /* 0x270 */ bool m_hasShield;
    /* 0x274 */ EggPawnSetData m_setData;
    /* 0x2E0 */ EnemyWeapon *m_weapon; /* created for a weapon type other than NONE */
    /* 0x2E4 */ boost::weak_ptr<EnemyShield> m_shield;
    /* WARP starts at 1. CheckAppearance subtracts the time step while the target is in range. */
    /* 0x2EC */ float m_appearDelay;
    /* Play the effect once if the first step leaves the timer at or above zero. */
    /* 0x2F0 */ bool m_appearEffectPlayed;
    /* UpdateDisplay clears this request after each frame of the slide. */
    /* 0x2F1 */ bool m_dashEffectRequested;
};
CHECK_SIZEOF_GC(EggPawnBase, 0x2F8);

/* Original RTTI name: the EGG_PAWN gadget. */
class EggPawn : public EnemyTemplate<EggPawnBase, EggPawnAI> {
  public:
    EggPawn(Task *parent, SetAdapter *owner);
    virtual ~EggPawn();
    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF_GC(EggPawn, 0x3B0);
CHECK_SIZEOF_PS2(EggPawn, 0x470);

#endif
