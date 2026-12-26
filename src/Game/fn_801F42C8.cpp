/* An NPC control helper that player code and NpcControlFlyType call. It is a file of its own:
 * it follows EggGun's static initialiser, which ends that file, and precedes
 * Game/ElecCoreProgram.cpp, and it has no data. Original file name unknown. */
#include "Game/fn_801F42C8.h"
#include "Game/Npc.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerController.h"
#include "Game/UnkManager_80009548.h"
#include "boost/shared_ptr.hpp"

using Player::PlayerBase;
using Player::Control::InitializeArgs;
using Player::Npc::Npc;

extern "C" bool fn_801F42C8(const boost::weak_ptr<PlayerBase> &player, const Vector3 &position) {
    boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(player.lock());
    if (npc.get() != 0) {
        if (npc->fn_80073914()) {
            return true;
        }

        float range = npc->fn_8007382C();
        if (npc->fn_80073708()) {
            boost::shared_ptr<PlayerBase> followed = npc->fn_8007363C().lock();
            if (followed.get() != 0 &&
                DistanceSquared(npc->m_position, followed->m_position) > range * range) {
                npc->m_controller->ChangeControl(InitializeArgs(Player::Control::Type::Restart));
                return true;
            }
        } else if (DistanceSquared(position, UnkManager_80009548::Instance()->GetStart(0)) >
                   range * range) {
            npc->fn_80073964();
            return true;
        }
    }
    return false;
}
