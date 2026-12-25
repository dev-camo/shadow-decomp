#ifndef GAME_VACUUMOBJECT_H
#define GAME_VACUUMOBJECT_H

#include "Game/Task.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
class VacuumCommand;
class UnkVacuumState_802389BC;
namespace Weapon {
class WeaponVacuumBase;
}

/* VacuumObject (class name from RTTI, with no bases): by the RTTI strings, the base class of
 * SetItem::VacuumItemBox, VacuumBomb::Bomb, VacuumContainer::Container, Balloon::VacuumBalloon,
 * VacuumThrowBomb, VacuumCityBombSmall and the file-local classes Ring (VacuumRing.cpp) and
 * CEnemyVacuumObject (EnemyVacuumObject.cpp); SetItem::VacuumItemBox's vtable reuses its
 * implementations of the slots it does not override. Its constructor takes a VacuumCommand (objects
 * that a character pulls in, inferred from the names). Defined in Game/VacuumObject.cpp, which also
 * defines the state object at 0x4 (UnkVacuumState_802389BC) and VacuumObjectTask. The constructor
 * creates the state object with kind, copies the command's members at 0x1C, 0x24 and 0x2C into it
 * and copies the matrix that the virtual fn_80237EE4 returns (possibly left unwritten; see
 * fn_80237EE4) into it at 0x18. The destructor asks the state object's effect to stop when it has
 * not expired, then destroys the state object. The functions that are not virtual read the state
 * object or pass it on to its functions. Names and signatures are inferred: the virtual functions
 * are named after their implementations in VacuumObject's vtable (0x80547A24), in slot order. */
class VacuumObject {
  public:
    /* kind (name inferred) comes from a function of the command (fn_80237EDC for
     * SetItem::VacuumItemBox, fn_80237E34 for VacuumContainer::Container); VacuumObjectTask
     * reacts to the flags of kinds 0 to 2 and tells the weapon about kinds 1 and 2. */
    VacuumObject(int kind, VacuumCommand *command);
    virtual ~VacuumObject();
    /* Passes position on to fn_802388B8 with the object at 0x4 (behaviour inferred). */
    virtual void fn_802382E0(const Vector3 *position);
    /* Copies the rotation into the object at 0x4 (0x6C-0x74), where fn_80238248 reads it
     * (behaviour inferred). */
    virtual void fn_80238268(const UnkRotation3 *rotation);
    /* Advances the object by dt (name inferred): copies the matrix of the virtual fn_80237EE4
     * (possibly left unwritten; see fn_80237EE4) into the object at 0x4, passes that object and dt
     * to fn_80238654 and, when the object's effect has not expired, passes the effect and the
     * position (fn_802382B0) to SetBasePosition. */
    virtual void Update(float dt);
    /* VacuumObject's two following implementations are empty. In the North American Xbox release
     * the first one (0x669F0) says that Shoot has to be implemented. VacuumContainer::Container's
     * override of it passes its argument on as a pointer to a vector (see fn_8027B3E8), so the
     * parameter type is inferred from that; SetItem::VacuumItemBox's override of the second uses no
     * argument, so its arguments are unknown. */
    virtual void Shoot(const Vector3 *target);
    virtual void fn_80238180();
    /* Returns fn_80238600 of the object at 0x4: true while the weak pointer at the object's 0x4
     * has not expired, otherwise whether the weak_ptr<CharInfo> at its 0xC has not expired. The
     * bool return is inferred: fn_80238600 returns 0 or 1, and VacuumObjectTask (0x802379E8) and
     * a direct caller (0x80209100) test the low byte; VacuumObjectTask sets bit 0 of its flags
     * when it is false. */
    virtual bool fn_80238088();
    /* Returns the object's matrix through fn_80237F10: while the weak pointer at 0x4 of the
     * object at 0x4 has not expired, the matrix that the pointee's virtual function at vtable
     * offset 0x44 returns; otherwise, while the object's weak_ptr<CharInfo> at 0xC has not
     * expired, a matrix built from that character info (Matrix34::Translation, fn_8040FFBC); when
     * both have expired it returns without writing the result (0x80237F90). The return type is
     * inferred from the constructor, which copies the result with Matrix34::Copy. */
    virtual Matrix34 fn_80237EE4();

