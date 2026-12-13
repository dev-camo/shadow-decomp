/* Player::Behavior::WallHang (class name from RTTI): player wall-hang and wall-slide behaviour.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/PlayerBehaviorWallHang.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SharedConstants.h"
#include "Game/SoundBase.h"
#include "Game/UnkObject_80169BB0.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/VehicleCharaColliMove.h"
#include "Game/fn_8004962C.h"
#include "Game/fn_800979E8.h"
#include "boost/bind.hpp"

namespace Player {
namespace Behavior {

static const char *s_name = "WallHang";
u32 lbl_805E4514 = 2;
u32 lbl_805E4518 = 0x200;

/* Matching workaround: UnkStartupFloat_800E2570 produces the dynamic startup float initializer in
 * __sinit_PlayerBehaviorWallHang_cpp (USA (GUPE8P) 0x800924A8) and .ctors entry (0x804A9CD8),
 * placing s_wallCheckOffset (4.0f) in .sbss instead of folding it into .sdata2. Revisit when the
 * original startup initializer expression is identified. */
static const float s_wallCheckOffset = UnkStartupFloat_800E2570(4.0f).value;

WallHang::WallHang(const boost::shared_ptr<PlayerBase> &player)
    : Behavior(player, s_name, 0xD)
/* Matching workaround: the original leaves m_wallHitCount unset in both the constructor and
 * fn_802EB4B8, and Update reads it in state 2 before resetting it if fn_80091528 has not fired.
 * Start at zero outside matching builds. Revisit if an earlier writer is found. */
#ifndef SHADOW_MATCHING
      ,
      m_wallHitCount(0)
#endif
{
}

WallHang::~WallHang() {}

bool WallHang::fn_802EB530(int, const InitializeArgs &) {
    return true;
}

void WallHang::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsWallHang *wallArgs = dynamic_cast<const InitializeArgsWallHang *>(&args);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0xE);
    fn_80076CA8(m_player->field_0xA8.field_0x0, 0x36);
    m_player->field_0xA0.Set(1);
    fn_8040CE60(&m_player->field_0x18);
    fn_800913C8(wallArgs->field_0x8);
    m_wallNormal = wallArgs->field_0x8;
    m_lockTimer = 0.125f;
    m_hangTimer = 2.0f;
    m_state = 0;
    m_wallInfo = wallArgs->field_0x14;
    {
        Vehicle::UnkCharaColliMoveRecord_803334A4 record;
        record.fn_803333A4(m_wallInfo);
        fn_80078E00(m_player.get(), record);
        fn_80076CA8(m_player->field_0xA8.field_0x0, 0x37);
    }
    m_player->field_0x240->fn_80305CA8(0x13);
    fn_8034DF48(10, m_player->field_0x54);
}

void WallHang::fn_802EB454(int) {
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0xD);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0xE);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x36);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x39);
    m_player->field_0xA0.Reset(1);
    fn_800858B0(&m_player->field_0x68);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x37);
    fn_80078DD4(m_player.get());
}

void WallHang::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x104:
        if (m_lockTimer <= 0.0f) {
            Fn8040Vector3 jumpDir(fn_80091228());
            Vehicle::UnkCharaColliMoveRecord_803334A4 *record = fn_80078DA0(m_player.get());
            if (record != 0) {
                boost::shared_ptr<CharInfo> wallChar(record->field_0x4.lock());
                if (wallChar) {
                    wallChar->fn_801DC980(
                        new WallJumpCommand(m_player->field_0x260, m_player->m_position));
                }
            }
            m_player->field_0x22C->fn_800A7F14(InitializeArgsWallJump(m_wallNormal, jumpDir));
        }
        command->m_flags |= 2;
        break;
    case 0x106:
        if (m_lockTimer <= 0.0f) {
            fn_80091640();
        }
        command->m_flags |= 2;
        break;
    }
}

