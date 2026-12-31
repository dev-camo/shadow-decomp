#ifndef GAME_WEAPON_BULLET_BULLETUTILITY_H
#define GAME_WEAPON_BULLET_BULLETUTILITY_H

#include "Game/Weapon/Bullet/BulletBase.h"
#include "Game/Weapon/Bullet/BulletHit.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

class CharInfo;

/* How a bullet starts and what it hits (all names here are inferred). */
namespace Weapon {
namespace Bullet {

/* Returns the motion with which a bullet starts: at the position of params, along their direction
 * with the given speed, to which the part of the shooter's velocity along the direction is added
 * when it is above 0, and turned to the pitch and yaw of the reversed direction with a zero roll.
 * The reference and the by-value result are inferred. */
BulletPosition InitMotion(const BulletParam &params, float speed);

/* Creates the attack object of a bullet: ATTACK_KIND_BULLET with the strength 5, the given damage,
 * the owner and the two callbacks. Nothing reads side. The callers pass the side of the bullet
 * there, in the PS2 release (SLUS-21261) as a byte (0x31282C). */
boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack>
CreateAttack(Side::Id side, boost::weak_ptr<CharInfo> owner, AttackCallback hitBeforeCallback,
             AttackCallback hitAfterCallback, float damage);

/* Follows the segment from start to end and returns where a bullet of the culling group stops on
 * it, leaving out what belongs to a character with the user ID of the attack's owner. An object
 * with a damage callback runs the callbacks of attack, with the address of the BulletHit as the
 * payload, and stops the bullet when they set m_isHit. Anything else stops the bullet at once, and
 * so does every object when attack is empty. */
BulletHit
TestHit(int cullingGroup, const Vector3 *start, const Vector3 *end,
        const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack);
/* The same for a bullet that is not fired (EstimateHit): returns what it would hit first, leaving
 * out what belongs to a character with the user ID userID, unless that is -1. */
BulletHit TestHit(int cullingGroup, const Vector3 *start, const Vector3 *end, int userID);

/* TestHit for the laser bullet, with these differences:
 * - It stores the owner of what is hit in m_charInfo, and the position on an object lies 0.01 m in
 *   front of it.
 * - It passes over objects that the attack has hit before (CharaColliAttack::HasHit), and over
 *   those with a damage callback when attack is empty.
 * - With stopAtHit, which the laser passes, an object stops the bullet whatever the callbacks say
 *   (USA (GUPE8P) 0x8005AD1C-0x8005AD28; its bool type, read with clrlwi 24, is inferred). */
BulletHit
TestLaserHit(int cullingGroup, const Vector3 *start, const Vector3 *end,
             const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack,
             bool stopAtHit);

/* Tests what lies between the owner of params and the muzzle: calls TestHit for the segment that
 * ends at the position of params and begins at the point nearest to the owner on the line through
 * it along the direction. Hits nothing when the owner is gone. The references are inferred. */
BulletHit
TestMuzzleHit(const BulletParam &params, int cullingGroup,
              const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack);
/* The same for a bullet that is not fired, with the owner's user ID. */
BulletHit TestMuzzleHit(const BulletParam &params, int cullingGroup);

} // namespace Bullet
} // namespace Weapon

#endif
