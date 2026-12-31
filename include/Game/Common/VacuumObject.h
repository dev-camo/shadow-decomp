#ifndef GAME_COMMON_VACUUMOBJECT_H
#define GAME_COMMON_VACUUMOBJECT_H

#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;
class VacuumCommand;
class VacuumObjectImpl;
namespace Weapon {
class WeaponVacuumBase;
}

/* VacuumObject (class name from RTTI, with no bases): by the RTTI strings, the base class of
 * SetItem::VacuumItemBox, VacuumBomb::Bomb, VacuumContainer::Container, Balloon::VacuumBalloon,
 * VacuumThrowBomb, VacuumCityBombSmall and the file-local classes Ring (VacuumRing.cpp) and
 * CEnemyVacuumObject (EnemyVacuumObject.cpp); SetItem::VacuumItemBox's vtable reuses its
 * implementations of the slots it does not override. Its constructor takes a VacuumCommand (objects
 * that a character pulls in, inferred from the names). Defined in VacuumObject.cpp, which also
 * defines the hidden implementation object at 0x4 (VacuumObjectImpl, name inferred; no RTTI) and
 * VacuumObjectTask. The constructor creates m_impl with kind, copies the command's members at 0x1C,
 * 0x24 and 0x2C into it and copies the matrix that the virtual GetTargetMatrix returns (possibly
 * left unwritten; see GetTargetMatrix) into m_impl->m_matrix. The destructor asks m_impl's effect
 * to stop when it has not expired, then destroys m_impl. Method names other than Shoot (from the
 * North American Xbox release) are inferred from their bodies and callers; virtual functions are
 * listed in vtable slot order (USA (GUPE8P) 0x80547A24). */
class VacuumObject {
  public:
    /* Pull behaviour selected by the kind passed to the constructor (enum and enumerator names
     * inferred; stored and returned as a single-byte enumeration in the PS2 release (SLUS-21261)
     * at 0x5064AC (sb), 0x505B78 (lb), and 0x505820 (andi 0xff)):
     *   KIND_ABSORB_UNTRACKED: finishes with OnArrived() on arrival without updating the weapon.
     *   KIND_ABSORB:           tracks weapon vacuuming count/ammo and finishes with OnArrived().
     *   KIND_HOLD:             registers as the weapon's held object, requests SE_WV38_VPSTUCK once
     *                          on arrival and finishes when Shoot() sets FLAG_SHOT. */
    enum Kind { KIND_ABSORB_UNTRACKED = 0, KIND_ABSORB = 1, KIND_HOLD = 2 };

    /* Bit numbers of m_impl->m_flags (names inferred). */
    enum Flag {
        FLAG_ARRIVED = 0, /* reached the target origin */
        FLAG_SHOT = 1,    /* released by Shoot() (KIND_HOLD) */
        /* Suppresses retrying SE_WV38_VPSTUCK on arrival (KIND_HOLD). */
        FLAG_ARRIVAL_SE_REQUESTED = 2
    };

    /* kind (name inferred) comes from a function of the command (SelectAbsorbVacuumKind for
     * SetItem::VacuumItemBox, SelectHoldableVacuumKind for VacuumContainer::Container);
     * VacuumObjectTask reacts to the flags of KIND_ABSORB_UNTRACKED..KIND_HOLD and tells the weapon
     * about KIND_ABSORB and KIND_HOLD. */
    VacuumObject(Kind kind, VacuumCommand *command);
    virtual ~VacuumObject();
    /* Sets the object's position in the space of m_impl->m_matrix, resets velocity and spin and
     * records the initial distance (name inferred). */
    virtual void SetPosition(const Vector3 *position);
    /* Copies rotation into m_impl->m_rotation (name inferred). */
    virtual void SetRotation(const Angle3 *rotation);
    /* Advances the object by dt (name inferred): copies GetTargetMatrix() (possibly left
     * unwritten; see GetTargetMatrix) into m_impl->m_matrix, updates m_impl by dt and, when the
     * effect has not expired, updates its base position to GetPosition(). */
    virtual void Update(float dt);
    /* VacuumObject's two following implementations are empty. In the North American Xbox release
     * the first one (0x669F0) says that Shoot has to be implemented. VacuumContainer::Container's
     * override of it passes its argument on as a pointer to a vector (see
     * CreateThrowVacuumContainer), so the parameter type is inferred from that. OnArrived (name
     * inferred) is called by VacuumObjectTask::Update when FLAG_ARRIVED is set for
     * KIND_ABSORB_UNTRACKED and KIND_ABSORB, right before Finish(); subclasses override it to
     * deliver their effect on arrival (VacuumCityBombSmall's override is empty). */
    virtual void Shoot(const Vector3 *velocity);
    virtual void OnArrived();
    /* Returns whether the pull source is still live (name inferred): true while m_impl->m_weapon
     * or m_impl->m_charInfo has not expired. VacuumObjectTask finishes when this returns false. */
    virtual bool IsValid();
    /* Returns the target matrix through GetDefaultTargetMatrix (name inferred): while the weapon
     * has not expired, the matrix that its GetMuzzleMatrix virtual function returns; otherwise,
     * while m_charInfo has not expired, a transform matrix built from that character info; when
     * both have expired it returns without writing the result in matching builds (0x80237F90;
     * portable builds return g_identityMatrix). */
    virtual Matrix34 GetTargetMatrix();

