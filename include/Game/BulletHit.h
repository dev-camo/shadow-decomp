#ifndef GAME_BULLETHIT_H
#define GAME_BULLETHIT_H

#include "Game/CharaColliAttack.h"
#include "Game/CullingGroup.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace Weapon {
namespace Bullet {

class BulletParam;

/* What a bullet hits on its way from one point to another (name inferred). The tests in
 * Game/BulletUtility.cpp return it, and the callbacks of the bullet's attack get its address in
 * AttackCallbackParam::m_payload. The copy constructor (USA (GUPE8P) 0x80052844) and the destructor
 * (0x800528C4) are implicit: both copies are byte for byte the members this compiler generates, and
 * the laser bullet's hit record keeps its constructor and destructor out of line (0x80220F14 and
 * 0x80220EC8), which it does only when they call inline members of this class. */
class BulletHit {
  public:
    /* Without anything hit: the vectors and the two words are 0, there is no m_charInfo and no
     * surface. m_attackResult keeps what was in its place (see Game/Bullet.cpp). */
    BulletHit(bool isHit);
    /* With these three vectors in place of 0 (inferred from USA (GUPE8P) 0x80057428). */
    BulletHit(bool isHit, const Vector3 &position, const Vector3 &normal, const Vector3 &movement)
        : m_position(position), m_normal(normal), m_movement(movement), m_rangeAttr(0),
          m_rangeKind(0), m_isHit(isHit), m_isSurface(false) {}

    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ Vector3 m_normal;
    /* The way that was tested: its end minus its start. */
    /* 0x18 */ Vector3 m_movement;
    /* The owner of what was hit. Only fn_8005A9D0 sets it. */
    /* 0x24 */ boost::weak_ptr<CharInfo> m_charInfo;
    /* What CollisionResult::GetRangeAttr and GetRangeKind return for what was hit. */
    /* 0x2C */ u32 m_rangeAttr;
    /* 0x30 */ u32 m_rangeKind;
    /* The bullet stops here. */
    /* 0x34 */ bool m_isHit;
    /* What was hit has no damage callback, like the ground (fn_8005AFE4 sets it for everything when
     * there is no attack). Bullets leave their marks only there. */
    /* 0x35 */ bool m_isSurface;
    /* The AttackResult of the last hit. A plain integer, as in the PS2 release (SLUS-21261), which
     * stores a word here (0x311D74) and a byte in AttackCallbackParam::m_result. */
    /* 0x38 */ s32 m_attackResult;
};
CHECK_SIZEOF(BulletHit, 0x3C);

} // namespace Bullet
} // namespace Weapon

extern "C" {
/* Follows the segment from start to end and returns where a bullet of the culling group stops on
 * it, leaving out what belongs to a character with the user ID of the attack's owner. An object
 * with a damage callback runs the callbacks of attack, with the address of the BulletHit as the
 * payload, and stops the bullet when they set m_isHit. Anything else stops the bullet at once, and
 * so does every object when attack is empty (behaviour from its body). */
Weapon::Bullet::BulletHit
fn_8005AFE4(int group, const Vector3 *start, const Vector3 *end,
            const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack);
/* The same for the laser bullet, with these differences (USA (GUPE8P) 0x8005A9D0; behaviour from
 * its body):
 * - It stores the owner of what is hit in m_charInfo, and the position on an object lies 0.01 m in
 *   front of it.
 * - It passes over objects that the attack has hit before (CharaColliAttack::HasHit), and over
 *   those with a damage callback when attack is empty.
 * - With stopAtHit, which the laser passes, an object stops the bullet whatever the callbacks say
 *   (0x8005AD1C-0x8005AD28; the parameter's name and its bool type, read with clrlwi 24, are
 *   inferred). */
Weapon::Bullet::BulletHit
fn_8005A9D0(int group, const Vector3 *start, const Vector3 *end,
            const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack,
            bool stopAtHit);
/* Tests what lies between the owner of params and the muzzle: calls fn_8005AFE4 for the segment
 * that ends at the position of params and begins at the point nearest to the owner on the line
 * through it along the direction. Hits nothing when the owner is gone (USA (GUPE8P) 0x8005B1F8;
 * behaviour from its body, the references are inferred). */
Weapon::Bullet::BulletHit
fn_8005B1F8(const Weapon::Bullet::BulletParam &params, int group,
            const boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack);
/* Returns what a bullet would hit first between start and end, leaving out what belongs to a
 * character with the user ID userID, unless that is -1 (USA (GUPE8P) 0x8005B2F0; behaviour from its
 * body). */
Weapon::Bullet::BulletHit fn_8005B2F0(int group, const Vector3 *start, const Vector3 *end,
                                      int userID);
/* As fn_8005B1F8, for a bullet that is not fired: calls fn_8005B2F0 with the owner's user ID (USA
 * (GUPE8P) 0x8005B490; behaviour from its body). */
Weapon::Bullet::BulletHit fn_8005B490(const Weapon::Bullet::BulletParam &params, int group);
}

/* Plays the effect of the mark that a bullet leaves where it hits a surface whose m_rangeAttr is
 * not 0 and lacks bit 0x20000. For kind 1 the effect is the entry of s_hitEffects at index
 * m_rangeKind; kinds 2 to 5 have the effects 0x199, 0x257, 0x25B and 0x25C; other kinds leave no
 * mark. The effect stands at the hit's position along its normal, has no owner and is not kept
 * (name inferred; USA (GUPE8P) 0x802B3FE8; behaviour from its body, the void return and the
 * reference are inferred). */
void PlayBulletHitEffect(int kind, const Weapon::Bullet::BulletHit &hit);

#endif
