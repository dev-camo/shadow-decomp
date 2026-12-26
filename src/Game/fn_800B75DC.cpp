/* Player utility functions (USA (GUPE8P) 0x800B75DC..0x800B8310): queries on CharInfo /
 * Player::PlayerBase flags and state, pickup throwing, ring scattering, and player reset/warp
 * commands. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * Preconditions:
 * - fn_800B75DC: when charInfo resolves to a Player::PlayerBase, m_options must be non-null.
 * - fn_800B7B58, fn_800B7BCC, fn_800B7D48: player must be non-null; fn_800B7BCC also requires
 *   player->m_sound to be non-null when a held PickupCharInfo is present.
 * - fn_800B7D48: when the status bit Barrier is set, both player->m_effect and its implementation
 *   must be live (fn_800A28EC dereferences both unchecked). On the ring path, count is capped only
 *   from above at the player's rings (no lower clamp at 0); ScatteringRing::Create is skipped when
 *   count <= 0, while PlayerStageStatus::AddRings is still called with -count.
 * - fn_800B7EF8: checks target.expired() and then dereferences target.lock() without a null test,
 *   so the target must remain live between expired() and lock().
 * - fn_800B8000 (and fn_800B7F88): when target resolves to a Player::PlayerBase, m_executer must be
 *   non-null (dereferenced unchecked). */
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/PickupCharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerManage.h"
#include "Game/PlayerOption.h"
#include "Game/ScatteringRing.h"
#include "Game/SoundBase.h"
#include "Game/StageStatus.h"
#include "Game/fn_800B8000.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

SetAngleCommand::SetAngleCommand(const UnkRotation3 &angles, int order, int priority)
    : CharCommand(3, priority), m_angles(angles), m_order(order) {}

extern "C" {

void fn_800B8000(const boost::weak_ptr<CharInfo> &target, const Vector3 &position,
                 const UnkRotation3 &rotation) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(target.lock());
    if (player.get() != 0) {
        player->m_executer->ChangeBehavior(
            Player::Behavior::InitializeArgs(Player::Behavior::Type::Idle));
        player->ReceiveCommand(new ClrVelocityCommand(0));
        player->ReceiveCommand(new SetPositionCommand(position, 0));
        player->ReceiveCommand(new SetAngleCommand(rotation, 2, 0));
        player->ReceiveCommand(new Player::ResetCameraCommand(0));
        player->ReceiveCommand(new Player::CancelActingCommand(0));
    }
}

void fn_800B7F88(int playerIndex, const Vector3 &position, const UnkRotation3 &rotation) {
    boost::weak_ptr<CharInfo> charInfo = PlayerManager::Instance()->GetPlayer(playerIndex);
    fn_800B8000(charInfo, position, rotation);
}

void fn_800B7EF8(const boost::weak_ptr<CharInfo> &target) {
    if (!target.expired()) {
        boost::shared_ptr<CharInfo> charInfo = target.lock();
        charInfo->ReceiveCommand(new Player::ResetCommand());
    }
}

void fn_800B7E44(int playerIndex) {
    boost::shared_ptr<CharInfo> charInfo = PlayerManager::Instance()->GetPlayer(playerIndex).lock();
    if (charInfo.get() != 0) {
        charInfo->ReceiveCommand(new Player::ToSuperCommand(true));
    }
}

void fn_800B7D48(const boost::shared_ptr<Player::PlayerBase> &player, s32 count) {
    s32 entryIndex = player->field_0x54;
    if (entryIndex < 0) {
        return;
    }
    if (player->m_status.Test(Player::PlayerStatus::Barrier)) {
        fn_800A28EC(player->m_effect);
        return;
    }
    if (player->m_status.Test(Player::PlayerStatus::Super)) {
        return;
    }
    if (player->field_0x214.Test(1)) {
        return;
    }
    PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(entryIndex);
    if (playerStatus == 0) {
        return;
    }
    if (count > playerStatus->m_rings.Get()) {
        count = playerStatus->m_rings.Get();
    }
    if (count > 0) {
        ScatteringRing::UnkScatterRecord_800B7E40 record;
        record.position = player->m_position;
        record.num = count;
        ScatteringRing::ScatteringRing::Create(record, false);
    }
    playerStatus->AddRings(-count);
}

void fn_800B7BCC(const boost::shared_ptr<Player::PlayerBase> &player) {
    boost::shared_ptr<PickupCharInfo> pickup = player->GetHeldObject().lock();
    if (pickup.get() != 0) {
        pickup->ReceiveCommand(new ThrowCommand(player->m_self, player->m_worldUp));
        player->ClearHeldObject();
        player->m_sound->PlaySound(0x17);
    }
}

bool fn_800B7B58(const boost::shared_ptr<Player::PlayerBase> &player) {
    if (player->m_status.Test(Player::PlayerStatus::OnGround)) {
        return false;
    }
    return !(Dot(player->field_0x18, player->m_worldUp) >= 0.0f);
}

bool fn_800B7AD0(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return player->m_status.Test(Player::PlayerStatus::OnGround);
    }
    return false;
}

bool fn_800B7A48(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return player->m_status.Test(Player::PlayerStatus::HomingAttack);
    }
    return false;
}

bool fn_800B79C0(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return player->m_status.Test(Player::PlayerStatus::Grind);
    }
    return false;
}

bool fn_800B7938(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return player->m_status.Test(Player::PlayerStatus::Stream);
    }
    return false;
}

bool fn_800B78B0(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return player->m_status.Test(Player::PlayerStatus::ElectricCircuit);
    }
    return false;
}

bool fn_800B7828(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return player->m_status.Test(Player::PlayerStatus::ExternalControl);
    }
    return false;
}

bool fn_800B77A0(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return player->m_status.Test(Player::PlayerStatus::Dead);
    }
    return false;
}

bool fn_800B7694(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerObject> player =
        boost::dynamic_pointer_cast<Player::PlayerObject>(charInfo);
    if (player.get() != 0 && player->m_character < CHARACTER_2P_GUN_PINK) {
        return true;
    }
    return false;
}

boost::weak_ptr<CharInfo> fn_800B75DC(const boost::weak_ptr<CharInfo> &charInfo) {
    if (!charInfo.expired()) {
        boost::shared_ptr<Player::PlayerBase> player =
            boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo.lock());
        if (player.get() != 0) {
            return player->m_options->GetOption(Player::PlayerOptions::OPTION_EXTERNAL);
        }
    }
    return boost::weak_ptr<CharInfo>();
}

} // extern "C"
