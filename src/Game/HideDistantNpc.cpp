/* Game/HideDistantNpc.cpp (file name inferred from the contents; USA (GUPE8P)
 * 0x801F42C8..0x801F4498). The function is a file of its own: it follows EggGun's static
 * initialiser, which ends that file, and precedes Game/ElecCoreProgram.cpp. */
#include "Game/HideDistantNpc.h"
#include "Game/Npc.h"
#include "Game/PlayerControl.h"
#include "Game/PlayerController.h"
#include "Game/CameraManager.h"
#include "boost/shared_ptr.hpp"

using Player::PlayerBase;
using Player::Control::InitializeArgs;
using Player::Npc::Npc;
using SonicteamUSA::System::Camera::CameraManager;

bool HideDistantNpc(const boost::weak_ptr<PlayerBase> &character, const Vector3 &position) {
    boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(character.lock());
    if (npc.get() != 0) {
        if (npc->IsDisappearing()) {
            return true;
        }

        float maxDistance = npc->GetMaxDistance();
        if (npc->IsActive()) {
            boost::shared_ptr<PlayerBase> followed = npc->GetFollowTarget().lock();
            if (followed.get() != 0 && DistanceSquared(npc->m_position, followed->m_position) >
                                           maxDistance * maxDistance) {
                npc->m_controller->ChangeControl(InitializeArgs(Player::Control::Type::Restart));
                return true;
            }
        } else if (DistanceSquared(position, CameraManager::Instance()->GetStart(0)) >
                   maxDistance * maxDistance) {
            npc->Disappear();
            return true;
        }
    }
    return false;
}
