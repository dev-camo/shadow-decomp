/* HideDistantNpc.cpp (file name inferred from the contents; USA (GUPE8P)
 * 0x801F42C8..0x801F4498). The function is a file of its own: it follows EggGun's static
 * initialiser, which ends that file, and precedes ElecCoreProgram.cpp. */
#include "Game/Player/Npc/HideDistantNpc.h"
#include "Game/Player/Npc/Npc.h"
#include "Game/Player/PlayerControl.h"
#include "Game/Player/PlayerController.h"
#include "Game/Camera/CameraManager.h"
#include "boost/shared_ptr.hpp"

using Player::PlayerBase;
using Player::Control::InitializeArgs;
using Player::Npc::Npc;
using SonicteamUSA::System::Camera::CameraManager;

bool HideDistantNpc(const boost::weak_ptr<PlayerBase> &character, const Vector3 &position) {
    boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(character.lock());
    if (npc) {
        if (npc->IsDisappearing()) {
            return true;
        }

        float maxDistance = npc->GetMaxDistance();
        if (npc->IsActive()) {
            boost::shared_ptr<PlayerBase> followed = npc->GetFollowTarget().lock();
            if (followed && DistanceSquared(npc->m_position, followed->m_position) >
                                maxDistance * maxDistance) {
                npc->m_controller->ChangeControl(InitializeArgs(Player::Control::Type::Restart));
                return true;
            }
        } else if (DistanceSquared(position, CameraManager::Instance()->GetEye(0)) >
                   maxDistance * maxDistance) {
            npc->Disappear();
            return true;
        }
    }
    return false;
}
