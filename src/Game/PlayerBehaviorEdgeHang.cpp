/* Player::Behavior::EdgeHang (class name from RTTI): player edge-hang and ledge-climb behaviour.
 * File name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/PlayerBehaviorEdgeHang.h"
#include "Game/CharCommand.h"
#include "Game/CharaColliMoveArgs.h"
#include "Game/Player.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerMotion.h"
#include "Game/SoundBase.h"
#include "Game/fn_80169BB0.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/VehicleCharaColliMove.h"
#include "Game/fn_8004962C.h"
#include "Game/fn_800979E8.h"
#include "boost/bind.hpp"

using Sonicteam::System::Geometry::Line;

namespace {

/* Hang offset floats (names inferred).
 * Matching workaround: UnkStartupFloat_800E2570 produces the dynamic startup float initializers in
 * __sinit_PlayerBehaviorEdgeHang_cpp (USA (GUPE8P) 0x800800B8) and .ctors entry (0x804A9CB0),
 * placing these three floats in .sbss (0x805EE3CC..0x805EE3D8) instead of folding them into
 * .sdata2. Revisit when the original startup initializer expression is identified. */
/* -0.64f * 10.0f produces IEEE-754 0xC0CCCCCC as in the original .sdata2 (a -6.4f literal rounds
 * to 0xC0CCCCCD). */
const float s_hangUpOffset = UnkStartupFloat_800E2570(-0.64f * 10.0f).value;
const float s_hangNormalOffset = UnkStartupFloat_800E2570(0.25f).value;
const float s_probeExtraDist = UnkStartupFloat_800E2570(4.0f).value;

} // namespace

namespace Player {
namespace Behavior {

static const char *s_name = "EdgeHang";

EdgeHang::EdgeHang(const boost::shared_ptr<PlayerBase> &player) : Behavior(player, s_name, 0xC) {}

EdgeHang::~EdgeHang() {}

void EdgeHang::fn_80072420(CharCommand *command) {
    switch (command->m_type) {
    case 0x104:
        m_action = 1;
        command->m_flags |= 2;
        break;
    case 0x105:
        break;
    case 0x106:
        m_action = 2;
        command->m_flags |= 2;
        break;
    }
}

bool EdgeHang::fn_802EB530(int, const InitializeArgs &) {
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1E)) {
        return false;
    }
    if (m_player->field_0x278->field_0x24 != 0 && m_player->field_0x278->field_0x20 < 20.0f) {
        return false;
    }
    return true;
}

void EdgeHang::fn_802EB4B8(int, const InitializeArgs &args) {
    const InitializeArgsEdgeHang *edgeArgs = dynamic_cast<const InitializeArgsEdgeHang *>(&args);
    m_player->field_0xA8.Set(0xB);
    m_player->field_0xA0.Set(1);
    fn_8040CE60(&m_player->field_0x18);
    m_player->field_0x230->fn_8006CB7C(0xD, 0.0f);
    m_state = 0;
    m_subState = 0;
    m_action = 0;
    m_lockTimer = 0.8f;
    m_edgePos = edgeArgs->field_0x8;
    m_edgeNormal = edgeArgs->field_0x14;
    m_edgeInfo = edgeArgs->field_0x20;
    {
        Vehicle::UnkCharaColliMoveRecord_803334A4 record;
        record.fn_803333A4(m_edgeInfo);
        fn_80078E58(m_player.get(), boost::bind(&EdgeHang::fn_8007F228, this, _1));
        fn_80078E00(m_player.get(), record);
        m_player->field_0xA8.Set(0x37);
    }
    m_player->field_0x240->fn_80305CA8(0x12);
    fn_8034DF48(10, m_player->field_0x54);
}

void EdgeHang::fn_802EB454(int) {
    m_player->field_0xA8.Reset(0);
    m_player->field_0xA8.Reset(0xB);
    m_player->field_0xA0.Reset(1);
    m_player->field_0xA8.Reset(0x37);
    fn_80078E2C(m_player.get());
    fn_80078DD4(m_player.get());
}

void EdgeHang::Update(float dt) {
    switch (m_state) {
    case 0:
        fn_8007F52C(dt);
        break;
    case 1:
        fn_8007F318(dt);
        break;
    }
}

void EdgeHang::fn_80076CA4() {}

