/* The hit effect request of the laser and gun bullets (USA (GUPE8P) 0x802B3FE8). Its own file: the
 * effect id table is the only data it defines, and the next file's functions address their
 * .rodata from 0x804FDD78, the end of this table. Original file name unknown. */
#include "Game/CharInfo.h"
#include "Game/UnkResult_80051B58.h"
#include "Game/WeaponEffect.h"
#include "boost/weak_ptr.hpp"

/* The effect ids of hit kind 1, by the hit's field_0x30: only 1, 5 and 9 have one. */
static const int s_hitEffects[16] = {
    -1, 0x197, -1, -1, -1, 0x198, -1, -1, -1, 0x199, -1, -1, -1, -1, -1, -1,
};

void PlayBulletHitEffect(int kind, const UnkResult_80051B58 &hit) {
    if (hit.field_0x34 && hit.field_0x35 && hit.field_0x2C != 0 && !(hit.field_0x2C & 0x20000)) {
        int effect = -1;
        switch (kind) {
        case 1:
            effect = s_hitEffects[hit.field_0x30];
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
            Weapon::PlayEffect(hit.field_0x0, hit.field_0xC, effect,
                               boost::weak_ptr<CharInfo>(g_noCharInfo));
        }
    }
}
