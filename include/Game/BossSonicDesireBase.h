#ifndef GAME_BOSSSONICDESIREBASE_H
#define GAME_BOSSSONICDESIREBASE_H

#include "Game/BossSonic.h"
#include "Game/DiablonDesireBase.h"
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

#endif
