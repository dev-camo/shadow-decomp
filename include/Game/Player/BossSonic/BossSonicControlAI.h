#ifndef GAME_PLAYER_BOSSSONIC_BOSSSONICCONTROLAI_H
#define GAME_PLAYER_BOSSSONIC_BOSSSONICCONTROLAI_H

#include "boost/shared_ptr.hpp"

namespace Player {
namespace Control {
class ControlBase;
} // namespace Control
namespace Npc {
class Npc;
namespace BossSonic {

struct BossSonicWork;

/* Allocates Boss Sonic's AI control (an unnamed-namespace subclass of Player::Control::ControlBase,
 * 0x30 bytes, name "BossSonicAI", in BossSonicControlAI.cpp) for npc and work. Returns null if
 * operator new fails. The constructor registers the four desires in work's desire manager, so work
 * must be non-null.
 *
 * Name, behaviour and signature inferred from the body (USA (GUPE8P) 0x8029499C) and its callers in
 * SonicTypeControl's factory, which convert the result to a shared_ptr<ControlBase>. */
Control::ControlBase *CreateControlAI(const boost::shared_ptr<Npc> &npc,
                                      const boost::shared_ptr<BossSonicWork> &work);

} // namespace BossSonic
} // namespace Npc
} // namespace Player

#endif
