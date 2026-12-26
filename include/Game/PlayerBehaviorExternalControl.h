#ifndef GAME_PLAYERBEHAVIOREXTERNALCONTROL_H
#define GAME_PLAYERBEHAVIOREXTERNALCONTROL_H

#include "Game/PlayerBehavior.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsExternalControl (class name from RTTI): the arguments for
 * ExternalControl, 0x1C bytes. StartExternalControlCommand builds them. The constructor (0x8009A578
 * in USA (GUPE8P)) and the destructor (0x8009A508) are defined in the class: their only copies are
 * in the file of that command. The members' names are inferred. */
class InitializeArgsExternalControl : public InitializeArgs {
  public:
    InitializeArgsExternalControl(const boost::weak_ptr<CharInfo> &controller,
                                  const Vector3 *position, const UnkRotation3 *rotation,
                                  u32 controlFlags)
        : InitializeArgs(Type::ExternalControl), m_controller(controller), m_position(position),
          m_rotation(rotation), m_controlFlags(controlFlags) {}
    virtual ~InitializeArgsExternalControl() {}

    /* 0x08 */ boost::weak_ptr<CharInfo> m_controller;
    /* 0x10 */ const Vector3 *m_position;
    /* 0x14 */ const UnkRotation3 *m_rotation;
    /* 0x18 */ u32 m_controlFlags; /* ExternalControl::ControlFlag */
};
CHECK_SIZEOF(InitializeArgsExternalControl, 0x1C);

/* Player::Behavior::ExternalControl (class name from RTTI): something else controls the player,
 * 0x34 bytes. The names of its members and enumerators are inferred. */
class ExternalControl : public Behavior {
  public:
    /* StartExternalControlCommand adds the last three itself when it has a controller, a position
     * or a rotation. */
    enum ControlFlag {
        CONTROL_CAN_JUMP = 0x1, /* the player has the ability Jump */
        CONTROL_HAS_CONTROLLER = 0x2,
        CONTROL_POSITION = 0x4, /* the player follows m_position */
        CONTROL_ROTATION = 0x8  /* the player follows m_rotation */
    };
    enum Flag { FLAG_END = 0 };

    ExternalControl(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ExternalControl();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsExternalControl. With CONTROL_HAS_CONTROLLER sends the controller a
     * RideCommand, unless it does not exist any more. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* With CONTROL_HAS_CONTROLLER sends the controller a LeaveCommand, unless it does not exist any
     * more. */
    virtual void Finalize(Type::Id nextId);
    /* EndExternalControlCommand (0x12C) sets FLAG_END. */
    virtual void OnCommand(CharCommand *command);
    /* Moves and turns the player as m_controlFlags says. Requests Fall when FLAG_END is set or the
     * controller does not exist any more. */
    virtual void Update(float dt);
    /* Empty. */
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ boost::weak_ptr<CharInfo> m_controller;
    /* 0x24 */ const Vector3 *m_position;
    /* 0x28 */ const UnkRotation3 *m_rotation;
    /* 0x2C */ u32 m_controlFlags;           /* ControlFlag */
    /* 0x30 */ UnkBitFlags_80014E04 m_flags; /* Flag */
};
CHECK_SIZEOF(ExternalControl, 0x34);

extern const BehaviorDesc g_externalControlBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
