#ifndef GAME_PLAYERBEHAVIORPICKUPOBJECT_H
#define GAME_PLAYERBEHAVIORPICKUPOBJECT_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class PickupCharInfo;
class Target;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsPickupObject (class name from RTTI at USA (GUPE8P) 0x804B09E0,
 * with Player::Behavior::InitializeArgs as its only base): the arguments for PickupObject. Only
 * m_target at 0x8 is read here; no constructor, destructor or allocation of this class has been
 * located, so the full extent is unknown. Member name is inferred. */
class InitializeArgsPickupObject : public InitializeArgs {
  public:
    InitializeArgsPickupObject(const boost::weak_ptr<Target> &target)
        : InitializeArgs(Type::PickupObject), m_target(target) {}
    virtual ~InitializeArgsPickupObject() {}

    /* 0x08 */ boost::weak_ptr<Target> m_target;
};
/* Checks only the accessed member; the full extent remains unknown. */
CHECK_OFFSETOF(InitializeArgsPickupObject, m_target, 0x08);

/* Player::Behavior::PickupObject (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the player object-pickup behaviour (0x2C bytes). m_mode has its name from the debug
 * display of the E3 2005 prototype (G9SJ8P, 0x800A7260), which labels it "Mode"; the other names
 * are inferred. */
class PickupObject : public Behavior {
  public:
    /* Leaves m_mode uninitialized; Initialize() must run before Update(). */
    PickupObject(const boost::shared_ptr<PlayerBase> &player);
    virtual ~PickupObject();
    /* dynamic_casts args to const InitializeArgsPickupObject & (throws std::bad_cast on mismatch).
     * Returns false when pickupArgs.m_target has expired, or when the target's owner CharInfo does
     * not dynamic_cast to PickupCharInfo; true otherwise. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters PickupObject: dynamic_casts args to const InitializeArgsPickupObject & (throws
     * std::bad_cast on mismatch), calls m_player->StartIgnoreInput(), plays STATE_PICKUP_OBJECT
     * (blend 5.0f), installs fn_8008BEE4 bound to a raw this pointer as
     * m_player->m_motionEventHandler (Finalize() must clear it before PickupObject is destroyed),
     * stores the dynamic_cast PickupCharInfo of pickupArgs.m_target's owner into m_target, clears
     * m_flags, sets m_mode = 0, and registers m_target with m_player->SetHeldObject(). m_player,
     * m_player->m_motion, and pickupArgs.m_target.lock() must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits PickupObject: calls m_player->EndIgnoreInput(), clears m_player->m_motionEventHandler,
     * resets m_target, and calls m_player->ClearHeldObject() when m_flags bit 1 is clear. m_player
     * must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Handles CharCommand types 0xE (sets m_flags bit 1) and 0xF (sets m_flags bit 2) and marks
     * them as received. command must be non-null (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* If m_target has expired, sets m_flags bit 3; otherwise locks m_target and dispatches on
     * m_mode (0: when m_flags bit 0 is set, allocates a PickupCommand at the player's grab offset
     * and transfers ownership to target->ReceiveCommand, plays sound 0x16 on m_player->m_sound, and
     * increments m_mode; 1: when m_flags bit 1 is set, calls fn_8034DF48(6, m_player->field_0x54)
     * and increments m_mode), then sets the status bit PickupFinished and m_flags bit 3 when
     * IsMotionEnd(m_player) succeeds. Finally requests Idle via
     * m_player->m_executer->ChangeBehavior when m_flags bit 2 or 3 is set (the executer may
     * decline). m_player and referenced sub-tasks must be non-null (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void PrintDebug();

    /* Allocates a PickupObject for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Motion event callback bound to m_player->m_motionEventHandler: sets m_flags bit 0 when
     * event.eventId == 0x5000 and *static_cast<const int *>(event.payload) == 1 (event.payload is
     * not checked). */
    void fn_8008BEE4(MotionEventArgs &event);

    /* 0x1C */ boost::weak_ptr<PickupCharInfo> m_target;
    /* 0x24 */ UnkBitFlags_80014E04 m_flags;
    /* 0x28 */ int m_mode;
};
CHECK_SIZEOF(PickupObject, 0x2C);

extern const BehaviorDesc g_pickupObjectBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
