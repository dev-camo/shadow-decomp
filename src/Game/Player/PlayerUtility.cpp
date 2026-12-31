/* Functions that the rest of the game uses to ask something about a player or to do something to it
 * (USA (GUPE8P) 0x800B75DC..0x800B8310). File name inferred from the contents. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerUtility.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/PickupCharInfo.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerBehavior.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerEffect.h"
#include "Game/Player/PlayerExecuter.h"
#include "Game/Player/PlayerOption.h"
#include "Game/Gadget/Common/ScatteringRing.h"
#include "Game/Player/SoundBase.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

void WarpCharacter(const boost::weak_ptr<CharInfo> &target, const Vector3 &position,
                   const Angle3 &rotation) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(target.lock());
    if (player) {
        player->m_executer->ChangeBehavior(
            Player::Behavior::InitializeArgs(Player::Behavior::Type::Idle));
        player->ReceiveCommand(new ClrVelocityCommand(0));
        player->ReceiveCommand(new SetPositionCommand(position, 0));
        player->ReceiveCommand(new SetAngleCommand(rotation, ROTATE_ORDER_ZXY, 0));
        player->ReceiveCommand(new Player::ResetCameraCommand(0));
        player->ReceiveCommand(new Player::CancelActingCommand(0));
    }
}

void WarpPlayer(int playerId, const Vector3 &position, const Angle3 &rotation) {
    boost::weak_ptr<CharInfo> charInfo = PlayerManager::Instance()->GetPlayer(playerId);
    WarpCharacter(charInfo, position, rotation);
}

void ResetPlayer(const boost::weak_ptr<CharInfo> &target) {
    if (target.expired()) {
        return;
    }

    boost::shared_ptr<CharInfo> charInfo = target.lock();
    charInfo->ReceiveCommand(new Player::ResetCommand());
}

void ChangePlayerToSuper(int playerId) {
    boost::shared_ptr<CharInfo> charInfo = PlayerManager::Instance()->GetPlayer(playerId).lock();
    if (charInfo) {
        charInfo->ReceiveCommand(new Player::ToSuperCommand(true));
    }
}

void ScatterRings(const boost::shared_ptr<Player::PlayerBase> &player, s32 count) {
    s32 playerId = player->GetUserID();
    if (playerId < 0) {
        return;
    }
    if (player->m_status.Test(Player::PlayerStatus::Barrier)) {
        player->m_effect->ClearBarrier();
        return;
    }
    if (player->m_status.Test(Player::PlayerStatus::Super)) {
        return;
    }
    if (player->field_0x214.Test(1)) {
        return;
    }
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(playerId);
    if (!playerStatus) {
        return;
    }
    if (count > playerStatus->m_rings.Get()) {
        count = playerStatus->m_rings.Get();
    }
    if (count > 0) {
        ScatteringRing::ScatteringRingParams params;
        params.position = player->m_position;
        params.ringCount = count;
        ScatteringRing::ScatteringRing::Create(params, false);
    }
    playerStatus->AddRings(-count);
}

void ThrowHeldObject(const boost::shared_ptr<Player::PlayerBase> &player) {
    boost::shared_ptr<PickupCharInfo> pickup = player->GetHeldObject().lock();
    if (pickup) {
        pickup->ReceiveCommand(new ThrowCommand(player->m_self, player->m_worldUp));
        player->ClearHeldObject();
        player->m_sound->PlaySound(0x17);
    }
}

bool IsPlayerFalling(const boost::shared_ptr<Player::PlayerBase> &player) {
    if (player->m_status.Test(Player::PlayerStatus::OnGround)) {
        return false;
    }
    if (Dot(player->m_velocity, player->m_worldUp) >= 0.0f) {
        return false;
    }
    return true;
}

bool IsPlayerOnGround(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player) {
        return player->m_status.Test(Player::PlayerStatus::OnGround);
    }
    return false;
}

bool IsPlayerInHomingAttack(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player) {
        return player->m_status.Test(Player::PlayerStatus::HomingAttack);
    }
    return false;
}

bool IsPlayerGrinding(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player) {
        return player->m_status.Test(Player::PlayerStatus::Grind);
    }
    return false;
}

bool IsPlayerInStream(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player) {
        return player->m_status.Test(Player::PlayerStatus::Stream);
    }
    return false;
}

bool IsPlayerInElectricCircuit(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player) {
        return player->m_status.Test(Player::PlayerStatus::ElectricCircuit);
    }
    return false;
}

bool IsPlayerUnderExternalControl(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player) {
        return player->m_status.Test(Player::PlayerStatus::ExternalControl);
    }
    return false;
}

bool IsPlayerDead(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player) {
        return player->m_status.Test(Player::PlayerStatus::Dead);
    }
    return false;
}

bool CanPlayerPickUpWeapons(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerObject> player =
        boost::dynamic_pointer_cast<Player::PlayerObject>(charInfo);
    if (player && player->m_character < CHARACTER_2P_GUN_PINK) {
        return true;
    }
    return false;
}

boost::weak_ptr<CharInfo> GetExternalOption(const boost::weak_ptr<CharInfo> &charInfo) {
    if (!charInfo.expired()) {
        boost::shared_ptr<Player::PlayerBase> player =
            boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo.lock());
        if (player) {
            return player->m_options->GetOption(Player::PlayerOptions::OPTION_EXTERNAL);
        }
    }
    return boost::weak_ptr<CharInfo>();
}
