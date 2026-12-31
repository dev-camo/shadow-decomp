#ifndef GAME_GADGET_GADGETCOLLISION_H
#define GAME_GADGET_GADGETCOLLISION_H

#include "boost/shared_ptr.hpp"

class CharInfo;
struct Vector3;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
} // namespace CharaColli
namespace Collision {
class CollisionResultList;
} // namespace Collision
} // namespace System
} // namespace SonicteamUSA

/* Helpers of the gadgets for the hits of a collision object, for attacks and for the world's
 * collision. All names are inferred, that of the file too. */

/* True when one of the hits is a player, but not the vehicle of one (CharInfo::IsPlayerCharacter);
 * false when hits is null. */
bool IsTouchedByPlayerCharacter(SonicteamUSA::System::Collision::CollisionResultList *hits);
/* True when one of the hits is a player or NPC (CharInfo::IsPlayerOrNpc); false when hits is
 * null. */
bool IsTouchedByPlayerOrNpc(SonicteamUSA::System::Collision::CollisionResultList *hits);

/* The character info that made the attack; null when it no longer exists. */
boost::shared_ptr<CharInfo>
GetAttacker(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
/* True when the attacker has ID_PLAYER, which the NPCs have as well, or the id of an internal or
 * external option. */
bool IsAttackedByPlayerOrNpc(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

/* True when the segment from start to end meets something in the world; stores the point in hit
 * then, unless hit is null. */
bool ProbeSegment(Vector3 *hit, const Vector3 &start, const Vector3 &end);

#endif
