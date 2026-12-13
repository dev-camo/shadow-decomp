/* Player::PlayerBase (USA (GUPE8P) 0x80078B2C..0x8007A568). Class names from RTTI
 * (Player::PlayerBase at 0x804AF698, Player::PlayerObject at 0x804AF6B8). Definitions are ordered
 * in reverse address order for MWCC -inline deferred. */
#include "Game/PlayerBase.h"
#include "Game/PlayerCharaColliMove.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliMoveArgs.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerOption.h"
#include "Game/PlayerTargetBase.h"
#include "Game/Task.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkManager_80078C88.h"
#include "Game/UnkManager_80079808.h"
#include "Game/fn_80027D5C.h"
#include "Game/fn_8040C908.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>

namespace {

/* Sets one or both motion alpha factors on params (name inferred). */
inline void SetMotionAlphaFactor(Unk801A35ACParameters *params, int index, float value) {
    if (index != -2) {
        params->field_0x10[index] = value;
    } else {
        for (int i = 0; i < 2; ++i) {
            params->field_0x10[i] = value;
        }
    }
}

} // namespace

namespace Player {

PlayerBase::PlayerBase(int arg0, int character, const char *name)
    : PlayerObject(1), field_0x218(new UnkObject_80079F8C()) {
    field_0x5C = arg0;
    fn_801DC984(name);
    field_0x64 = character;
    field_0x30 = 2;
    field_0x80 = 0;
    field_0x84 = 0;
    field_0x88 = 0;
    field_0x8C = 0.0f;
    field_0x90 = 0;
    field_0x94 = 0.0f;
    field_0x98 = 0.0f;
    field_0x9C = 0.0f;
    fn_8040CE60(&field_0xB8);
    fn_8040CE60(&field_0xC4);
    field_0xD0 = m_position;
    Fn8040Vector3 up(0.0f, 1.0f, 0.0f);
    field_0xE8 = up;
    field_0xF4 = up;
    fn_8040CE60(&field_0x100);
    fn_8040B6F8(&field_0x11C);
    field_0x17C = up;
    fn_8040C908(&field_0x188);
    fn_8040B6F8(&field_0x198);
    field_0x1C8 = field_0x17C;
    field_0x1D4 = field_0x188;
    fn_8040C148(&field_0x1E4, &field_0x198);
    field_0x21C = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit());
    field_0x224 = NULL;
    field_0x228 = NULL;
    field_0x22C = NULL;
    field_0x230 = NULL;
    field_0x234 = NULL;
    field_0x238 = NULL;
    field_0x23C = NULL;
    field_0x240 = NULL;
    field_0x244 = NULL;
    field_0x248 = NULL;
    field_0x24C = NULL;
    field_0x254 = NULL;
    field_0x250 = NULL;
    field_0x268 = NULL;
    field_0x26C = NULL;
    field_0x274 = 0.0f;
    field_0x278 = new UnkPlayerRecord_800A2FC8();
    field_0x27C = 0.0f;
    for (int i = 0; i < 2; ++i) {
        field_0x280[i] = 0;
        field_0x288[i] = 1.0f;
    }
    UnkManager_80078C88Singleton::Instance()->AddRef(UnkManager_80078C88::fn_8027A994(field_0x64));
}

PlayerBase::~PlayerBase() {
    fn_80094070();
    if (field_0x278 != NULL) {
        delete field_0x278;
        field_0x278 = NULL;
    }
    if (field_0x250 != NULL) {
        delete field_0x250;
        field_0x250 = NULL;
    }
    if (field_0x244 != NULL) {
        delete field_0x244;
        field_0x244 = NULL;
    }
    UnkManager_80078C88Singleton::Instance()->Release(UnkManager_80078C88::fn_8027A994(field_0x64));
}

void PlayerBase::fn_80079AB0() {
    field_0x250 = new UnkPlayerHistory_800A83D0(this);
    field_0x254 = new UnkPlayerOptions_800AAF64(field_0x260.lock());
}

void PlayerBase::fn_801DC980(CharCommand *command) {
    fn_801D9C0C(field_0x21C, command);
}

void PlayerBase::fn_801DC97C(CharCommand *command) {
    command->fn_801D9CFC(boost::weak_ptr<CharInfo>(field_0x260));
}

void PlayerBase::fn_8007A4CC(int arg0) {
    field_0x54 = arg0;
    if (field_0x254 != NULL) {
        field_0x254->fn_800AAD44(arg0);
    }
}

} // namespace Player

extern "C" {

void fn_80079860(Player::PlayerBase *player) {
    Fn8040Vector3 pos((player->m_position - player->field_0x17C * player->field_0x274) +
                      player->field_0xE8);
    fn_800935B4(player->field_0x278, pos, player->field_0xE8 * -300.0f, NULL);
}

UnkManager_80079808 *fn_80079808(void) {
    if (lbl_805EE020 == NULL) {
        static UnkManager_80079808 s_instance;
        lbl_805EE020 = &s_instance;
    }
    return lbl_805EE020;
}

} // extern "C"

