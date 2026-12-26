#ifndef GAME_PLAYERBEHAVIORSTREAM_H
#define GAME_PLAYERBEHAVIORSTREAM_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Stream (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player stream/fan-blown behaviour with id 0x18 (0x1C bytes). Parameter names are inferred. */
class Stream : public Behavior {
  public:
    Stream(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Stream();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Stream: plays motion 0x27 with blend 0.0f, sets the status bit Stream, and calls
     * m_player->DropHeldObject(). m_player and m_player->m_motion must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits Stream: clears the status bit Stream. m_player must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* For command type 0x122 (Player::StreamCommand, static_cast unchecked): when
     * StreamCommand::m_arg0 == 0, requests behaviour 2 via
     * m_player->m_executer->fn_800A7F14(InitializeArgs(2)) (the executer can decline, leaving
     * Stream active); always marks the command as received. command, m_player, and
     * m_player->m_executer (when m_type == 0x122 and m_arg0 == 0) must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Adds m_player->m_inputVector * 220.0f to m_player->field_0x24 via Vector3::Add, calls
     * m_player->UpdatePosition(), clears the status bit OnGround, and calls fn_8009728C(m_player,
     * 0). m_player must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a Stream for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
};
CHECK_SIZEOF(Stream, 0x1C);

} // namespace Behavior
} // namespace Player

/* Stream's behaviour record (placeholder name, USA GUPE8P address 0x804B0DF8). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0DF8;

#endif
