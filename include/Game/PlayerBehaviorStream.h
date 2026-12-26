#ifndef GAME_PLAYERBEHAVIORSTREAM_H
#define GAME_PLAYERBEHAVIORSTREAM_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Stream (class name from RTTI, with Player::Behavior::Behavior as its base): the
 * player stream/fan-blown behaviour (0x1C bytes). Parameter names are inferred. */
class Stream : public Behavior {
  public:
    Stream(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Stream();
    /* Always returns true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters Stream: plays motion 0x27 with blend 0.0f, sets the status bit Stream, and calls
     * m_player->DropHeldObject(). m_player and m_player->m_motion must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits Stream: clears the status bit Stream. m_player must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* For command type 0x122 (Player::StreamCommand, static_cast unchecked): when
     * StreamCommand::m_arg0 == 0, requests Fall via
     * m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Fall)) (the executer can decline,
     * leaving Stream active); always marks the command as received. command, m_player, and
     * m_player->m_executer (when m_type == 0x122 and m_arg0 == 0) must be non-null (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* Adds m_player->m_inputVector * 220.0f to m_player->field_0x24 via Vector3::Add, calls
     * m_player->UpdatePosition(), clears the status bit OnGround, and calls
     * MoveWithCollision(m_player, 0). m_player must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a Stream for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);
};
CHECK_SIZEOF(Stream, 0x1C);

extern const BehaviorDesc g_streamBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