namespace Player {

bool PlayerBase::fn_80079770() {
    s32 index = field_0x54;
    if (fn_8006CD78(field_0xA8.field_0x0, 0x24)) {
        return false;
    }
    if (fn_8006CD78(field_0xA8.field_0x0, 0x20)) {
        return false;
    }
    if (index >= 0) {
        UnkEntry_80178B5C *entry = fn_80178B5C(fn_80079808(), index);
        if (entry != NULL) {
            return fn_8016F280(&entry->field_0x28) == 0;
        }
    }
    return false;
}

} // namespace Player

extern "C" {

void fn_80079720(Player::PlayerBase *player) {
    fn_800936F4(player->field_0x260.lock(), *player->field_0x60);
}

Fn8040Vector3 fn_800796DC(Player::PlayerBase *player) {
    Fn8040Vector3 forward(0.0f, 0.0f, -1.0f);
    return fn_80079628(player, &forward);
}

Fn8040Vector3 fn_80079698(Player::PlayerBase *player) {
    Fn8040Vector3 up(0.0f, 1.0f, 0.0f);
    return fn_80079628(player, &up);
}

Fn8040Vector3 fn_80079628(Player::PlayerBase *player, const Fn8040Vector3 *offset) {
    Fn8040Matrix34 mtx;
    fn_8040C148(&mtx, &player->field_0x1E4);
    fn_8040B848(&mtx, player->m_rotation.y);
    fn_8040B884(&mtx, player->m_rotation.x);
    fn_8040B80C(&mtx, player->m_rotation.z);
    return fn_8040B67C(mtx, *offset);
}

Fn8040Vector3 fn_80079508(Player::PlayerBase *player, const Fn8040Vector3 &target) {
    Fn8040Vector3 diff(target - player->m_position);
    float lenSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
    if (lenSq < 0.0001f) {
        return Fn8040Vector3(0.0f, 0.0f, -1.0f);
    }
    diff = fn_8040B67C(fn_8040BEF8(&player->field_0x1E4), diff);
    diff = fn_8040D0AC(diff, -player->m_rotation.y);
    diff = fn_8040D118(diff, -player->m_rotation.x);
    diff = fn_8040D044(diff, -player->m_rotation.z);
    return fn_8040CEE8(diff);
}

void fn_800794C8(Player::PlayerBase *player) {
    player->field_0xA8.Reset(0x23);
    player->field_0xA8.Reset(0x22);
}

void fn_80079404(Player::PlayerBase *player) {
    if (fn_8006CD78(player->field_0xA8.field_0x0, 0x14) ||
        fn_8006CD78(player->field_0xA8.field_0x0, 0x15)) {
        player->fn_801DC980(new Player::StartActionCommand(0));
    }
}

void fn_8007939C(Player::PlayerBase *player, bool add) {
    if (add) {
        player->field_0x80++;
    } else {
        player->field_0x80--;
    }
    if (player->field_0x80 > 0) {
        player->field_0xA8.Set(0x17);
    } else {
        player->field_0xA8.Reset(0x17);
    }
}

void fn_80079334(Player::PlayerBase *player, bool add) {
    if (add) {
        player->field_0x84++;
    } else {
        player->field_0x84--;
    }
    if (player->field_0x84 > 0) {
        player->field_0xA8.Set(0x3F);
    } else {
        player->field_0xA8.Reset(0x3F);
    }
}

void fn_800792D4(Player::PlayerBase *player, float duration) {
    if (player->field_0x8C < duration) {
        player->field_0x8C = duration;
    }
    if (!fn_8006CD78(player->field_0xA8.field_0x0, 0x2B)) {
        player->field_0xA8.Set(0x2B);
        fn_8007922C(player);
    }
}

void fn_80079284(Player::PlayerBase *player) {
    if (!fn_8006CD78(player->field_0xA8.field_0x0, 0x2D)) {
        player->field_0xA8.Set(0x2D);
        fn_8007922C(player);
    }
}

void fn_8007922C(Player::PlayerBase *player) {
    player->field_0x88++;
    player->field_0xA8.Set(0x2A);
    player->field_0x90++;
    player->field_0xA8.Set(0x2E);
}

void fn_800791BC(Player::PlayerBase *player) {
    player->field_0x88--;
    if (player->field_0x88 == 0) {
        player->field_0xA8.Reset(0x2A);
    }
    player->field_0x90--;
    if (player->field_0x90 == 0) {
        player->field_0xA8.Reset(0x2E);
    }
}

void fn_8007914C(Player::PlayerBase *player, float duration) {
    if (player->field_0x94 < duration) {
        player->field_0x94 = duration;
    }
    if (!fn_8006CD78(player->field_0xA8.field_0x0, 0x2F)) {
        player->field_0xA8.Set(0x2F);
        player->field_0x90++;
        player->field_0xA8.Set(0x2E);
    }
}

void fn_800790EC(Player::PlayerBase *player) {
    if (!fn_8006CD78(player->field_0xA8.field_0x0, 0x30)) {
        player->field_0xA8.Set(0x30);
        player->field_0x90++;
        player->field_0xA8.Set(0x2E);
    }
}

void fn_800790B4(Player::PlayerBase *player) {
    player->field_0x90++;
    player->field_0xA8.Set(0x2E);
}

void fn_80079074(Player::PlayerBase *player) {
    player->field_0x90--;
    if (player->field_0x90 == 0) {
        player->field_0xA8.Reset(0x2E);
    }
}

void fn_80079028(Player::PlayerBase *player, float duration) {
    if (duration >= player->field_0x27C) {
        player->field_0x27C = duration;
    }
    if (player->field_0x27C > 0.0f) {
        player->field_0xA8.Set(0x18);
    }
}

void fn_80078FEC(Player::PlayerBase *player) {
    if (player->field_0x27C > 0.0f) {
        player->field_0x27C = 0.0f;
        player->field_0xA8.Reset(0x18);
    }
}

void fn_80078F64(Player::PlayerBase *player, float dt) {
    if (player->field_0x27C > 0.0f) {
        player->field_0xA8.Set(0x18);
        player->field_0x27C -= dt;
        if (player->field_0x27C <= 0.0f) {
            player->field_0x27C = 0.0f;
            player->field_0xA8.Reset(0x18);
        }
    }
}

void fn_80078F2C(Player::PlayerBase *player, int index, bool add) {
    if (add) {
        player->field_0x280[index]++;
    } else {
        player->field_0x280[index]--;
    }
}

void fn_80078F1C(Player::PlayerBase *player, int index, float value) {
    player->field_0x288[index] = value;
}

void fn_80078E84(Player::PlayerBase *player) {
    if (player->field_0x230 != NULL) {
        Unk801A35ACParameters *params = player->field_0x230->fn_800AA584();
        for (int i = 0; i < 2; ++i) {
            float value = player->field_0x288[i];
            if (player->field_0x280[i] > 0) {
                value = 1.0f;
            }
            SetMotionAlphaFactor(params, i, value);
        }
    }
}

void fn_80078E58(Player::PlayerBase *player, const CharaColliMoveCallback &callback) {
    if (player->field_0x228 != NULL) {
        player->field_0x228->fn_800949E4(callback);
    }
}

void fn_80078E2C(Player::PlayerBase *player) {
    if (player->field_0x228 != NULL) {
        player->field_0x228->fn_800946BC();
    }
}

void fn_80078E00(Player::PlayerBase *player,
                 const Vehicle::UnkCharaColliMoveRecord_803334A4 &record) {
    if (player->field_0x228 != NULL) {
        player->field_0x228->fn_8009414C(record);
    }
}

void fn_80078DD4(Player::PlayerBase *player) {
    if (player->field_0x228 != NULL) {
        player->field_0x228->fn_80094104();
    }
}

Vehicle::UnkCharaColliMoveRecord_803334A4 *fn_80078DA0(const Player::PlayerBase *player) {
    if (player->field_0x228 != NULL) {
        return player->field_0x228->fn_800940F8();
    }
    return NULL;
}

Fn8040Vector3 fn_80078D58(const Player::PlayerBase *player) {
    if (player->field_0x228 != NULL) {
        return player->field_0x228->fn_800940D0();
    }
    return lbl_805E07A0;
}

void fn_80078D34(Player::PlayerBase *player) {
    player->field_0x250->fn_800A82EC();
}

void fn_80078D10(Player::PlayerBase *player) {
    player->field_0x250->fn_800A82E8();
}

UnkPlayerRecord_80078CEC *fn_80078CEC(Player::PlayerBase *player, int index) {
    return player->field_0x250->fn_800A82C8(index);
}

int fn_80078C4C(Player::PlayerBase *player) {
    return UnkManager_80078C88Singleton::Instance()->GetResourceKey(
        UnkManager_80078C88::fn_8027A994(player->field_0x64));
}

void fn_80078B54(Player::PlayerBase *player) {
    if (player->field_0x26C != NULL) {
        player->field_0x26C->m_flags |= 1;
        player->field_0x26C = NULL;
    }
    if (player->field_0x268 != NULL) {
        player->field_0x268->m_flags |= 1;
        player->field_0x268 = NULL;
    }
    if (player->field_0x248 != NULL) {
        delete player->field_0x248;
        player->field_0x248 = NULL;
    }
    if (player->field_0x24C != NULL) {
        delete player->field_0x24C;
        player->field_0x24C = NULL;
    }
    if (player->field_0x254 != NULL) {
        delete player->field_0x254;
        player->field_0x254 = NULL;
    }
    player->field_0x21C->m_handler.Clear();
}

} // extern "C"
