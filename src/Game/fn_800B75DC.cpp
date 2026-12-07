/* Player utility functions (USA (GUPE8P) 0x800B75DC..0x800B8310): queries on CharInfo /
 * Player::PlayerBase flags and state, pickup throwing, ring scattering, and player reset/warp
 * commands. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * Preconditions:
 * - fn_800B75DC: when charInfo resolves to a Player::PlayerBase, field_0x254 must be non-null.
 * - fn_800B7B58, fn_800B7BCC, fn_800B7D48: player must be non-null; fn_800B7BCC also requires
 *   player->field_0x240 to be non-null when a held PickupCharInfo is present.
 * - fn_800B7D48: when bit 0x20 of player->field_0xA8 is set, both player->field_0x23C and its
 *   implementation must be live (fn_800A28EC dereferences both unchecked). On the ring path,
 *   count is capped only from above at fn_8016F280(&entry->field_0x28) (no lower clamp at 0);
 *   ScatteringRing::Create is skipped when count <= 0, while fn_80178B20(entry, -count) is still
 *   called with -count.
 * - fn_800B7EF8: checks target.expired() and then dereferences target.lock() without a null test,
 *   so the target must remain live between expired() and lock().
 * - fn_800B8000: when target resolves to a Player::PlayerBase, field_0x22C must be non-null
 *   (dereferenced unchecked); fn_800B7F88 also requires position and rotation to be non-null. */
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
#include "Game/UnkManager_80079808.h"
#include "Game/fn_800B8000.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

extern "C" void fn_80178B20(UnkEntry_80178B5C *entry, s32 delta);

namespace Player {

/* Player::ResetCameraCommand (class name from RTTI on vtable 0x80520E14, with
 * Player::PlayerCommand as its base): 0x14-byte command with id 0x136. */
class ResetCameraCommand : public PlayerCommand {
  public:
    ResetCameraCommand(int arg0) : PlayerCommand(0x136, arg0) {}
    virtual ~ResetCameraCommand();
    virtual void fn_80099898();
};
CHECK_SIZEOF(ResetCameraCommand, 0x14);

/* Player::ResetCommand (class name from RTTI on vtable 0x80520C70, with
 * Player::PlayerCommand as its base): 0x14-byte command constructed by fn_80099854. */
class ResetCommand : public PlayerCommand {
  public:
    ResetCommand();
    virtual ~ResetCommand();
};
CHECK_SIZEOF(ResetCommand, 0x14);

/* Player::CancelActingCommand (class name from RTTI on vtable 0x80520E40, with
 * Player::PlayerCommand as its base): 0x14-byte command constructed by fn_80099AD4. */
class CancelActingCommand : public PlayerCommand {
  public:
    CancelActingCommand(int arg0);
    virtual ~CancelActingCommand();
};
CHECK_SIZEOF(CancelActingCommand, 0x14);

/* Player::ToSuperCommand (class name from RTTI on vtable 0x80520EF0, with
 * Player::PlayerCommand as its base): 0x18-byte command constructed by fn_8009A0CC. */
class ToSuperCommand : public PlayerCommand {
  public:
    ToSuperCommand(bool arg0);
    virtual ~ToSuperCommand();

    /* 0x14 */ u32 field_0x14;
};
CHECK_SIZEOF(ToSuperCommand, 0x18);

} // namespace Player

SetAngleCommand::SetAngleCommand(const UnkRotation3 &angles, int order, int arg1)
    : CharCommand(3, arg1), m_angles(angles), m_order(order) {}

extern "C" {

void fn_800B8000(const boost::weak_ptr<CharInfo> &target, const Fn8040Vector3 &position,
                 const UnkRotation3 &rotation) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(target.lock());
    if (player.get() != 0) {
        player->field_0x22C->fn_800A7F14(Player::Behavior::InitializeArgs(0));
        player->fn_801DC980(new ClrVelocityCommand(0));
        player->fn_801DC980(new SetPositionCommand(position, 0));
        player->fn_801DC980(new SetAngleCommand(rotation, 2, 0));
        player->fn_801DC980(new Player::ResetCameraCommand(0));
        player->fn_801DC980(new Player::CancelActingCommand(0));
    }
}

