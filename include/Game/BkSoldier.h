#ifndef GAME_BKSOLDIER_H
#define GAME_BKSOLDIER_H

#include "Game/BkSoldierAI.h"
#include "Game/EnemyTemplate.h"
#include "Game/GunSoldierStateData.h"
#include "Game/SoldierCommonBase.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class EnemyShield;
class EnemyWeapon;

namespace Vehicle {
class TVehicleBase;
} // namespace Vehicle

/* BK_SOLDIER's placement record (placeholder name): the shared soldier parameters followed by
 * RideAirSaucer, the last entry of the enemy's parameter table (USA string table 0x804C8A8C on). */
struct UnkBkSoldierSetData_8018E264 : public UnkParameters_8018ED00 {
    UnkBkSoldierSetData_8018E264() : rideAirSaucer(0) {}

    /* 0x5C */ int rideAirSaucer;
};
CHECK_SIZEOF(UnkBkSoldierSetData_8018E264, 0x60);

/* Original RTTI name. Its RTTI base list (0x8052DB18, USA) follows SoldierCommonBase and puts the
 * EnemyReferer virtual base at 0x37C. Only the members that the BkSoldierAI file uses are
 * declared. */
class BkSoldierBase : public SoldierCommonBase {
  public:
    /* Out of line (0x8018E658, USA; this class's vtable lists it at 0x08). Before
     * SoldierCommonBase's destructor it calls fn_8018D2D0 unless a virtual call on an object
     * reached through the pointer at 0x100 returns true, passes the EnemyShield that the weak
     * pointer at 0x34C observes to fn_801A7478 when the pointer has not expired and resets it,
     * deletes the object at 0x354 through the vtable pointer at its offset 0x64 when there is one
     * and clears the pointer, passes 21 to fn_80415808 with the fn_802CD420 result of the
     * EnemyRender at 0x1BC when both are set, and destroys the weak pointer to a
     * Vehicle::TVehicleBase at 0x368 and the one at 0x34C. */
    BkSoldierBase();
    virtual ~BkSoldierBase();
    virtual int fn_8018D6E4(int index);
    /* Returns 0 to 3 by field_0x274 (0x8018D694, USA). */
    virtual int fn_8018D694();
    virtual void fn_8019B3A8(float dt);
    /* EnemyStatusCommon's slot; the body is at 0x8018E640 (USA). */
    virtual int fn_80191A58();
    /* EnemyStatusCommon's slots; the bodies are at 0x8018E0C4, 0x8018D468 and 0x8018CFEC (USA).
     * Overriding them adds entries to this class's primary vtable, after fn_80191A58's. */
    virtual void fn_801A7FA0();
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual void fn_801A84DC();
    /* EnemyStatusCommon's slot 0xC0; the body is at 0x8018CFAC (USA). */
    virtual void fn_801A84D4();
    /* EnemyDispCommon's slot; the body is at 0x8018E008 (USA). */
    virtual void fn_801919C0();
    virtual void fn_8019B3A0();
    virtual void fn_8019B408(EnemyMotionEventArg &event);
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual int fn_8017E14C() const; // body at 0x8018D8B4 (USA)
    virtual int fn_8017EE98();       // body at 0x8018D848 (USA)
    virtual int fn_8019B4C8();       // body at 0x8018D840 (USA)
    virtual int fn_8018019C() const; // body at 0x8018D80C (USA)
    virtual int fn_8017FA78();       // body at 0x8018D7CC (USA)
    virtual int fn_8019B4D0() const; // body at 0x8018D7B8 (USA)
    virtual int fn_80180C58() const; // body at 0x8018D7A4 (USA)
    virtual int fn_8019B4D8();       // body at 0x8018D79C (USA)
    virtual void fn_8019B43C(float dt);
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_801812C8();
    /* Both pass the object whose pointer is at 0x354, when there is one, to fn_801AAB68
     * (fn_8018D34C) or fn_801AABD4 (fn_8018D3B0) when fn_801AAC68 returns true for it, otherwise to
     * fn_801AA8EC or fn_801AA9E8 when fn_801AAC40 does (behaviour from their bodies). */
    void fn_8018D34C();
    void fn_8018D178();
    void fn_8018D2D0();
    bool fn_8018D120();
    boost::weak_ptr<EnemyShield> fn_8018DF90();
    void fn_8018D3B0();

    // Unclassified storage; no accesses are identified here.
    /* 0x2E8 */ UnkBkSoldierSetData_8018E264 m_setData;
    // The BkSoldierAI NearAttack and Attack states store bit 0 of
    // lbl_8057D6A0.field_0x88.field_0x0 here.
    /* 0x348 */ int field_0x348;
    /* 0x34C */ boost::weak_ptr<EnemyShield> field_0x34C;
    // fn_8018D34C and fn_8018D3B0 pass it on; the motion-event handler resets it on event 0x5000.
    /* 0x354 */ EnemyWeapon *field_0x354;
    // Selects between two motion numbers in fn_80180C58 and fn_8019B4D0.
    /* 0x358 */ bool field_0x358;
    // The BkSoldierAI Attack and AttackVacuum states set it when their attack starts and clear it
    // when it ends; Attack also clears it in its Enter and Exit.
    /* 0x359 */ unsigned char field_0x359;
    // Unclassified storage; no accesses are identified here.
    /* 0x35A */ unsigned char field_0x35A[0x2];
    // Counts down while the target is inside the boundary; restarts at 8 to 12 when it runs out.
    /* 0x35C */ float field_0x35C;
    // Counts down by fn_8017C3B0 in fn_801A7FA0 while the soldier waits at its post.
    /* 0x360 */ float field_0x360;
    // Set once fn_801A7FA0 has called fn_801812C8.
    /* 0x364 */ bool field_0x364;
    // Set by the motion-event handler on event 0xD000.
    /* 0x365 */ bool field_0x365;
    /* 0x366 */ unsigned char field_0x366[0x2];
    /* 0x368 */ boost::weak_ptr<Vehicle::TVehicleBase> field_0x368;
    // Unclassified storage; no accesses are identified here.
    // The head's eased yaw (x) and pitch (y) towards the target (fn_8018F630's motion callback).
    /* 0x370 */ UnkRotation3 field_0x370;

  private:
    // Reconstruction safeguard: only a partial view of the class is recovered, so it is not
    // copyable (declared only, as in C++03).
    BkSoldierBase(const BkSoldierBase &);
    BkSoldierBase &operator=(const BkSoldierBase &);
};
CHECK_SIZEOF(BkSoldierBase, 0x380);

/* Original RTTI name. The composite enemy that Create allocates (0x438 bytes, USA 0x8018C71C). */
class BkSoldier : public EnemyTemplate<BkSoldierBase, BkSoldierAI> {
  public:
    BkSoldier(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~BkSoldier();
    /* Allocates the enemy under task layer 14 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);

    static const char *s_name;
};

#endif
