#ifndef GAME_GADGET_GADGETPICKUP_H
#define GAME_GADGET_GADGETPICKUP_H

#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class SetAdapter;

namespace GadgetPickup {

/* GadgetPickup::PickupBase (class name from RTTI, with GadgetCharInfo and CharInfo as its bases):
 * the base of the objects that the player can pick up, such as the HEALING_UNIT gadget's unit. Its
 * vtable is at 0x8052B62C; the constructor and destructor are inline in the code of the derived
 * classes, and the destructor's out-of-line copy is at 0x800F0C7C. The class is 0x70 bytes, 4 more
 * than GadgetCharInfo: the HEALING_UNIT unit's members start at 0x70, and so do those of every
 * other constructor that stores this vtable (0x800F0BD4, 0x800F0CD4, 0x800F8910, 0x800FB98C,
 * 0x800FEBEC and 0x8027A1CC each build a shared_ptr<PickupCharInfo> at 0x70). The inline
 * constructor does not initialise those 4 bytes and what uses them is unknown. The virtual
 * functions after CharInfo's are named after what the HEALING_UNIT unit's overrides do and where
 * GadgetPickup's tasks call them (names inferred); the parameter types and their pointer, reference
 * and const spellings are inferred too. */
class PickupBase : public GadgetCharInfo {
  public:
    /* The bits of TestFlags's argument (names inferred): whether the player has picked the object
     * up, and whether it is used up. */
    enum Test { TEST_PICKED = 0, TEST_DONE = 1 };

    PickupBase(Id id) : GadgetCharInfo(id) {}
    virtual ~PickupBase() {}

    /* Copies position to the character info's position and rotation to its rotation (0x801689FC,
     * behaviour from its body). */
    virtual void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* The Create functions of the descriptors pass their owner, and those that hand out an object
     * without a descriptor pass null. This implementation (0x800EDB38) does nothing. */
    virtual void Initialize(SetAdapter *owner) {}
    /* Called by PickupBaseTask's update with the update's dt. */
    virtual void Update(float dt) = 0;
    /* Place the object and start it anew. After Initialize, the Create functions of the descriptors
     * pass their owner, and the others a position and a rotation; the second function does nothing
     * here (0x800EDB34). They have one name because the North American Xbox release has them the
     * other way round in the tables of all six classes (Bomb::Bomb: 0x1894A0 for the position, then
     * 0x189430 for the owner), and Microsoft's compiler reverses the order of overloaded virtual
     * functions. */
    virtual void Reset(SetAdapter *owner) = 0;
    virtual void Reset(const Vector3 *position, const Angle3 *rotation) {}
    /* Whether one of the conditions that flags asks for is true. PickupBaseTask's update asks for
     * TEST_DONE and finishes the task when the result is true; PickupBaseTask::IsPickedOrDone asks
     * for both. */
    virtual bool TestFlags(const BitSet32 &flags) = 0;

    /* 0x6C */ u8 field_0x6C[0x70 - 0x6C];
};
CHECK_SIZEOF_GC(PickupBase, 0x70);

/* GadgetPickup::PickupBaseTask (class name from RTTI, with Task as its only base): the task that
 * updates a pickup object. Its constructor (0x80168944) builds the Task under parent, copies unit,
 * zeroes m_radiusSq and takes the object's name (CharInfo::m_name) as the task's name. Its update
 * (0x80168834) calls the object's Update with dt, then finishes the task when the object's
 * TestFlags reports true for TEST_DONE, and also, only when m_radiusSq > 0 (0, a negative value and
 * a NaN skip it), when GadgetUtility::IsFarFromCameras reports true for the object (behaviour
 * inferred). */
class PickupBaseTask : public Task {
  public:
    PickupBaseTask(Task *parent, const boost::shared_ptr<PickupBase> &unit);
    virtual ~PickupBaseTask();
    virtual void Update(float dt);

    /* Stores radius * radius in m_radiusSq (0x80168798, behaviour from its body; name inferred). */
    void SetRadius(float radius);
    /* Returns the object's TestFlags for TEST_PICKED and TEST_DONE (0x801687A4, behaviour from its
     * body; name inferred). */
    bool IsPickedOrDone();
    /* Calls the object's Reset with owner (0x80168804, behaviour from its body; name inferred). */
    void ResetFromOwner(SetAdapter *owner);

    /* 0x28 */ boost::shared_ptr<PickupBase> m_unit;
    /* 0x30 */ float m_radiusSq;

  private:
    /* Reconstruction safeguard: Task's constructor makes a task without a parent its own m_prev
     * and appends any other task to its parent's children; a member-wise copy would keep the
     * original's links. */
    PickupBaseTask(const PickupBaseTask &);
    PickupBaseTask &operator=(const PickupBaseTask &);
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(PickupBaseTask, 0x38);

/* GadgetPickup::SetPickupBaseTask (class name from RTTI, with Gadget and Task as its bases): the
 * gadget that a pickup object's descriptor creates. Its constructor (0x80168710) builds the Gadget
 * with parent and owner, creates a PickupBaseTask with no parent for unit (none when the allocation
 * fails) and stores it in m_task, then calls ResetFromOwner with owner (behaviour inferred). */
class SetPickupBaseTask : public Gadget {
  public:
    SetPickupBaseTask(Task *parent, SetAdapter *owner, const boost::shared_ptr<PickupBase> &unit);
    /* When m_task is set, moves it below the PostManager root and finishes it (0x8016867C). */
    virtual ~SetPickupBaseTask();
    /* Does nothing when m_task is null. Otherwise calls m_task's Update with dt and, when its
     * IsPickedOrDone is true, moves it below the Gadget root, clears m_task, calls
     * Gadget::Deactivate and finishes the gadget (0x801685F0). */
    virtual void UpdateBody(float dt);
    /* Does nothing when m_task is null. Otherwise passes owner to m_task's ResetFromOwner, then
     * stores in its m_radiusSq the square of the sum of SetAdapter::GetRange's value for owner and
     * 50 (0x80168584). */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* The class name the constructor stores in m_name (name inferred). */
    static const char *s_name;

    /* 0x30 */ PickupBaseTask *m_task;

  private:
    /* Reconstruction safeguard: the constructor creates the task in m_task, and the destructor and
     * UpdateBody move that task under a task root, so two copies would each move and finish the
     * same task. */
    SetPickupBaseTask(const SetPickupBaseTask &);
    SetPickupBaseTask &operator=(const SetPickupBaseTask &);
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(SetPickupBaseTask, 0x38);

} // namespace GadgetPickup

#endif
