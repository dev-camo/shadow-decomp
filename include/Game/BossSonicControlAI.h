#ifndef GAME_BOSSSONICCONTROLAI_H
#define GAME_BOSSSONICCONTROLAI_H

#include "boost/shared_ptr.hpp"

namespace Player {
namespace Control {
class ControlBase;
} // namespace Control
namespace Npc {
class Npc;
namespace BossSonic {
struct BossSonicWork;
} // namespace BossSonic
} // namespace Npc
} // namespace Player

extern "C" {
/* Allocates Boss Sonic's AI control (an unnamed-namespace subclass of
 * Player::Control::ControlBase, 0x30 bytes, id 2, name "BossSonicAI", in
 * Game/BossSonicControlAI.cpp) for npc and work. Returns null if operator new fails. The
 * constructor registers the four desires in work's desire manager, so work must be non-null.
 *
 * Behaviour and signature inferred from the body (USA (GUPE8P) 0x8029499C) and its callers in
 * SonicTypeControl's factory (0x8029540C and 0x80295440), which convert the result to a
 * shared_ptr<ControlBase>. */
Player::Control::ControlBase *
fn_8029499C(const boost::shared_ptr<Player::Npc::Npc> &npc,
            const boost::shared_ptr<Player::Npc::BossSonic::BossSonicWork> &work);
}

#endif
