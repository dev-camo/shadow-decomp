/* Player::Behavior::PickupObject (class name from RTTI): player object-pickup behaviour. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PlayerBehaviorPickupObject.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/PickupCharInfo.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/Target.h"
#include "Game/fn_80169BB0.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

static const char *s_name = "PickupObject";

/* Grab offset in player local space passed to PickupCommand (USA (GUPE8P) .bss 0x805767B0). */
static Fn8040Vector3 s_grabOffset(1.68f, 3.394f, 0.117f);

PickupObject::PickupObject(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, 0x15) {}

PickupObject::~PickupObject() {}

bool PickupObject::fn_802EB530(int, const InitializeArgs &args) {
    const InitializeArgsPickupObject &pickupArgs =
        dynamic_cast<const InitializeArgsPickupObject &>(args);
    if (pickupArgs.m_target.expired()) {
        return false;
    }
    boost::shared_ptr<Target> target = pickupArgs.m_target.lock();
    boost::shared_ptr<CharInfo> owner = target->m_info.lock();
    boost::shared_ptr<PickupCharInfo> pickup = boost::dynamic_pointer_cast<PickupCharInfo>(owner);
    if (!pickup) {
        return false;
    }
    return true;
}

void PickupObject::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsPickupObject &pickupArgs =
        dynamic_cast<const InitializeArgsPickupObject &>(args);
    fn_8007922C(m_player.get());
    m_player->field_0x230->fn_8006CB7C(0x19, 5.0f);
    fn_8007B470(&m_player->field_0x74,
                MotionEventCallback(boost::bind(&PickupObject::fn_8008BEE4, this, _1)));
    boost::shared_ptr<Target> target = pickupArgs.m_target.lock();
    boost::shared_ptr<CharInfo> owner = target->m_info.lock();
    m_target = boost::dynamic_pointer_cast<PickupCharInfo>(owner);
    m_flags.Clear();
    m_state = 0;
    m_player->fn_800735F8(m_target);
}

void PickupObject::fn_802EB454(int) {
    fn_800791BC(m_player.get());
    fn_8007AFE8(&m_player->field_0x74);
    m_target.reset();
    if (!m_flags.Test(1)) {
        m_player->fn_800735FC();
    }
}

void PickupObject::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0xE:
        m_flags.Set(1);
        command->m_flags |= 2;
        break;
    case 0xF:
        m_flags.Set(2);
        command->m_flags |= 2;
        break;
    }
}

void PickupObject::Update(float) {
    if (m_target.expired()) {
        m_flags.Set(3);
    } else {
        boost::shared_ptr<CharInfo> target(m_target.lock());
        switch (m_state) {
        case 0:
            if (m_flags.Test(0)) {
                target->fn_801DC980(new PickupCommand(m_player->field_0x260,
                                                      m_player->m_position +
                                                          fn_80079628(m_player.get(), s_grabOffset),
                                                      0.4f, m_player->field_0xE8));
                m_player->field_0x240->fn_80305CA8(0x16);
                m_state++;
            }
            break;
        case 1:
            if (m_flags.Test(1)) {
                fn_8034DF48(6, m_player->field_0x54);
                m_state++;
            }
            break;
        }
        if (fn_800A9E1C(m_player)) {
            m_player->field_0xA8.Set(0x3D);
            m_flags.Set(3);
        }
    }
    if (m_flags.Test(2) || m_flags.Test(3)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(0));
    }
}

void PickupObject::fn_8008BEE4(MotionEventArgs &event) {
    switch (event.field_0x0) {
    case 0x5000:
        switch (*static_cast<const int *>(event.field_0x4)) {
        case 1:
            m_flags.Set(0);
            break;
        }
        break;
    }
}

void PickupObject::fn_80076CA4() {}

Behavior *PickupObject::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new PickupObject(player);
}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0AF8 = {
    Player::Behavior::PickupObject::Create, 0, 0};