void WallHang::Update(float dt) {
    m_lockTimer -= dt;
    if (m_lockTimer < 0.0f) {
        m_lockTimer = 0.0f;
    }
    m_hangTimer -= dt;
    if (m_hangTimer < 0.0f) {
        fn_80091640();
        return;
    }

    Fn8040Vector3 inputVec;
    if (m_lockTimer <= 0.0f) {
        inputVec = m_player->field_0xB8;
    } else {
        fn_8040CE60(&inputVec);
    }

    Fn8040Vector3 forward;
    forward = fn_800796DC(m_player.get());

    bool hasInput = fn_8040CF2C(inputVec) > 0.4f * 0.4f;
    m_inputDir = fn_8040CEE8(inputVec);

    switch (m_state) {
    case 0:
        if (hasInput && fn_8040CF90(inputVec, forward) > 0.0f) {
            m_state = 1;
        }
        {
            PlayerMotion *motion = m_player->field_0x230;
            int motionId = 0x12;
            if (m_side == 0) {
                motionId = 0x11;
            }
            motion->fn_8006CB7C(motionId, 5.0f);
        }
        if (!fn_80091598()) {
            fn_80091640();
        }
        break;
    case 1:
        fn_80076CA8(m_player->field_0xA8.field_0x0, 0);
        fn_80076CA8(m_player->field_0xA8.field_0x0, 0xD);
        fn_80076CC8(m_player->field_0xA8.field_0x0, 0xE);
        fn_80076CA8(m_player->field_0xA8.field_0x0, 0x39);
        m_player->field_0xF4 = m_wallNormal;
        fn_80086228(&m_player->field_0x68,
                    CollisionEventCallback(boost::bind(&WallHang::fn_80091528, this, _1)));
        m_state = 2;
        m_hangTimer = 1.0f;
        {
            PlayerMotion *motion = m_player->field_0x230;
            int motionId = 0x14;
            if (m_side == 0) {
                motionId = 0x13;
            }
            motion->fn_8006CB7C(motionId, 10.0f);
        }
        break;
    case 2:
        AddVector(&m_player->field_0x24, forward * 500.0f);
        fn_80079720(m_player.get());
        m_player->field_0xF4 = m_wallNormal;
        if (!hasInput || fn_8040CF90(inputVec, forward) <= 0.0f) {
            fn_80091640();
        }
        if (m_wallHitCount == 0) {
            fn_80091640();
        }
        m_wallHitCount = 0;
        break;
    }

    if (m_player->field_0x278->field_0x24 && m_player->field_0x278->field_0x20 < 10.0f) {
        fn_80091640();
    }
    fn_80076CA8(m_player->field_0xA8.field_0x0, 2);
    fn_8009728C(m_player, 0);
}

void WallHang::fn_80076CA4() {}

void WallHang::fn_80091640() {
    m_player->field_0x18 = m_wallNormal * 50.0f;
    m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
}

bool WallHang::fn_80091598() {
    UnkSegment_80020A20 seg;
    seg.start = m_player->m_position;
    seg.end = m_player->m_position - m_wallNormal * (s_wallCheckOffset + m_player->field_0x274);
    return !(fn_800979A0(m_player, &seg, 0, 0x1A93, 0x40000, 2) < 0.0f);
}

void WallHang::fn_80091528(CollisionEventArgs &event) {
    SonicteamUSA::System::Collision::CollisionResult *result = event.field_0x8;
    u32 attr = fn_80026588(result) & 0x0FFFFFFF;
    if (attr & lbl_805E4514) {
        m_wallNormal = *fn_8001E9C4(result->hit);
        fn_800913C8(m_wallNormal);
        m_wallHitCount++;
    }
}

void WallHang::fn_800913C8(const Fn8040Vector3 &normal) {
    Fn8040Vector3 tangent(fn_8040CFB8(m_player->field_0xE8, normal));
    fn_8040CE74(&tangent);
    Fn8040Vector3 up(fn_8040CFB8(tangent, normal));
    fn_8040CE74(&up);
    Fn8040Vector3 forward(fn_800796DC(m_player.get()));
    if (fn_8040CF90(tangent, forward) <= 0.0f) {
        tangent = fn_80016284(tangent);
    }
    if (fn_8040CF90(up, m_player->field_0xE8) <= 0.0f) {
        up = fn_80016284(up);
    }
    m_side = fn_8040CF90(fn_8040CFB8(tangent, up), normal) < 0.0f ? 0 : 1;
    float rotY = fn_8040F364(tangent, up).y;
    m_player->m_rotation.y = rotY;
    m_player->field_0x1C8 = up;
}

Fn8040Vector3 WallHang::fn_80091228() {
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B)) {
        return m_wallNormal;
    }
    if (fn_8040CF90(m_wallNormal, m_inputDir) > 0.70710677f) {
        return m_inputDir;
    }
    Fn8040Vector3 forward(fn_800796DC(m_player.get()));
    float angle;
    if (fn_8040CF90(fn_8040CFB8(forward, m_player->field_0x1C8), m_wallNormal) >= 0.0f) {
        if (fn_8040CF90(forward, m_inputDir) >= 0.0f) {
            angle = 45.0f * (lbl_805FAD38 / 180.0f);
        } else {
            angle = -45.0f * (lbl_805FAD38 / 180.0f);
        }
    } else {
        if (fn_8040CF90(forward, m_inputDir) >= 0.0f) {
            angle = -45.0f * (lbl_805FAD38 / 180.0f);
        } else {
            angle = 45.0f * (lbl_805FAD38 / 180.0f);
        }
    }
    Fn8040Matrix34 rot = fn_80049778(m_player->field_0x1C8, angle);
    return fn_8040B67C(rot, m_wallNormal);
}

Behavior *WallHang::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new WallHang(player);
}

void WallHang::Init(const boost::shared_ptr<PlayerBase> &) {}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B1234 = {
    &Player::Behavior::WallHang::Create,
    &Player::Behavior::WallHang::Init,
    0,
};
