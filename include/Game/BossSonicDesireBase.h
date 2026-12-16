#ifndef GAME_BOSSSONICDESIREBASE_H
#define GAME_BOSSSONICDESIREBASE_H

#include "Game/BossSonic.h"
#include "Game/BossDesireBase.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Player {
namespace Npc {
namespace BossSonic {
namespace Desire {

/* Player::Npc::BossSonic::Desire::BossSonicDesireBase (class name from RTTI, with
 * Boss::Desire::DesireBase as its only base): Boss Sonic's counterpart of
 * Boss::Diablon::Desire::DiablonDesireBase, holding the shared BossSonicWork instead of the
 * Diablon. Constructor USA (GUPE8P) 0x80337BA4, destructor 0x80337B3C, OnSelect 0x80337B38
 * (empty). Method and member names are inferred. */
class BossSonicDesireBase : public Boss::Desire::DesireBase {
  public:
    BossSonicDesireBase(const boost::shared_ptr<BossSonicWork> &work, const char *name, s32 id);
    virtual ~BossSonicDesireBase();
    virtual void OnSelect();

    /* 0x14 */ boost::shared_ptr<BossSonicWork> m_work;

  private:
    BossSonicDesireBase(const BossSonicDesireBase &);
    BossSonicDesireBase &operator=(const BossSonicDesireBase &);
};
CHECK_SIZEOF(BossSonicDesireBase, 0x1C);

} // namespace Desire
} // namespace BossSonic
} // namespace Npc
} // namespace Player

extern "C" {
/* The factories of Boss Sonic's desires (placeholder names): fn_80337BF8 creates the CounterAttack
 * desire (Game/BossSonicDesireCounterAttack.cpp), fn_80337FE4 the Dodge desire
 * (Game/BossSonicDesireDodge.cpp), fn_80338394 the Move desire (Game/BossSonicDesireMove.cpp) and
 * fn_8033A000 the Attack desire (Game/BossSonicDesireAttack.cpp). BossSonic's setup (still
 * assembly, USA (GUPE8P) 0x80294CCC and 0x80294D10 for the first two, 0x80294C94 for Attack's)
 * converts each result to the shared_ptr<DesireBase> it registers, so each factory returns the
 * base pointer. The result is null when the allocation fails. */
boost::shared_ptr<Player::Npc::BossSonic::Desire::BossSonicDesireBase>
fn_80337BF8(const boost::shared_ptr<Player::Npc::BossSonic::BossSonicWork> &work);
boost::shared_ptr<Player::Npc::BossSonic::Desire::BossSonicDesireBase>
fn_80337FE4(const boost::shared_ptr<Player::Npc::BossSonic::BossSonicWork> &work);
boost::shared_ptr<Player::Npc::BossSonic::Desire::BossSonicDesireBase>
fn_80338394(const boost::shared_ptr<Player::Npc::BossSonic::BossSonicWork> &work);
boost::shared_ptr<Player::Npc::BossSonic::Desire::BossSonicDesireBase>
fn_8033A000(const boost::shared_ptr<Player::Npc::BossSonic::BossSonicWork> &work);
}

#endif
