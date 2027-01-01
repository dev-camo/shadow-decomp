#ifndef GAME_ENEMY_GUNSOLDIER_H
#define GAME_ENEMY_GUNSOLDIER_H

#include "Game/Enemy/SoldierCommonBase.h"
#include "Game/Enemy/EnemyShield.h"
#include "Game/Enemy/EnemyWeapon.h"
#include "Game/Enemy/GunSoldierStateData.h"
#include "Game/Gadget/Castle/GunSoldierVoice.h"
#include "Game/Enemy/AI/GunSoldierAI.h"
#include "Game/Enemy/EnemyTemplate.h"
#include <boost/weak_ptr.hpp>
#include "layout_check.h"

namespace GunSoldier {

/* Original RTTI name. Its RTTI base list (0x8052FFD0, USA) follows SoldierCommonBase and puts the
 * EnemyReferer virtual base at 0x360. */
class GunSoldierBase : public SoldierCommonBase {
  public:
    /* Inferred from the WeaponType, AppearType and WaitType labels in GUN_SOLDIER. */
    enum WeaponType {
        WEAPON_NONE = 0,
        WEAPON_KNIFE = 1,
        WEAPON_GUN = 2,
        WEAPON_MACHINEGUN = 3,
        WEAPON_RIFLE = 4,
        WEAPON_GRENADE = 5,
        WEAPON_MISSILE = 6
    };
    enum AppearType {
        APPEAR_STAND = 0,
        APPEAR_LINEAR_MOVE = 1,
        APPEAR_TRIANGLE_MOVE = 2,
        APPEAR_RANDOM_MOVE = 3,
        APPEAR_OFFSET = 4,
        APPEAR_HINSHI = 5
    };
    /* Which of two motions an attack has, for example GRAPPLE_A or GRAPPLE_B below. The enumeration
     * is inferred: GetAttackMotion reads one byte in the PS2 release (SLUS-21261, 0x37DC9C) and a
     * word in USA (GUPE8P, 0x801976C4). */
    enum AttackVariant { ATTACK_VARIANT_A, ATTACK_VARIANT_B };
    enum WaitType { WAIT_RADIO_CONTACT = 0, WAIT_ATTACK = 1, WAIT_HIDE = 2, WAIT_KAMAE = 3 };

    /* The motions of the enemy, for SetMotion: the indices of the sequences in its table (names
     * inferred). They are int constants and not an enum because the original has no branch in the
     * functions that return one of two. MOTION_WAIT_GUN and MOTION_MOVE_GUN are for the larger
     * weapons, from the submachine gun on, and the motions with SHIELD in their names for a soldier
     * who holds a shield. Nothing asks for the numbers 16 to 18, the three waiting motions played
     * once. */
    static const int MOTION_WAIT = 0;
    static const int MOTION_WAIT_GUN = 1;
    static const int MOTION_WAIT_SHIELD = 2;
    static const int MOTION_MOVE = 3;
    static const int MOTION_MOVE_GUN = 4;
    static const int MOTION_MOVE_SHIELD = 5;
    static const int MOTION_RADIO_CONTACT = 6;
    static const int MOTION_DAMAGE_FRONT = 7;
    static const int MOTION_DAMAGE_BACK = 8;
    static const int MOTION_HINSHI_FRONT = 9;
    static const int MOTION_HINSHI_BACK = 10;
    static const int MOTION_DEAD_FRONT = 11;
    static const int MOTION_DEAD_BACK = 12;
    static const int MOTION_THANKS = 13;
    static const int MOTION_THANKS_LOOP = 14;
    static const int MOTION_FALL = 15;
    static const int MOTION_GRAPPLE_A = 19;
    static const int MOTION_GRAPPLE_B = 20;
    static const int MOTION_KNIFE_ATTACK = 21;
    static const int MOTION_HAND_GUN_ATTACK_A = 22;
    static const int MOTION_HAND_GUN_ATTACK_B = 23;
    static const int MOTION_HAND_GUN_ATTACK_SHIELD = 24;
    static const int MOTION_MACHINE_GUN_ATTACK_A = 25;
    static const int MOTION_MACHINE_GUN_ATTACK_B = 26;
    static const int MOTION_MACHINE_GUN_ATTACK_SHIELD = 27;
    static const int MOTION_RIFLE_ATTACK_A = 28;
    static const int MOTION_RIFLE_ATTACK_B = 29;
    static const int MOTION_RIFLE_ATTACK_SHIELD = 30;
    static const int MOTION_GRENADE_ATTACK = 31;
    static const int MOTION_MISSILE_ATTACK = 32;
    static const int MOTION_GUARD = 33;
    static const int MOTION_HIDE = 34;

