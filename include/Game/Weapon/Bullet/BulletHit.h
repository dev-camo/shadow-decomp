#ifndef GAME_WEAPON_BULLET_BULLETHIT_H
#define GAME_WEAPON_BULLET_BULLETHIT_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CullingGroup.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace Weapon {
namespace Bullet {

/* What a bullet hits on its way from one point to another (name inferred). The tests in
 * BulletUtility.cpp return it, and the callbacks of the bullet's attack get its address in
 * AttackCallbackParam::m_payload. The copy constructor (USA (GUPE8P) 0x80052844) and the destructor
 * (0x800528C4) are implicit: both copies are byte for byte the members this compiler generates, and
 * the laser bullet's hit record keeps its constructor and destructor out of line (0x80220F14 and
 * 0x80220EC8), which it does only when they call inline members of this class. */
class BulletHit {
  public:
    /* Without anything hit: the vectors and the two words are 0, there is no m_charInfo and no
     * surface. Inline in the original too: the copy (USA (GUPE8P) 0x80051B58) stands behind
     * EstimateHit in Bullet.cpp, the first function in the link that calls it, that of the
     * North American Xbox release (0x261BE0) among the functions of EmbeddedWeapons.cpp. */
    BulletHit(bool isHit)
        : m_position(g_zeroVector), m_normal(g_zeroVector), m_movement(g_zeroVector), m_charInfo(),
          m_rangeAttr(0), m_surfaceKind(0), m_isHit(isHit), m_isSurface(false) {
        //! @bug The original leaves this word unset. Homing::Update copies it even on a miss.
#ifndef SHADOW_MATCHING
        m_attackResult = 0;
#endif
    }
    /* With these three vectors in place of 0 (inferred from USA (GUPE8P) 0x80057428).
     * m_attackResult stays unset here as well, but Homing::OnHit, which gets the only hit that is
     * made this way, does not read it. */
    BulletHit(bool isHit, const Vector3 &position, const Vector3 &normal, const Vector3 &movement)
        : m_position(position), m_normal(normal), m_movement(movement), m_rangeAttr(0),
          m_surfaceKind(0), m_isHit(isHit), m_isSurface(false) {}

    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ Vector3 m_normal;
    /* The way that was tested: its end minus its start. */
    /* 0x18 */ Vector3 m_movement;
    /* The owner of what was hit. Only TestLaserHit sets it. */
    /* 0x24 */ boost::weak_ptr<CharInfo> m_charInfo;
    /* What CollisionResult::GetRangeAttr and GetSurfaceKind return for what was hit. */
    /* 0x2C */ u32 m_rangeAttr;
    /* 0x30 */ u32 m_surfaceKind;
    /* The bullet stops here. */
    /* 0x34 */ bool m_isHit;
    /* What was hit has no damage callback, like the ground. TestHit with an empty attack sets it
     * for everything. Bullets leave their marks only there. */
    /* 0x35 */ bool m_isSurface;
    /* The AttackResult of the last hit. A plain integer, as in the PS2 release (SLUS-21261), which
     * stores a word here (0x311D74) and a byte in AttackCallbackParam::m_result. */
    /* 0x38 */ s32 m_attackResult;
};
CHECK_SIZEOF_GC(BulletHit, 0x3C);

} // namespace Bullet
} // namespace Weapon

#endif
