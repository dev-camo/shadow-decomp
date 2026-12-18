#ifndef GAME_GUNSOLDIER_H
#define GAME_GUNSOLDIER_H

#include "Game/EnemyShield.h"
#include "Game/EnemyTemplate.h"
#include "Game/fn_802FA9C0.h"
#include "Game/EnemyWeapon.h"
#include "Game/GunSoldierAI.h"
#include "Game/GunSoldierStateData.h"
#include "Game/SoldierCommonBase.h"
#include "layout_check.h"

namespace GunSoldier {

/* Original RTTI name. Its RTTI base list (0x8052FFD0, USA) follows SoldierCommonBase and puts the
 * EnemyReferer virtual base at 0x360. Only the members that the GunSoldierAI file uses are
 * declared. */
class GunSoldierBase : public SoldierCommonBase {
  public:
    /* Out of line (0x80198638, USA; this class's vtable lists it at 0x08). Before
     * SoldierCommonBase's destructor it passes the EnemyShield that the weak pointer at 0x348
     * observes to fn_801A7478 when the pointer has not expired and resets it, deletes the object at
     * 0x350 through the vtable pointer at its offset 0x64 when there is one and clears the pointer,
     * and destroys the member at 0x35C and the weak pointer at 0x348. */
    GunSoldierBase();
    virtual ~GunSoldierBase();
    // Overrides; the names are the base classes' placeholders.
    virtual int fn_8018D6E4(int index);
    virtual int fn_8018D694();
    virtual void fn_801A8020(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    virtual int fn_8019B4D8();
    virtual int fn_80180C58();
    virtual int fn_8019B4D0();
    virtual int fn_8017FA78();
    virtual int fn_8018019C() const;
    virtual int fn_8019B4C8();
    virtual int fn_8017EE98();
    virtual int fn_8017E14C() const;
    virtual float fn_8019B4E8() const;
    virtual bool fn_8019B40C(UnkEnemyDispEvent_8019B40C *event);
    virtual void fn_8019B408(EnemyMotionEventArg &event);
    virtual void fn_8019B3A0();
    virtual void fn_801919C0();
    virtual void fn_801A84DC();
    virtual void fn_801A84D8();
    virtual int fn_80191A58();
    virtual void fn_801A8CE8();
    virtual void fn_801A86A8(float dt);
    virtual void fn_801A9138();
    virtual void fn_801A7FA0();
    virtual void fn_8019B3A8(float dt);
    virtual void fn_8019B360(UnkGadgetOwner_800C9CD0 *owner);
    virtual void fn_8019B35C(UnkGadgetOwner_800C9CD0 *owner);
    // Implemented by the task (GunSoldier::GunSoldier), which owns the owner record.
    virtual void fn_80197228() = 0;
    virtual void fn_801971FC() = 0;
    /* Both pass a constant to fn_801A9578 with the object at 0x118: fn_80197280 the word at USA
     * 0x805F56D0, fn_801972A8 0x200201 (behaviour from their bodies). */
    /* Creates the shield (model part 2, id 0x1C) and returns a weak pointer to it. */
    boost::weak_ptr<EnemyShield> fn_801972D4();
    void fn_80197280();
    void fn_801972A8();

    // Unclassified storage; no accesses are identified here.
    // The placement settings; fn_80191A58 reads field_0x1C.
    /* 0x2E8 */ UnkParameters_8018ED00 field_0x2E8;
    // The GunSoldierAI NearAttack and Attack states store bit 0 of
    // lbl_8057D6A0.field_0x88.field_0x0 here.
    /* 0x344 */ int field_0x344;
    // Unclassified storage; no accesses are identified here.
    // The shield made while the soldier has one; fn_801A84DC detaches it.
    /* 0x348 */ boost::weak_ptr<EnemyShield> field_0x348;
    // Deleted through its virtual destructor by ~GunSoldierBase.
    /* 0x350 */ EnemyWeapon *m_weapon;
    // Cleared by the constructor; no other accesses are identified here.
    /* 0x354 */ bool field_0x354;
    /* 0x355 */ bool field_0x355;
    // Set by GunSoldierAI's slot 0x60; while it is set, its slots 0x38 and 0x3C enter the Thanks
    // state.
    /* 0x356 */ unsigned char field_0x356;
    // The GunSoldierAI Hinshi state's Enter passes the status value 9 when it is set and 10
    // otherwise.
    /* 0x357 */ unsigned char field_0x357;
    // The GunSoldierAI Attack state clears it in its Enter and Exit and when its attack ends.
    /* 0x358 */ unsigned char field_0x358;
    // Unclassified storage; no accesses are identified here.
    /* 0x359 */ unsigned char field_0x359[0x3];
    /* 0x35C */ Unk802FA9C0 field_0x35C;

  private:
    // Reconstruction safeguard: only a partial view of the class is recovered, so it is not
    // copyable (declared only, as in C++03).
    GunSoldierBase(const GunSoldierBase &);
    GunSoldierBase &operator=(const GunSoldierBase &);
};
CHECK_SIZEOF(GunSoldierBase, 0x364);

/* GunSoldier::GunSoldier (class name from RTTI): the GUN_SOLDIER gadget's task. */
class GunSoldier : public EnemyTemplate<GunSoldierBase, GunSoldierAI> {
  public:
    GunSoldier(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~GunSoldier();
    /* Records the soldier's state in the owner's STemporaryData, if it has one: 1 while
     * field_0x274 is 5, 2 while field_0x356 is set, otherwise 0. The destructor calls it. */
    virtual void fn_80197228();
    /* Passes the owner to fn_800C985C. The constructor calls it. */
    virtual void fn_801971FC();

    static void Create(UnkGadgetOwner_800C9CD0 *owner);
    static const char *s_name;
};
CHECK_SIZEOF(GunSoldier, 0x418);

} // namespace GunSoldier

#endif