    GunSoldierBase();
    /* Out of line (0x80198638, USA; this class's vtable lists it at 0x08). Before
     * SoldierCommonBase's destructor it calls Release on a live shield and resets m_shield,
     * deletes m_weapon through its vtable pointer at 0x64 when present, clears m_weapon,
     * and destroys m_voice and m_shield. */
    virtual ~GunSoldierBase();
    // Overrides, in the order of the class's vtable (slots 0x234-0x298 of USA 0x80539BEC); the
    // component each one replaces follows from its adjustor thunk (0x801988E4-0x801989BC).
    virtual void UpdateDisplay(float dt);
    virtual int GetWaitActMotion(WaitActPointIndex index);
    virtual WaitActMoveType GetWaitActMoveType();
    virtual void SetupStatus();
    virtual void BeginStatusUpdate(float dt);
    virtual void OnAppear();
    virtual void CheckAppearance();
    virtual void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual ScoreId GetScoreId();
    virtual void OnDeath();
    virtual void OnRevive();
    virtual void CreateRender();
    virtual void SetupDisplay();
    virtual void OnMotionEvent(EnemyMotionEventArg &event);
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);
    virtual float GetMaxHp() const;
    virtual int GetWaitMotion() const;
    virtual int GetMoveMotion();
    virtual int GetFallMotion();
    virtual int GetCautionMotion() const;
    virtual int GetAttackMotion();
    virtual int GetDamageMotion() const;
    virtual int GetDeadMotion() const;
    virtual int GetGuardMotion();
    virtual void ResetFromSetData(SetAdapter *owner);
    virtual void LoadSetData(SetAdapter *owner);
    /* Slots 0x29C and 0x2A0 are null in this vtable. GunSoldier implements both
     * (USA 0x80197228 and 0x801971FC). Both names are inferred. */
    virtual void SaveState() = 0;
    virtual void KeepState() = 0;
    boost::weak_ptr<EnemyShield> CreateShield();
    // The Hinshi state changes the flags on entry and restores the default (0x202)
    // on exit. Both names are inferred.
    void ResetCollisionFlags();
    void SetHinshiCollisionFlags();

    /* 0x2E8 */ SoldierSetData m_parameters;
    // The states NearAttack and Attack choose it by the parity of the frame (name inferred).
    /* 0x344 */ AttackVariant m_attackVariant;
    /* 0x348 */ boost::weak_ptr<EnemyShield> m_shield;
    /* 0x350 */ EnemyWeapon *m_weapon;
    /* 0x354 */ bool m_targetInBoundary;
    /* 0x355 */ bool m_waitVoiceRequested;
    // GunSoldierAI::OnRecover sets this flag, as does LoadSetData for a RECOVERED soldier.
    // OnStart and OnWait request the Thanks state while it is set (type and name inferred).
    /* 0x356 */ bool m_recovered;
    // Selects the motions with FRONT in their names (name inferred).
    /* 0x357 */ bool m_hitFromFront;
    // The Attack state sets this flag in the E3 2005 build (G9SJ8P, 0x801DFF2C).
    // The retail Attack state only clears the flag. OnMotionEvent passes it to
    // EnemyWeapon for one shot attempt, then clears it (type and name inferred).
    /* 0x358 */ bool m_aimAtPlayer;
    /* 0x35C */ Voice m_voice;

  private:
    // Reconstruction safeguard: only a partial view of the class is recovered, so it is not
    // copyable (declared only, as in C++03).
    GunSoldierBase(const GunSoldierBase &);
    GunSoldierBase &operator=(const GunSoldierBase &);
};
CHECK_SIZEOF_GC(GunSoldierBase, 0x364);

/* The GUN_SOLDIER task (RTTI name GunSoldier::GunSoldier). */
class GunSoldier : public EnemyTemplate<GunSoldierBase, GunSoldierAI> {
  public:
    GunSoldier(Task *parent, SetAdapter *owner);
    virtual ~GunSoldier();
    /* BeginStatusUpdate and the destructor save the soldier's condition in the owner's
     * temporary data. APPEAR_HINSHI takes precedence over m_recovered. */
    virtual void SaveState();
    /* The constructor marks the owner's record for the next save. Once the record has
     * FLAG_SAVED, Continue leaves the record and its state intact. */
    virtual void KeepState();
    /* Registers and removes the stage's data file of the enemy with the resource manager (names
     * inferred). */
    static void Initialize();
    static void Finalize();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF_GC(GunSoldier, 0x418);
CHECK_SIZEOF_PS2(GunSoldier, 0x500);

} // namespace GunSoldier

#endif
