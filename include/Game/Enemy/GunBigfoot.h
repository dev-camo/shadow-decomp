#ifndef GAME_ENEMY_GUNBIGFOOT_H
#define GAME_ENEMY_GUNBIGFOOT_H

#include "Game/Enemy/EnemyTemplate.h"
#include "Game/Enemy/EnemyWalkerCommon.h"
#include "Game/Enemy/AI/GunBigfootAI.h"
#include "Game/Enemy/EnemySetData.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

class EnemyWeapon;
class Task;
class SetAdapter;

namespace GunBigfoot {

/* GunBigfoot's placement parameters (name inferred), in the order of the GUN_BIGFOOT parameter
 * table. */
struct GunBigfootSetData : public EnemySetDataCommon {
    /* Repeats EnemySetData's seven defaults instead of deriving from that record: the original
     * expands this constructor in GunBigfoot's (see EnemySetData). */
    GunBigfootSetData() {
        moveRange = 200.0f;
        searchRange = 0.0f;
        searchAngle = 0.0f;
        searchWidth = 100.0f;
        searchHeight = 100.0f;
        searchHeightOffset = 0.0f;
        moveSpeedRatio = 1.0f;
        appearType = 0;
        weaponType = 0;
        offsetY = 0.0f;
    }

    /* 0x18 */ float moveSpeedRatio;
    /* GunBigfoot::AppearType (0 WAIT_CROUCH through 4 ZUTTO_HOVERING, from the table's labels).
     * GunBigfootAI chooses its states by it. */
    /* 0x1C */ int appearType;
    /* GunBigfoot::WeaponType (0 VULCAN, 1 MISSILE). Indexes the weapon kind table and the model
     * part table unchecked. */
    /* 0x20 */ int weaponType;
    /* Added to the start height for APPEAR_DROP (2). The editor labels it MoveWidth for the two
     * hovering types, for which GunBigfootAI's WaitHovering state uses it as the amplitude of its
     * sideways swing. */
    /* 0x24 */ float offsetY;
};
CHECK_SIZEOF(GunBigfootSetData, 0x28);

/* Original RTTI name. Its RTTI base list (0x8052F658, USA) follows EnemyWalkerCommon and puts the
 * EnemyReferer virtual base at 0x2D8. Its vtable (0x8054F368, USA) appends to the primary part, at
 * 0x238-0x28C, the entries of its overrides of secondary-base slots, each also reached through an
 * adjustment thunk in that base's part. They are declared below in that order, after the override
 * of UpdateDisplay, with the base names and signatures, so that EnemyParaFunc slot 0x58 is reached
 * at 0x278 through a GunBigfoot pointer as in the original.
 * GunBigfoot's override of UpdateDisplay (0x80287B60, USA) reuses EnemyWalkerCommon's slot at
 * 0x234. The EnemyDispFunc part reaches it through an adjustment thunk (0x802884E8, USA). */
class GunBigfoot : public EnemyWalkerCommon {
  public:
    /* Appear modes of GunBigfootSetData::appearType (names inferred). */
    enum AppearType {
        APPEAR_WAIT_CROUCH = 0,
        APPEAR_HOVERING = 1,
        APPEAR_DROP = 2,
        APPEAR_ACT_ATTACKING = 3,
        APPEAR_ZUTTO_HOVERING = 4
    };

    /* Weapon types of GunBigfootSetData::weaponType (names inferred). */
    enum WeaponType { WEAPON_VULCAN = 0, WEAPON_MISSILE = 1 };

    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants and not an enum because the original has no branch in the
     * functions that return one of two. */
    static const int MOTION_WAIT = 0;
    static const int MOTION_WAIT_CROUCHING = 1;
    static const int MOTION_MOVE = 2;
    static const int MOTION_FALL = 3;
    static const int MOTION_WAIT_HOVERING = 4;
    static const int MOTION_HOVER_END = 5;
    static const int MOTION_STAND_UP = 6;
    static const int MOTION_GUN_ATTACK = 7;
    static const int MOTION_HOVER_ATTACK = 8;
    static const int MOTION_DAMAGE = 9;
    static const int MOTION_HOVER_DAMAGE = 10;
    static const int MOTION_DEAD = 11;

