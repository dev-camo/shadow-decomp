#ifndef GAME_PLAYERBEHAVIORLINEHANG_H
#define GAME_PLAYERBEHAVIORLINEHANG_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;
class CharInfo;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsLineHang (class name from RTTI): the arguments for LineHang, 0x18
 * bytes. TouchLineCommand builds them. The names of the members are inferred. */
class InitializeArgsLineHang : public InitializeArgs {
  public:
    /* line is passed by value: TouchLineCommand::fn_801D9CFC (USA (GUPE8P) 0x8009BF04) copies it
     * before it calls the constructor (0x8009C038). */
    InitializeArgsLineHang(const boost::weak_ptr<CharInfo> &charInfo,
                           boost::weak_ptr<Sonicteam::System::Geometry::Line> line)
        : InitializeArgs(Type::LineHang), m_charInfo(charInfo), m_line(line) {}
    virtual ~InitializeArgsLineHang() {}

    /* 0x08 */ boost::weak_ptr<CharInfo> m_charInfo; /* to which the line belongs */
    /* 0x10 */ boost::weak_ptr<Sonicteam::System::Geometry::Line> m_line;
};
CHECK_SIZEOF(InitializeArgsLineHang, 0x18);

/* Player::Behavior::LineHang (class name from RTTI): the player hangs on a line, for example a bar
 * or a pole, and moves along it, 0x5C bytes. m_flags has its name from the debug display of the E3
 * 2005 prototype (G9SJ8P, 0x800A516C), which labels it "Flag"; the other names are inferred. */
class LineHang : public Behavior {
  public:
    enum Mode {
        MODE_HORIZONTAL = 0,
        MODE_VERTICAL /* the line is within 60 degrees of the direction of the gravity */
    };
    enum Flag {
        FLAG_AT_LOWER_END = 0, /* the player holds the lower end of the line */
        FLAG_CAN_LET_GO,       /* at the lower end, once the player has stopped sliding down */
        FLAG_ACTION_HELD       /* on a vertical line, while the action button is held */
    };

    LineHang(const boost::shared_ptr<PlayerBase> &player);
    virtual ~LineHang();
    /* args: InitializeArgsLineHang. False for a short time after the player has let go
     * (m_hangWaitTime), while it holds an object, and when it is not between the ends of the line.
     * Otherwise true
     * - for a horizontal line above the player,
     * - for a vertical line when the player is in the air and the line is in front of it, or was so
     *   one update before. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsLineHang. Stops the player, plays STATE_HANG or STATE_VERTICAL_HANG
     * (blend 2.0f) and sends the line's character a RideCommand. The player has the abilities Jump
     * and UseWeapon. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also sends the line's character a LeaveCommand. */
    virtual void Finalize(Type::Id nextId);
    /* - AccelerateInputCommand (1): passes the input on to the line's character.
     * - AccelerateCommand (6): makes the direction against this acceleration the up vector of the
     *   player in a stream; without an acceleration it is m_worldUp.
     * - StartJumpCommand (0x104): requests Stream in a stream; otherwise the command itself makes
     *   the player jump.
     * - StartActionCommand (0x106): on a horizontal line requests Fall, or Stream in a stream. On a
     *   vertical one the player slides down until EndActionCommand (0x107).
     * - TouchLineCommand (0x111): takes over the new line, if it belongs to the same character.
     * - StreamCommand (0x122): enters or leaves a stream. */
    virtual void OnCommand(CharCommand *command);
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* MODE_HORIZONTAL: input to the side makes the player move hand over hand (motion parameter
     * 1.0f to the right, -1.0f to the left). In a stream the player plays STATE_STREAM_HANG
     * instead. */
    void UpdateHorizontalHang(float dt);
    /* MODE_VERTICAL: the player climbs up with input up (motion parameter 1.0f) and slides down
     * with input down or while the action button is held (-1.0f). When it slides on after a stop at
     * the lower end, it requests Fall. Input to the side turns the player around the line. */
    void UpdateVerticalHang(float dt);
    /* Sets the status bits Stream and KeepUpVector. */
    void EnterStream();
    void LeaveStream();
    /* Returns the Mode for the line; MODE_HORIZONTAL when it no longer exists. */
    int GetHangMode(const boost::weak_ptr<Sonicteam::System::Geometry::Line> &line);
    /* Finds the point of the line that is closest to the hands and the direction in which the
     * player looks: across a horizontal line, and unchanged on a vertical one. */
    void UpdateAnchor();
    /* Returns the way from the player's position to its hands. */
    Vector3 GetHangOffset();
    /* Moves the player so that its hands hold the line at m_anchorPos, smoothly for the first 0.1
     * seconds, and turns it towards m_facing. */
    void MoveToHangPosition(float dt);

    /* 0x1C */ int m_mode;          /* Mode */
    /* 0x20 */ Vector3 m_anchorPos; /* the point of the line that the player holds */
    /* 0x2C */ Vector3 m_facing;
    /* 0x38 */ Vector3 m_streamUp;                   /* the player's up vector in a stream */
    /* 0x44 */ boost::weak_ptr<CharInfo> m_charInfo; /* to which the line belongs */
    /* 0x4C */ boost::weak_ptr<Sonicteam::System::Geometry::Line> m_line;
    /* 0x54 */ UnkBitFlags_80014E04 m_flags; /* Flag */
    /* 0x58 */ float m_blendTimer;           /* seconds until the player is at its place */
};
CHECK_SIZEOF(LineHang, 0x5C);

extern const BehaviorDesc g_lineHangBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
