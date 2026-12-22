#ifndef GAME_FN_800B8000_H
#define GAME_FN_800B8000_H

#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"

class CharInfo;

/* Sends the character that target refers to commands that place it, among them
 * ClrVelocityCommand, SetPositionCommand with position and SetAngleCommand with rotation
 * (behaviour inferred; the original name is unknown). It sends nothing when the character no
 * longer exists or when boost::dynamic_pointer_cast of it to Player::PlayerBase (0x80074630)
 * gives null. target, position and rotation are taken by const reference (inferred from the
 * callers: Game/BossSonicControlRestart.cpp passes temporary Fn8040Vector3 and UnkRotation3
 * values directly, and the SET_CHARACTOR gadget passes its reference parameter without a copy). */
extern "C" void fn_800B8000(const boost::weak_ptr<CharInfo> &target, const Fn8040Vector3 &position,
                            const UnkRotation3 &rotation);
/* Looks up playerIndex via fn_800A8B74(UnkManager_80074194::Instance(), playerIndex) and forwards
 * to fn_800B8000. */
extern "C" void fn_800B7F88(int playerIndex, const Fn8040Vector3 &position,
                            const UnkRotation3 &rotation);

#endif