    /* Returns m_charInfo while live, else the weapon's owner while the weapon is live, else empty
     * (name inferred). */
    boost::weak_ptr<CharInfo> GetOwner();
    /* Returns the object's world position (m_matrix * m_offset; name inferred). */
    Vector3 GetPosition();
    /* Returns the rotation stored by SetRotation (name inferred). */
    Angle3 GetRotation();
    /* Returns 1 minus the current offset length divided by the initial distance recorded by
     * SetPosition (name inferred). Balloon::VacuumBalloon clamps it to [0, 1] to shrink its
     * model. */
    float GetProgress();
    /* Return pointers to m_impl->m_matrix and m_impl->m_flags (names inferred; see Flag). */
    Matrix34 *GetMatrix();
    BitSet32 *GetFlags();
    /* Requests a stop on any live effect stored on m_impl (RequestStop, which sets its stop-request
     * bit and clears its transform sources), resets m_effect, and stores the weak pointer returned
     * by LaunchEffect for effect (which may be empty on failure; name inferred). */
    void SetEffect(int effect);
    /* Computes the default target matrix returned by VacuumObject::GetTargetMatrix (name
     * inferred). */
    Matrix34 GetDefaultTargetMatrix();
    /* Return the weapon pulling the object and the kind passed to the constructor (names
     * inferred). */
    const boost::weak_ptr<Weapon::WeaponVacuumBase> &GetWeapon();
    Kind GetKind();

    /* The constructor's 0x84-byte implementation object (name inferred). A scoped_ptr:
     * VacuumObject's destructor destroys it with boost::checked_delete (0x80238400), and several
     * methods read it through an out-of-line operator-> (0x80238240). */
    /* 0x04 */ boost::scoped_ptr<VacuumObjectImpl> m_impl;
};
CHECK_SIZEOF(VacuumObject, 0x8);

/* VacuumObjectTask (class name from RTTI, with Task as its only base): the task that keeps a
 * VacuumObject. Its constructor creates it under the Player root, keeps a copy of object and tells
 * the object's weapon about it; its destructor tells the weapon again (both by the object's kind:
 * KIND_ABSORB changes the weapon's count, KIND_HOLD hands the weapon the object or an empty
 * pointer). Its Update finishes the task when the object is no longer valid or its flags say so
 * (by kind); for KIND_HOLD on arrival it sets FLAG_ARRIVAL_SE_REQUESTED and requests
 * SE_WV38_VPSTUCK once, and still calls the object's Update on that frame unless FLAG_SHOT finishes
 * the task. */
class VacuumObjectTask : public Task {
  public:
    VacuumObjectTask(const boost::shared_ptr<VacuumObject> &object);
    virtual ~VacuumObjectTask();
    virtual void Update(float dt);

    /* 0x28 */ boost::shared_ptr<VacuumObject> m_object;
};
CHECK_SIZEOF(VacuumObjectTask, 0x30);

/* Returns VacuumObject::KIND_ABSORB, ignoring command (name inferred; behaviour from its body).
 * Called by absorb-only VacuumObject subclasses (Balloon::VacuumBalloon, SetItem::VacuumItemBox,
 * VacuumCityBombSmall, and dead-stripped SecretKey::VacuumSecretKey). Confirmed cdecl in the North
 * American Xbox release (0x13D170, merged with other return-1 helpers; callers include 0x184D5C
 * and 0x1A2C56); cdecl does not distinguish a free function from a static member function. */
VacuumObject::Kind SelectAbsorbVacuumKind(VacuumCommand *command);
/* Returns VacuumObject::KIND_ABSORB when command->m_weapon has not expired and its kind is
 * Weapon::Kind::VacuumEgg01 or VacuumEgg02, otherwise VacuumObject::KIND_HOLD (including when
 * command->m_weapon has expired; name inferred; behaviour from its body). Requires command non-null
 * (unchecked on GameCube; in the North American Xbox release 0x67613 pushes an assertion message
 * and 0x67619 calls a bare ret stub at 0xE53B0 before 0x6761E dereferences command, so callers must
 * pass a valid pointer there too). Called by holdable VacuumObject subclasses (VacuumThrowBomb,
 * VacuumContainer::Container, CEnemyVacuumObject, and VacuumBomb::Bomb). Confirmed cdecl in the
 * North American Xbox release (0x675F0; callers 0x63754, 0xCEF02, 0x1BEC14, and 0x1BF2C4); cdecl
 * does not distinguish a free function from a static member function. */
VacuumObject::Kind SelectHoldableVacuumKind(VacuumCommand *command);

/* Target shrunk size (3.5) for vacuumed models, at the start of VacuumObject.cpp's .sdata2 (name
 * and role inferred from its four static-initialiser readers: Balloon divides it by 15 for the
 * end scale its VacuumBalloon shrinks to, VacuumContainer and VacuumBomb divide it by 10 for
 * their model scale, and CityBombSmall computes the same divide by 10 into s_unusedValue, which
 * nothing in that file reads). */
extern const float g_vacuumTargetSize;
/* Spin rate in radians per second (-1080 degrees = -6 pi: three turns per second backwards), set
 * at startup by VacuumObject.cpp's static initialiser (name and role inferred from its readers:
 * VacuumContainer::Container and VacuumBomb::Bomb advance m_spin by dt times this rate times
 * GetProgress() clamped to [0, 1] and pass it to CreateThrowVacuumContainer /
 * CreateThrowVacuumBomb; CEnemyVacuumObject adds GetProgress() * dt times this rate to its z
 * spin, while TEnemyVacuumBullet adds dt times this rate to its z rotation). It is a const float
 * set by a static initialiser; VacuumContainer::Container::Shoot loads it ahead of storing its
 * stack argument, which this compiler does for a const object only. */
extern const float g_vacuumSpinRate;

#endif