    GunBigfoot();
    /* The original (0x80288004, USA) deletes m_weapon through its virtual destructor when set and
     * clears the pointer, stops m_hoverSound, and when the EnemyRender pointer at 0x1BC is set and
     * its GetPlayWork returns non-null, clears the gun pivot callback via stMtnSetNodeCallback.
     * Then it runs EnemyWalkerCommon's destructor. */
    virtual ~GunBigfoot();
    virtual void UpdateDisplay(float dt);                                                // 0x234
    virtual void CheckAppearance();                                                      // 0x238
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param); // 0x23C
    virtual ScoreId GetScoreId();                                                        // 0x240
    virtual bool IsInAir();                                                              // 0x244
    virtual bool WasInAir();                                                             // 0x248
    virtual bool ShouldTurnOnDamage();                                                   // 0x24C
    virtual void OnDeath();                                                              // 0x250
    virtual void CreateRender();                                                         // 0x254
    virtual void SetupDisplay();                                                         // 0x258
    virtual void OnMotionEvent(EnemyMotionEventArg &event);                              // 0x25C
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);                               // 0x260
    virtual float GetMaxHp() const;                                                      // 0x264
    virtual int GetWaitMotion() const;                                                   // 0x268
    virtual int GetMoveMotion();                                                         // 0x26C
    virtual int GetFallMotion();                                                         // 0x270
    virtual int GetCautionMotion() const;                                                // 0x274
    /* EnemyParaFunc slot 0x58; GunBigfoot's implementation (0x8028742C) returns MOTION_GUN_ATTACK.
     * The GunBigfootAI GunAttack and WaitActAttack states pass the result to EnemyStatFunc slot
     * 0x20. */
    virtual int GetAttackMotion();                    // 0x278
    virtual int GetDamageMotion() const;              // 0x27C
    virtual int GetDeadMotion() const;                // 0x280
    virtual float GetGravity() const;                 // 0x284
    virtual void ResetFromSetData(SetAdapter *owner); // 0x288
    virtual void LoadSetData(SetAdapter *owner);      // 0x28C

    /* Keeps only bit 2 of m_missileIndex, rewinding to the start of its four-launcher group (name
     * inferred; membership inferred from its body and callers). */
    void ResetMissileSlot();

    /* Inferred inline helper (name, membership and parameter type inferred from its body, which
     * adds 0x2B0 to r3 and assigns r4's vector there). Copies vector into m_aimPosition. Defined
     * in the class: the original calls it out of line, and the DOL keeps the GunBigfootAI file's
     * copy (0x80184C20, USA), which follows its first caller there. */
    void SetAimPosition(const Vector3 &vector) {
        m_aimPosition = vector;
    }
    /* Returns m_aimPosition (inferred inline helper: the DOL keeps its weak copy after its only
     * caller, AimGun). */
    Vector3 GetAimPosition() const {
        return m_aimPosition;
    }

    /* Fires the weapon of m_setData.weaponType: FireVulcan or FireMissile (names inferred). */
    void FireWeapon();
    /* Fires along the muzzle's -z axis with SE_WV12_VULCAN (name inferred). */
    void FireVulcan();
    /* Fires from launcher m_missileIndex. If the nearest player has a target object,
     * copies its target and plays SE_WV29_GUNLOCKON. Advances the index whenever the launcher
     * frame exists (name inferred). */
    void FireMissile();

    /* 0x270 */ GunBigfootSetData m_setData;
    /* Created by nothing in this file: the constructor clears it and the destructor deletes the
     * weapon through its virtual destructor when it is set (type from that call, as in BkNinja and
     * EggPawn; name inferred). */
    /* 0x298 */ EnemyWeapon *m_weapon;
    /* The index of the missile launcher for the next shot (FireMissile), counted 0 to 7 with
     * wrap-around; ResetMissileSlot rewinds it to the first launcher of its group of four (name
     * inferred). */
    /* 0x29C */ unsigned int m_missileIndex;
    /* LoadSetData sets this for APPEAR_HOVERING and APPEAR_ZUTTO_HOVERING. GunBigfootAI
     * checks it in OnWait and OnAttack. WaitHovering clears it when the enemy's IsInBoundary
     * accepts the target and appearType is APPEAR_HOVERING (name inferred). */
    /* 0x2A0 */ bool m_hovering;
    /* GUN_BIGFOOT_HOVER requests SE_EN034_BFHOVERING for one frame. UpdateDisplay keeps
     * the loop playing while requested and clears the flag each frame (name inferred). */
    /* 0x2A1 */ bool m_hoverSoundActive;
    /* Set by the HoverAttack state's Enter and by GunAttack's step -1 once the status component's
     * IsMotionEnd returns true; cleared by both states' Exit. While set, the node callback AimGun
     * turns the gun towards m_aimPosition (name inferred). */
    /* 0x2A2 */ bool m_aiming;
    /* The gun node's angles, eased towards the aim by AimGun (name inferred). */
    /* 0x2A4 */ Angle3 m_gunAngles;
    /* The aim position (SetAimPosition sets it, GetAimPosition returns it; name inferred). */
    /* 0x2B0 */ Vector3 m_aimPosition;
    /* UpdateDisplay starts and stops this loop (name inferred). */
    /* 0x2BC */ AudioLoopHandle m_hoverSound;
};
CHECK_SIZEOF_GC(GunBigfoot, 0x2DC);

/* GunBigfoot::GunBigfootTask (class name from RTTI): the GUN_BIGFOOT gadget. */
class GunBigfootTask : public EnemyTemplate<GunBigfoot, GunBigfootAI> {
  public:
    GunBigfootTask(Task *parent, SetAdapter *owner);
    virtual ~GunBigfootTask();
    /* Registers and removes the enemy's data file with the resource manager (names inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF_GC(GunBigfootTask, 0x390);
CHECK_SIZEOF_PS2(GunBigfootTask, 0x470);

} // namespace GunBigfoot

#endif