void EdgeHang::fn_8007F52C(float dt) {
    switch (m_subState) {
    case 0:
        m_lockTimer -= dt;
        if (m_lockTimer < 0.0f) {
            m_subState++;
        }
        break;
    case 1:
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x1B)) {
            switch (fn_80093C60(m_player, &m_player->field_0xB8)) {
            case 0:
                m_action = 1;
                break;
            case 3:
                m_action = 2;
                break;
            }
        }
        break;
    }
    if (!fn_8007F058()) {
        m_action = 2;
    }
    switch (m_action) {
    case 1:
        m_state = 1;
        m_subState = 0;
        break;
    case 2:
        m_player->field_0x18 = fn_80016284(fn_800796DC(m_player.get())) * 50.0f;
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        break;
    }
    fn_8007F11C(dt);
    fn_80079720(m_player.get());
}

void EdgeHang::fn_8007F318(float dt) {
    switch (m_subState) {
    case 0:
        m_player->field_0xA8.Reset(0x37);
        fn_80078E2C(m_player.get());
        fn_80078DD4(m_player.get());
        AddVector(&m_player->field_0x18, m_player->field_0xF4 * 140.0f);
        m_player->field_0xA8.Set(0);
        m_player->field_0x230->fn_8006CB7C(0xC, 15.0f);
        m_climbTimer = 0.0f;
        m_subState++;
        break;
    case 1:
        if (fn_800B7B58(m_player)) {
            m_subState++;
        }
        break;
    case 2:
        /* Matching workaround: call operator->() explicitly so MWCC emits the same out-of-line
         * shared_ptr<PlayerBase>::operator->() call as the original (USA (GUPE8P) 0x8007F41C);
         * m_player.get() emits a separate weak get() copy that shifts the unit by 8 bytes. */
        AddVector(&m_player->field_0x24, fn_800796DC(m_player.operator->()) * 220.0f);
        break;
    }
    fn_80079720(m_player.get());
    if (m_subState >= 2) {
        fn_8009728C(m_player, 0);
    }
    m_climbTimer += dt;
    if (m_climbTimer > 1.0f) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(2));
        return;
    }
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
        m_player->field_0x22C->fn_800A7F14(InitializeArgs(3));
    }
}

void EdgeHang::fn_8007F228(CharaColliMoveArgs &args) {
    Fn8040Matrix34 mat(fn_8040B034(args.field_0xC.field_0x0));
    mat = fn_8040FFBC(mat, &args.field_0xC.field_0xC, args.field_0xC.field_0x18);
    mat = fn_8040FEBC(&mat, &args.field_0x28.field_0xC, args.field_0x28.field_0x18);
    fn_8040B59C(&mat, fn_80016284(args.field_0x28.field_0x0));
    m_edgePos = fn_8040B67C(mat, m_edgePos);
    m_edgeNormal = fn_8040B618(mat, m_edgeNormal);
    args.field_0x4->m_position = mat * args.field_0x4->m_position;
}

void EdgeHang::fn_8007F11C(float dt) {
    Fn8040Vector3 targetPos;
    targetPos =
        (m_edgePos + m_player->field_0xF4 * s_hangUpOffset) + m_edgeNormal * s_hangNormalOffset;
    float t = 15.0f * dt;
    float blend = t < 1.0f ? t : 1.0f;
    AddVector(&m_player->m_position, (targetPos - m_player->m_position) * blend);
    fn_80093BA0(m_player, fn_80016284(m_edgeNormal), 6.5f * dt);
}

bool EdgeHang::fn_8007F058() {
    Line seg;
    seg.start = m_player->m_position;
    seg.end = m_player->m_position +
              fn_800796DC(m_player.get()) * (s_probeExtraDist + m_player->field_0x274);
    return !(fn_800979A0(m_player, &seg, 0, 0x1A93, 0x40000, 2) < 0.0f);
}

Behavior *EdgeHang::Create(const boost::shared_ptr<PlayerBase> &player) {
    return new EdgeHang(player);
}

void EdgeHang::fn_8007F00C(const boost::shared_ptr<PlayerBase> &) {}

} // namespace Behavior
} // namespace Player

const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFCBC = {
    Player::Behavior::EdgeHang::Create, Player::Behavior::EdgeHang::fn_8007F00C, 0};
