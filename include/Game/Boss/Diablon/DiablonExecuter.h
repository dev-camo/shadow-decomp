#ifndef GAME_BOSS_DIABLON_DIABLONEXECUTER_H
#define GAME_BOSS_DIABLON_DIABLONEXECUTER_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Boss {
namespace Diablon {

class Diablon;
namespace Behavior {
class InitializeArgs;
}
namespace Parts {
class Action;
}

/* Boss::Diablon::Executer (class name from RTTI, with Task as its only base): the task that runs
 * the boss's behaviours and parts tree. Its nested Impl class is defined in DiablonExecuter.cpp.
 * Its factory allocates 0x30 bytes. Its vtable (0x80558CD0) replaces the destructor (0x802DA0C8)
 * and Update (0x802D9EFC). Method and member names below are inferred; SendAction and
 * ChangeBehavior pass this in ecx in the North American Xbox release (0x1071D0 and 0x1075D0), and
 * GetBehaviorId (0x138E60, mov eax, 7; ret) receives this in ecx at its three calls in
 * Desire::Event::Update (0x106525, 0x106556 and 0x106594). */
class Executer : public Task {
  public:
    class Impl;

    Executer(Task *parent, const boost::shared_ptr<Diablon> &diablon);
    virtual ~Executer();
    virtual void Update(float dt);

    /* Creates the Body, HPGauge and CameraControl parts beneath the diablon's parts root. */
    void CreateParts();
    /* Broadcasts action to Diablon's parts tree. */
    void SendAction(const Parts::Action &action);
    /* Meant to return the id of Diablon's active behavior, or Behavior::Type::Max when there is
     * none, but always returns Behavior::Type::Max (an original bug, see DiablonExecuter.cpp). */
    s32 GetBehaviorId();
    /* Requests a Diablon behavior transition. args.m_behaviorId must be in
     * Behavior::Type::None..Behavior::Type::Event (it indexes the executer's descriptor table
     * unchecked); for Behavior::Type::Event, args must be an InitializeArgsEvent with an EventId
     * (0..2), which Event::Initialize reads through an unchecked downcast to index its three-entry
     * table. */
    void ChangeBehavior(const Behavior::InitializeArgs &args);

    /* The constructor (0x802DA1B0) allocates this 0x40-byte Impl object, constructs it when the
     * allocation succeeds and stores the result here (0x802DA1F8). It then stores the task,
     * through this pointer, in the m_executer of the diablon that the object's first word points
     * to, so the allocation must succeed. The destructor deletes the object through scoped_ptr's
     * destructor (0x802DA140) and checked_delete (0x802DA18C). */
    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
    /* 0x2C */ u8 field_0x2C[0x30 - 0x2C];
};
CHECK_SIZEOF(Boss::Diablon::Executer, 0x30);

} // namespace Diablon
} // namespace Boss

#endif
