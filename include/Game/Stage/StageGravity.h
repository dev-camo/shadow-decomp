#ifndef GAME_STAGE_STAGEGRAVITY_H
#define GAME_STAGE_STAGEGRAVITY_H

#include "Game/Math/Geometry.h"
#include <dolphin/types.h>

/* The stage's gravity direction (file and symbol names inferred except for GetVector; the original
 * file name is unknown; behaviour inferred from the gravity gadgets). The pointer
 * g_stageGravityState refers to a separately allocated four-byte StageGravityState holding the
 * current direction index in the file's table of six directions (0x8058436C in USA (GUPE8P)): +y,
 * -y, +x, -x, +z and -z. */
class StageGravityState;

extern "C" {
extern StageGravityState *g_stageGravityState;
/* Creates the state object with index 0 unless it exists (called from the initialize hooks of
 * GravityChangeCollision, GravityChangeSwitch, GravityChangeZone and GravitySignBoard). */
void CreateStageGravityState(void);
/* Deletes the state object (called from the same gadgets' finalize hook). */
void DestroyStageGravityState(void);
/* The current index, or 0 when the state object does not exist. */
int GetStageGravityDirection(void);
/* Stores index, then sends a Player::SetGravityCommand carrying the new direction vector to the
 * character info that PlayerManager::GetPlayer returns for g_player1Id, when it still exists, and
 * to those NpcManager::GetNpc returns for 1 to 13 that have not expired (which characters these are
 * is not understood). A command whose allocation fails is passed on as null. Does nothing when the
 * state object does not exist. */
void SetStageGravityDirection(int index);
}

namespace Gravity {
namespace Utility {

/* The vector of direction (0 to 5, unchecked) in the table of directions. In the North American
 * Xbox release, 0x57EC0 passes an assert string naming the function and its parameter type,
 * EDirection, to the stub at 0xE53B0 (single ret). Whether Utility is a namespace or a class is
 * not known. */
const Vector3 *GetVector(int direction);

} // namespace Utility
} // namespace Gravity

extern "C" {
/* The default gravity direction (0, 1, 0), built by the same start-up code (USA (GUPE8P)
 * 0x80293B74) that fills the table of directions, whose first entry is a copy of it;
 * GravitySignBoard takes it as the reference direction its model faces when unturned (name and
 * purpose inferred). */
extern const Vector3 g_defaultGravityDirection;
}

#endif
