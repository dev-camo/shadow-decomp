#ifndef GAME_BOSS_BOSSCHARACOLLIIMPL_H
#define GAME_BOSS_BOSSCHARACOLLIIMPL_H

#include "Game/Boss/BossCharaColli.h"
#include "Game/System/SharedList.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
}
} // namespace System
} // namespace SonicteamUSA

/* BossCharaColli owns the collision objects. Boss control units such as
 * EggMecaCtrlUnit_AttackCallback reach the list through BossVarParam::m_charaColli. */
class BossCharaColli::Impl {
  public:
    /* With character info, a motion and a collision table, try to create one collision object per
     * record up to the one with no ranges and index -1. If a record specifies both sources, the
     * collision object made from the resource replaces the one made from the ranges. Keep only
     * non-null collision objects, request hit info for each and copy its attack settings if
     * CreateAttack returns a weak pointer that locks. */
    Impl(BossVarParam *param);
    ~Impl();

    /* The constructor advances past every record (USA 0x801797BC). Update advances only after a
     * non-null collision object (0x801790D8), so a failed creation pairs later collision objects
     * with earlier records.
     *
     * When m_damageDisabled differs from the saved byte, each live attack takes its m_attackEnabled
     * from m_battleActive. It can take damage only if the record allows it and m_damageDisabled is
     * zero. A change to m_battleActive alone has no effect here.
     *
     * With a push sphere and a hit list, add up the push vectors for hits with a collision detail
     * and scale the sum by the three push ratios before moving the boss. */
    void Update(float dt);

    /* 0x00 */ SharedList<SonicteamUSA::System::CharaColli::CharaColliBase> m_collis;
    /* 0x10 */ BossVarParam *m_param;
    /* Starts at 1. Update saves m_param->m_damageDisabled after walking the collision objects. */
    /* 0x14 */ u8 m_prevDamageDisabled;
};
CHECK_SIZEOF(BossCharaColli::Impl, 0x18);
CHECK_OFFSETOF(BossCharaColli::Impl, m_prevDamageDisabled, 0x14);

#endif