void fn_800B7F88(int playerIndex, const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    boost::weak_ptr<CharInfo> charInfo = fn_800A8B74(fn_80074194(), playerIndex);
    fn_800B8000(charInfo, *position, *rotation);
}

void fn_800B7EF8(const boost::weak_ptr<CharInfo> &target) {
    if (!target.expired()) {
        boost::shared_ptr<CharInfo> charInfo = target.lock();
        charInfo->fn_801DC980(new Player::ResetCommand());
    }
}

void fn_800B7E44(int playerIndex) {
    boost::shared_ptr<CharInfo> charInfo = fn_800A8B74(fn_80074194(), playerIndex).lock();
    if (charInfo.get() != 0) {
        charInfo->fn_801DC980(new Player::ToSuperCommand(true));
    }
}

void fn_800B7D48(const boost::shared_ptr<Player::PlayerBase> &player, s32 count) {
    s32 entryIndex = player->field_0x54;
    if (entryIndex < 0) {
        return;
    }
    if (fn_8006CD78(player->field_0xA8.field_0x0, 0x20)) {
        fn_800A28EC(player->field_0x23C);
        return;
    }
    if (fn_8006CD78(player->field_0xA8.field_0x0, 0x24)) {
        return;
    }
    if (player->field_0x214.Test(1)) {
        return;
    }
    UnkEntry_80178B5C *entry = fn_80178B5C(fn_80079808(), entryIndex);
    if (entry == 0) {
        return;
    }
    if (count > fn_8016F280(&entry->field_0x28)) {
        count = fn_8016F280(&entry->field_0x28);
    }
    if (count > 0) {
        ScatteringRing::UnkScatterRecord_800B7E40 record;
        record.position = player->m_position;
        record.num = count;
        ScatteringRing::ScatteringRing::Create(record, false);
    }
    fn_80178B20(entry, -count);
}

void fn_800B7BCC(const boost::shared_ptr<Player::PlayerBase> &player) {
    boost::shared_ptr<PickupCharInfo> pickup = player->fn_80073604().lock();
    if (pickup.get() != 0) {
        pickup->fn_801DC980(new ThrowCommand(player->field_0x260, player->field_0xE8));
        player->fn_800735FC();
        player->field_0x240->fn_80305CA8(0x17);
    }
}

bool fn_800B7B58(const boost::shared_ptr<Player::PlayerBase> &player) {
    if (fn_8006CD78(player->field_0xA8.field_0x0, 2)) {
        return false;
    }
    return !(fn_8040CF90(player->field_0x18, player->field_0xE8) >= 0.0f);
}

bool fn_800B7AD0(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return fn_8006CD78(player->field_0xA8.field_0x0, 2);
    }
    return false;
}

bool fn_800B7A48(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return fn_8006CD78(player->field_0xA8.field_0x0, 6);
    }
    return false;
}

bool fn_800B79C0(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return fn_8006CD78(player->field_0xA8.field_0x0, 8);
    }
    return false;
}

bool fn_800B7938(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return fn_8006CD78(player->field_0xA8.field_0x0, 0xF);
    }
    return false;
}

bool fn_800B78B0(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return fn_8006CD78(player->field_0xA8.field_0x0, 0xA);
    }
    return false;
}

bool fn_800B7828(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return fn_8006CD78(player->field_0xA8.field_0x0, 0x29);
    }
    return false;
}

bool fn_800B77A0(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerBase> player =
        boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo);
    if (player.get() != 0) {
        return fn_8006CD78(player->field_0xA8.field_0x0, 0x12);
    }
    return false;
}

bool fn_800B7694(const boost::shared_ptr<CharInfo> &charInfo) {
    boost::shared_ptr<Player::PlayerObject> player =
        boost::dynamic_pointer_cast<Player::PlayerObject>(charInfo);
    if (player.get() != 0 && player->field_0x64 < 0x10) {
        return true;
    }
    return false;
}

boost::weak_ptr<CharInfo> fn_800B75DC(const boost::weak_ptr<CharInfo> &charInfo) {
    if (!charInfo.expired()) {
        boost::shared_ptr<Player::PlayerBase> player =
            boost::dynamic_pointer_cast<Player::PlayerBase>(charInfo.lock());
        if (player.get() != 0) {
            return player->field_0x254->fn_800AADA4(1);
        }
    }
    return boost::weak_ptr<CharInfo>();
}

} // extern "C"
