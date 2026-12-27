/* The marks that the bullets of guns and lasers leave on a surface (USA (GUPE8P) 0x802B3FE8). File
 * name inferred from the alphabetical link order of the North American Xbox release (see
 * Game/Weapon.cpp), where the file stands between BulletManagerTask.cpp and BulletModel.cpp
 * (0x27AC30), and from the names of its effects: common/CommonEffect.one, the file with the
 * effects, calls the six Bulletmark_GUN_m, Bulletmark_GUN_g, Bulletmark_BK, Bulletmark_GUNlaser,
 * Bulletmark_BKsplit and Bulletmark_BKrefract. */
#include "Game/CharInfo.h"
#include "Game/BulletHit.h"
#include "Game/WeaponEffect.h"
#include "boost/weak_ptr.hpp"

/* The effect ids of hit kind 1, by the hit's m_rangeKind: only 1, 5 and 9 have one. */
static const int s_hitEffects[16] = {
    -1, 0x197, -1, -1, -1, 0x198, -1, -1, -1, 0x199, -1, -1, -1, -1, -1, -1,
};

void PlayBulletHitEffect(int kind, const Weapon::Bullet::BulletHit &hit) {
    if (hit.m_isHit && hit.m_isSurface && hit.m_rangeAttr != 0 && !(hit.m_rangeAttr & 0x20000)) {
        int effect = -1;
        switch (kind) {
        case 1:
            effect = s_hitEffects[hit.m_rangeKind];
            break;
        case 2:
            effect = 0x199;
            break;
        case 3:
            effect = 0x257;
            break;
        case 4:
            effect = 0x25B;
            break;
        case 5:
            effect = 0x25C;
            break;
        }

        if (effect >= 0) {
            Weapon::PlayEffect(hit.m_position, hit.m_normal, effect,
                               boost::weak_ptr<CharInfo>(g_noCharInfo));
        }
    }
}
