#ifndef GAME_WEAPON_BULLET_BULLETMARK_H
#define GAME_WEAPON_BULLET_BULLETMARK_H

namespace Weapon {
namespace Bullet {

class BulletHit;

/* The marks that bullets leave on a surface. The names are those of the effects in the game's data
 * (common/CommonEffect.one), such as Bulletmark_GUNlaser; Kind and Id are inferred. An enumeration
 * in the original too: the value is a word in the GameCube releases (USA (GUPE8P) 0x80220B78) and a
 * single byte in the PS2 release (SLUS-21261, 0x4E8024), as the enumerations of the two compilers
 * are. */
namespace MarkKind {
enum Id {
    None = 0,
    /* Bulletmark_GUN_m, Bulletmark_GUN_g, Bulletmark_BK or none, by the kind of the surface. */
    Gun,
    Bk,
    GunLaser,
    BkSplit,
    BkRefract
};
} // namespace MarkKind

/* Plays the effect of the mark when hit is one on a surface whose m_rangeAttr is not 0 and lacks
 * bit 0x20000. The effect stands at the hit's position along its normal, has no owner and is not
 * kept (name inferred). */
void PlayMark(MarkKind::Id kind, const BulletHit &hit);

} // namespace Bullet
} // namespace Weapon

#endif
