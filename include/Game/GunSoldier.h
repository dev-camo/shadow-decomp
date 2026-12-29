#ifndef GAME_GUNSOLDIER_H
#define GAME_GUNSOLDIER_H

#include "Game/SoldierCommonBase.h"
#include "Game/EnemyShield.h"
#include "Game/EnemyWeapon.h"
#include "Game/GunSoldierStateData.h"
#include "Game/GunSoldierVoice.h"
#include "Game/GunSoldierAI.h"
#include "Game/EnemyTemplate.h"
#include <boost/weak_ptr.hpp>
#include "layout_check.h"

namespace GunSoldier {

/* Original RTTI name. Its RTTI base list (0x8052FFD0, USA) follows SoldierCommonBase and puts the
 * EnemyReferer virtual base at 0x360. */
class GunSoldierBase : public SoldierCommonBase {
  public:
    /* Inferred from the AppearType and WaitType labels in GUN_SOLDIER. */
    enum AppearType {
        APPEAR_STAND = 0,
        APPEAR_LINEAR_MOVE = 1,
        APPEAR_TRIANGLE_MOVE = 2,
        APPEAR_RANDOM_MOVE = 3,
        APPEAR_OFFSET = 4,
        APPEAR_HINSHI = 5
    };
    enum WaitType { WAIT_RADIO_CONTACT = 0, WAIT_ATTACK = 1, WAIT_HIDE = 2, WAIT_KAMAE = 3 };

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
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual ScoreId GetScoreId();
    virtual void fn_801A84DC();
    virtual void fn_801A84D8();
    virtual void CreateRender();
    virtual void SetupDisplay();
    virtual void OnMotionEvent(EnemyMotionEventArg &event);
    virtual bool OnDisplayEvent(EnemyDisplayEvent *event);
    virtual float GetMaxHp() const;
    virtual int fn_8017E14C() const;
    virtual int fn_8017EE98();
    virtual int fn_8019B4C8();
    virtual int fn_8018019C() const;
    virtual int fn_8017FA78();
    virtual int fn_8019B4D0() const;
    virtual int fn_80180C58() const;
    virtual int fn_8019B4D8();
    virtual void ResetFromSetData(SetAdapter *owner);
    virtual void LoadSetData(SetAdapter *owner);
    /* New pure virtuals (0x29C and 0x2A0, zero in this class's vtable); GunSoldier::GunSoldier
     * implements them with its owner (0x80197228 and 0x801971FC, USA). SaveState is inferred. */
    virtual void SaveState() = 0;
    virtual void fn_801971FC() = 0;
    boost::weak_ptr<EnemyShield> CreateShield();
    /* Both pass a constant to fn_801A9578 with the object at 0x118: fn_80197280 the word at USA
     * 0x805F56D0, fn_801972A8 0x200201 (behaviour from their bodies). */
    void fn_80197280();
    void fn_801972A8();

    /* 0x2E8 */ SoldierSetData m_parameters;
    // The GunSoldierAI NearAttack and Attack states store bit 0 of
    // g_gameState.clock.frameCount here.
    /* 0x344 */ int field_0x344;
    /* 0x348 */ boost::weak_ptr<EnemyShield> m_shield;
    /* 0x350 */ EnemyWeapon *m_weapon;
    /* 0x354 */ bool m_targetInBoundary;
    /* 0x355 */ bool m_waitVoiceRequested;
    // Set by GunSoldierAI's slot 0x60; while it is set, its slots 0x38 and 0x3C enter the Thanks
    // state. Its only stores write true or false (type and name inferred).
    /* 0x356 */ bool m_recovered;
    // The GunSoldierAI Hinshi state's Enter passes the status value 9 when it is set and 10
    // otherwise.
    /* 0x357 */ unsigned char field_0x357;
    // The GunSoldierAI Attack state clears it in its Enter and Exit and when its attack ends.
    /* 0x358 */ unsigned char field_0x358;
    /* 0x35C */ Voice m_voice;

  private:
    // Reconstruction safeguard: only a partial view of the class is recovered, so it is not
    // copyable (declared only, as in C++03).
    GunSoldierBase(const GunSoldierBase &);
    GunSoldierBase &operator=(const GunSoldierBase &);
};
CHECK_SIZEOF(GunSoldierBase, 0x364);

/* The GUN_SOLDIER task (RTTI name GunSoldier::GunSoldier). */
class GunSoldier : public EnemyTemplate<GunSoldierBase, GunSoldierAI> {
  public:
    GunSoldier(Task *parent, SetAdapter *owner);
    virtual ~GunSoldier();
    /* Saves HINSHI for a defeated soldier, RECOVERED after healing and NORMAL otherwise. */
    virtual void SaveState();
    /* Calls SetAdapter::KeepState on the owner (behaviour from the body). */
    virtual void fn_801971FC();
    /* Allocates the enemy under the Enemy root (name inferred). */
    static void Create(SetAdapter *owner);
    static const char *s_name;
};
CHECK_SIZEOF(GunSoldier, 0x418);

} // namespace GunSoldier

#endif
