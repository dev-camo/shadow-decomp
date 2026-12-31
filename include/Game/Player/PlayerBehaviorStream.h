#ifndef GAME_PLAYER_PLAYERBEHAVIORSTREAM_H
#define GAME_PLAYER_PLAYERBEHAVIORSTREAM_H

#include "Game/Player/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Stream (class name from RTTI): the player floats in the air stream of a fan
 * (ElecFan), 0x1C bytes. */
class Stream : public Behavior {
  public:
    Stream(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Stream();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Plays STATE_STREAM (blend 0.0f) and lets go of the object that the player holds. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    virtual void Finalize(Type::Id nextId);
    /* Requests Fall when a StreamCommand says that the fan lets go of the player. */
    virtual void OnCommand(CharCommand *command);
    /* Moves the player, which the input can steer. */
    virtual void Update(float dt);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);
};
CHECK_SIZEOF(Stream, 0x1C);

extern const BehaviorDesc g_streamBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
