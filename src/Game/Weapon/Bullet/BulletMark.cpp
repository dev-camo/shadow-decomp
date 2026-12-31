/* The marks that the bullets of guns and lasers leave on a surface (USA (GUPE8P) 0x802B3FE8). File
 * name inferred from the alphabetical link order of the North American Xbox release (see
 * Weapon.cpp), where the file stands between BulletManagerTask.cpp and BulletModel.cpp
 * (0x27AC30), and from the names of its effects: common/CommonEffect.one, the file with the
 * effects, calls the six Bulletmark_GUN_m, Bulletmark_GUN_g, Bulletmark_BK, Bulletmark_GUNlaser,
 * Bulletmark_BKsplit and Bulletmark_BKrefract. */
#include "Game/Weapon/Bullet/BulletMark.h"

#include "Game/Common/CharInfo.h"
#include "Game/Weapon/Bullet/BulletHit.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Weapon/WeaponEffect.h"
#include "boost/weak_ptr.hpp"

/* The marks of MarkKind::Gun by the kind of the surface (m_surfaceKind of the hit): only 1, 5 and 9
 * have one. */
static const int s_gunMarks[16] = {
    -1,                             /* 0 */
    COMMON_EFFECT_BULLETMARK_GUN_M, /* 1 */
    -1,                             /* 2 */
    -1,                             /* 3 */
    -1,                             /* 4 */
    COMMON_EFFECT_BULLETMARK_GUN_G, /* 5 */
    -1,                             /* 6 */
    -1,                             /* 7 */
    -1,                             /* 8 */
    COMMON_EFFECT_BULLETMARK_BK,    /* 9 */
    -1,                             /* 10 */
    -1,                             /* 11 */
    -1,                             /* 12 */
    -1,                             /* 13 */
    -1,                             /* 14 */
    -1,                             /* 15 */
};

namespace Weapon {
namespace Bullet {

void PlayMark(MarkKind::Id kind, const BulletHit &hit) {
    if (hit.m_isHit && hit.m_isSurface && hit.m_rangeAttr != 0 && !(hit.m_rangeAttr & 0x20000)) {
        int effect = -1;
        switch (kind) {
        case MarkKind::Gun:
            effect = s_gunMarks[hit.m_surfaceKind];
            break;
        case MarkKind::Bk:
            effect = COMMON_EFFECT_BULLETMARK_BK;
            break;
        case MarkKind::GunLaser:
            effect = COMMON_EFFECT_BULLETMARK_GUNLASER;
            break;
        case MarkKind::BkSplit:
            effect = COMMON_EFFECT_BULLETMARK_BKSPLIT;
            break;
        case MarkKind::BkRefract:
            effect = COMMON_EFFECT_BULLETMARK_BKREFRACT;
            break;
        }

        if (effect >= 0) {
            PlayEffect(hit.m_position, hit.m_normal, effect,
                       boost::weak_ptr<CharInfo>(g_noCharInfo));
        }
    }
}

} // namespace Bullet
} // namespace Weapon
