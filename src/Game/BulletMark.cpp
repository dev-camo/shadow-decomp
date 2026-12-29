/* The marks that the bullets of guns and lasers leave on a surface (USA (GUPE8P) 0x802B3FE8). File
 * name inferred from the alphabetical link order of the North American Xbox release (see
 * Game/Weapon.cpp), where the file stands between BulletManagerTask.cpp and BulletModel.cpp
 * (0x27AC30), and from the names of its effects: common/CommonEffect.one, the file with the
 * effects, calls the six Bulletmark_GUN_m, Bulletmark_GUN_g, Bulletmark_BK, Bulletmark_GUNlaser,
 * Bulletmark_BKsplit and Bulletmark_BKrefract. */
#include "Game/BulletMark.h"

#include "Game/CharInfo.h"
#include "Game/BulletHit.h"
#include "Game/WeaponEffect.h"
#include "boost/weak_ptr.hpp"

/* The marks of MarkKind::Gun by the kind of the surface (m_surfaceKind of the hit): only 1, 5 and 9
 * have one. */
static const int s_gunMarks[16] = {
    -1, 0x197, -1, -1, -1, 0x198, -1, -1, -1, 0x199, -1, -1, -1, -1, -1, -1,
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
            effect = 0x199;
            break;
        case MarkKind::GunLaser:
            effect = 0x257;
            break;
        case MarkKind::BkSplit:
            effect = 0x25B;
            break;
        case MarkKind::BkRefract:
            effect = 0x25C;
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
