#ifndef GAME_BOSSSONICCONTROLRESTART_H
#define GAME_BOSSSONICCONTROLRESTART_H

#include "Game/PlayerControl.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace Player {
namespace Npc {

class Npc;

namespace BossSonic {

/* Player::Npc::BossSonic::BossSonicWork (class name from boost::checked_deleter RTTI): shared
 * state held by Boss Sonic's controls. This is a minimal view containing only the two weak
 * pointers read by Game/BossSonicControlRestart.cpp (full size and other members are not
 * recovered). */
struct BossSonicWork {
    /* 0x00 */ u8 field_0x0[0x10];
    /* 0x10 */ boost::weak_ptr<Npc> m_npc;
    /* 0x18 */ boost::weak_ptr<CharInfo> m_target;
};
CHECK_OFFSETOF(BossSonicWork, m_npc, 0x10);
CHECK_OFFSETOF(BossSonicWork, m_target, 0x18);

} // namespace BossSonic
} // namespace Npc
} // namespace Player

extern "C" {
/* Allocates the Boss Sonic restart control (an unnamed-namespace subclass of
 * Player::Control::ControlBase, 0x1C bytes, id 4, name "BossSonicRestart") bound to work.
 * Returns null if operator new fails. work must be non-null; its m_npc weak pointer is locked
 * without a null check in the constructor (and in fn_8009E1A4 and Update), so the NPC and its
 * state (0x290) and controller (0x224) must be live when those methods run.
 *
 * Behaviour and signature inferred from the body (USA (GUPE8P) 0x8033D79C) and its caller at
 * 0x802954B8. */
Player::Control::ControlBase *
fn_8033D79C(const boost::shared_ptr<Player::Npc::BossSonic::BossSonicWork> &work);
}

#endif
