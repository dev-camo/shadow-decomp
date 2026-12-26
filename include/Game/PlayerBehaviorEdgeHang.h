#ifndef GAME_PLAYERBEHAVIOREDGEHANG_H
#define GAME_PLAYERBEHAVIOREDGEHANG_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;
class CharInfo;
struct CharaColliMoveArgs;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsEdgeHang (class name from RTTI): the arguments for EdgeHang, 0x28
 * bytes. Fall builds them from what FindHangEdge returns. The constructor and the destructor are
 * defined in the class (inferred); their copies (0x80080BA0 and 0x80080B30 in USA (GUPE8P)) are in
 * Fall's file. The names of the members are inferred. */
class InitializeArgsEdgeHang : public InitializeArgs {
  public:
    InitializeArgsEdgeHang(const Vector3 &position, const Vector3 &normal,
                           const boost::weak_ptr<CharInfo> &charInfo)
        : InitializeArgs(Type::EdgeHang), m_position(position), m_normal(normal),
          m_charInfo(charInfo) {}
    virtual ~InitializeArgsEdgeHang() {}

    /* 0x08 */ Vector3 m_position;                   /* of the edge */
    /* 0x14 */ Vector3 m_normal;                     /* of the wall below the edge */
    /* 0x20 */ boost::weak_ptr<CharInfo> m_charInfo; /* to which the wall belongs; may be empty */
};
CHECK_SIZEOF(InitializeArgsEdgeHang, 0x28);

/* Player::Behavior::EdgeHang (class name from RTTI): the player hangs on an edge and climbs up or
 * lets go, 0x50 bytes. m_mode, m_restTime and m_passedUpTime have their names from the debug
 * display of the E3 2005 prototype (G9SJ8P, 0x8009A8B8), which labels them "Mode", "RestTime" and
 * "PassedUpTime"; the other names are inferred. */
class EdgeHang : public Behavior {
  public:
    enum Mode { MODE_HANG = 0, MODE_CLIMB };
    /* What the player does next while it hangs. */
    enum Action { ACTION_NONE = 0, ACTION_CLIMB, ACTION_LET_GO };

    EdgeHang(const boost::shared_ptr<PlayerBase> &player);
    virtual ~EdgeHang();
    /* False while the player holds an object and when the ground is less than 20 units below it. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsEdgeHang. Stops the player and plays STATE_EDGE_HANG. While the player
     * hangs, it moves along with the character to which the edge belongs (OnCharaColliMove). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* StartJumpCommand (0x104) makes the player climb, StartActionCommand (0x106) lets it go. */
    virtual void OnCommand(CharCommand *command);
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* MODE_HANG: after m_restTime the input decides too: forward climbs, back lets go. The player
     * also lets go when there is no wall in front of it any more. It then moves back with 50 units
     * a second, and the function requests Fall. */
    void UpdateHang(float dt);
    /* MODE_CLIMB: the player jumps up with 140 units a second and, when it falls again, moves
     * forward onto the edge. Requests Landing on the ground, and Fall after one second. */
    void UpdateClimb(float dt);
    /* The callback for the movement of the character to which the edge belongs (see
     * PlayerBase::SetMoveCallback): moves the edge and the player along with it. */
    void OnCharaColliMove(CharaColliMoveArgs &args);
    /* Brings the player closer to its place below the edge and turns it towards the wall. */
    void MoveToHangPosition(float dt);
    /* Returns whether there is a wall right in front of the player. */
    bool IsWallInFront();

    /* 0x1C */ int m_mode;           /* Mode */
    /* 0x20 */ int m_step;           /* of the mode */
    /* 0x24 */ int m_action;         /* Action */
    /* 0x28 */ float m_restTime;     /* seconds until the input counts */
    /* 0x2C */ float m_passedUpTime; /* seconds since the start of the climb */
    /* 0x30 */ Vector3 m_edgePos;
    /* 0x3C */ Vector3 m_edgeNormal;                 /* of the wall below the edge */
    /* 0x48 */ boost::weak_ptr<CharInfo> m_edgeInfo; /* to which the edge belongs */
};
CHECK_SIZEOF(EdgeHang, 0x50);

extern const BehaviorDesc g_edgeHangBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