    /* Returns what fn_8023851C returns for the object at 0x4 (the type is inferred from
     * SetItem::VacuumItemBox, which locks the result as a weak_ptr<CharInfo>). */
    boost::weak_ptr<CharInfo> fn_80238058();
    /* Returns the object's position (fn_80238880; behaviour inferred). */
    Vector3 fn_802382B0();
    /* Returns the rotation that fn_80238268 stores (behaviour inferred from its body). */
    UnkRotation3 fn_80238248();
    /* Returns 1 minus the length of the vector at 0x48 of the object at 0x4 divided by that
     * object's float at 0x68 (behaviour from its body; the meaning of both values is unknown; the
     * member form is inferred from its use of the object at 0x4, the float result from the
     * caller's use of f1). Balloon::VacuumBalloon clamps it to [0, 1] to shrink its model. */
    float fn_8023800C();
    /* Return the addresses of the matrix (0x18) and of the flags (0x78) of the object at 0x4
     * (behaviour from their bodies; the pointer return types are inferred from the callers: the
     * matrix is passed on to matrix helpers and VacuumContainer::Container sets bit 1 of the
     * flags). */
    Matrix34 *fn_80238000();
    UnkBitFlags_80014E04 *fn_802380B8();
    /* When the weak pointer to an Effect::System::EffectElement at 0x7C of the object at 0x4 has
     * not expired, sets bit 4 of the element's word at 0x18, clears its words at 0x48-0x50 and
     * resets the weak pointer; then stores there the weak pointer that fn_801D2BB0 returns for
     * effect (behaviour inferred from its body). */
    void fn_802380C4(int effect);
    /* The matrix that the virtual fn_80237EE4 returns in VacuumObject (see there). */
    Matrix34 fn_80237F10();
    /* Return the weapon that pulls the object (the state object's weak pointer at 0x4) and the
     * kind the constructor received (behaviour from their bodies). */
    const boost::weak_ptr<Weapon::WeaponVacuumBase> &fn_8023804C();
    int fn_802380AC();

    /* The constructor's 0x84-byte object. A scoped_ptr: VacuumObject's destructor destroys it with
     * 0x802383B4, which passes the pointer to boost's checked_delete (0x80238400), and some of
     * VacuumObject's functions read it through an out-of-line operator-> (0x80238240). */
    /* 0x04 */ boost::scoped_ptr<UnkVacuumState_802389BC> field_0x4;
};
CHECK_SIZEOF(VacuumObject, 0x8);

/* VacuumObjectTask (class name from RTTI, with Task as its only base): the task that keeps a
 * VacuumObject. Its constructor creates it under task root 13, keeps a copy of object and tells
 * the object's weapon about it; its destructor tells the weapon again (both by the object's kind:
 * kind 1 changes the weapon's count, kind 2 hands the weapon the object or an empty pointer). Its
 * Update finishes the task when the object has expired or its flags say so (by kind), plays sound
 * 0x2026 once for kind 2, and otherwise passes dt on to the object's Update. */
class VacuumObjectTask : public Task {
  public:
    VacuumObjectTask(const boost::shared_ptr<VacuumObject> &object);
    virtual ~VacuumObjectTask();
    virtual void Update(float dt);

    /* 0x28 */ boost::shared_ptr<VacuumObject> m_object;
};
CHECK_SIZEOF(VacuumObjectTask, 0x30);

extern "C" {
/* Returns 1 (the body ignores command; purpose unknown). SetItem::VacuumItemBox passes its command
 * and hands the result to VacuumObject's constructor. */
int fn_80237EDC(VacuumCommand *command);
/* Returns 1 when the command's weapon (VacuumCommand::m_weapon) has not expired and the word at
 * 0x14 of the object it leads to (through lock, the shared pointer's copy constructor and
 * fn_80237ED4) is 0x3D or 0x3E, otherwise 2 (behaviour from its body; purpose unknown).
 * VacuumContainer::Container passes its command and hands the result to VacuumObject's
 * constructor. */
int fn_80237E34(VacuumCommand *command);
}

/* The float 3.5 at the start of the .sdata2 of VacuumObject's file (purpose unknown). The BALLOON
 * gadget divides it by 15 for the scale its VacuumBalloon shrinks to; the static initialisers at
 * 0x80254E64, 0x802F6320 and 0x8033FB8C (.ctors entries) read it too. */
extern const float lbl_805F72B0;
/* -1080 degrees in radians (-1080 * (pi / 180), that is -6 pi: three turns backwards), set at
 * startup by the static initialiser of VacuumObject's file (0x80238A4C). VacuumContainer::Container
 * uses it as the spin rate of its model (m_spin advances by dt times it times a factor in [0, 1];
 * use inferred) and passes it to fn_8027B3E8. It is a const float set by a static initialiser, the
 * same kind of object as s_scale and s_yaw in the container's file. The const also shows in the
 * code: Container's Shoot loads it ahead of the store of its stack argument, which this
 * compiler does for a const object only. */
extern const float lbl_805EFEE8;

#endif
