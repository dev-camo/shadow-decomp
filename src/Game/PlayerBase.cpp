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

PlayerBase::PlayerBase(int arg0, UnkCharacterId character, const char *name)
    : PlayerObject(1), field_0x218(new UnkObject_80079F8C()) {
    field_0x5C = arg0;
    fn_801DC984(name);
    m_character = character;
    m_rotateOrder = 2;
    m_invincibleCount = 0;
    m_unlimitedBulletCount = 0;
    m_ignoreInputCount = 0;
    field_0x8C = 0.0f;
    m_ignoreAccelCount = 0;
    field_0x94 = 0.0f;
    field_0x98 = 0.0f;
    field_0x9C = 0.0f;
    field_0xB8.Clear();
    field_0xC4.Clear();
    field_0xD0 = m_position;
    Vector3 up(0.0f, 1.0f, 0.0f);
    field_0xE8 = up;
    field_0xF4 = up;
    field_0x100.Clear();
    field_0x11C.SetIdentity();
    field_0x17C = up;
    field_0x188.SetIdentity();
    field_0x198.SetIdentity();
    field_0x1C8 = field_0x17C;
    field_0x1D4 = field_0x188;
    field_0x1E4 = field_0x198;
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
    m_radius = 0.0f;
    field_0x278 = new UnkPlayerRecord_800A2FC8();
    field_0x27C = 0.0f;
    for (int i = 0; i < 2; ++i) {
        field_0x280[i] = 0;
        field_0x288[i] = 1.0f;
    }
    UnkManager_80078C88Singleton::Instance()->AddRef(UnkManager_80078C88::fn_8027A994(m_character));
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
    UnkManager_80078C88Singleton::Instance()->Release(
        UnkManager_80078C88::fn_8027A994(m_character));
}

void PlayerBase::fn_80079AB0() {
    field_0x250 = new UnkPlayerHistory_800A83D0(this);
    field_0x254 = new UnkPlayerOptions_800AAF64(field_0x260.lock());
}

void PlayerBase::ReceiveCommand(CharCommand *command) {
    SendCommand(field_0x21C, command);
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

void PlayerBase::fn_80079860() {
    Vector3 pos((m_position - field_0x17C * m_radius) + field_0xE8);
    fn_800935B4(field_0x278, pos, field_0xE8 * -300.0f, NULL);
}

bool PlayerBase::fn_80079770() {
    s32 index = field_0x54;
    if (field_0xA8.Test(0x24)) {
        return false;
    }
    if (field_0xA8.Test(0x20)) {
        return false;
    }
    if (index >= 0) {
        UnkEntry_80178B5C *entry = fn_80178B5C(UnkManager_80079808::Instance(), index);
        if (entry != NULL) {
            return fn_8016F280(&entry->field_0x28) == 0;
        }
    }
    return false;
}

void PlayerBase::fn_80079720() {
    fn_800936F4(field_0x260.lock(), *field_0x60);
}

Vector3 PlayerBase::fn_800796DC() {
    Vector3 forward(0.0f, 0.0f, -1.0f);
    return fn_80079628(forward);
}

Vector3 PlayerBase::fn_80079698() {
    Vector3 up(0.0f, 1.0f, 0.0f);
    return fn_80079628(up);
}

Vector3 PlayerBase::fn_80079628(const Vector3 &offset) {
    Matrix34 mtx;
    mtx = field_0x1E4;
    mtx.RotateY(m_rotation.y);
    mtx.RotateX(m_rotation.x);
    mtx.RotateZ(m_rotation.z);
    return mtx * offset;
}

Vector3 PlayerBase::fn_80079508(const Vector3 &target) {
    Vector3 diff(target - m_position);
    float lenSq = diff.x * diff.x + diff.y * diff.y + diff.z * diff.z;
    if (lenSq < 0.0001f) {
        return Vector3(0.0f, 0.0f, -1.0f);
    }
    diff = field_0x1E4.Inverse() * diff;
    diff = RotateY(diff, -m_rotation.y);
    diff = RotateX(diff, -m_rotation.x);
    diff = RotateZ(diff, -m_rotation.z);
    return diff.Normalized();
}

void PlayerBase::fn_800794C8() {
    field_0xA8.Reset(0x23);
    field_0xA8.Reset(0x22);
}

void PlayerBase::fn_80079404() {
    if (field_0xA8.Test(0x14) || field_0xA8.Test(0x15)) {
        ReceiveCommand(new StartActionCommand(0));
    }
}

void PlayerBase::fn_8007939C(bool add) {
    if (add) {
        m_invincibleCount++;
    } else {
        m_invincibleCount--;
    }
    if (m_invincibleCount > 0) {
        field_0xA8.Set(PlayerStatus::Invincible);
    } else {
        field_0xA8.Reset(PlayerStatus::Invincible);
    }
}

void PlayerBase::fn_80079334(bool add) {
    if (add) {
        m_unlimitedBulletCount++;
    } else {
        m_unlimitedBulletCount--;
    }
    if (m_unlimitedBulletCount > 0) {
        field_0xA8.Set(PlayerStatus::UnlimitedBullet);
    } else {
        field_0xA8.Reset(PlayerStatus::UnlimitedBullet);
    }
}

void PlayerBase::fn_800792D4(float duration) {
    if (field_0x8C < duration) {
        field_0x8C = duration;
    }
    if (!field_0xA8.Test(0x2B)) {
        field_0xA8.Set(0x2B);
        fn_8007922C();
    }
}

void PlayerBase::fn_80079284() {
    if (!field_0xA8.Test(0x2D)) {
        field_0xA8.Set(0x2D);
        fn_8007922C();
    }
}

void PlayerBase::fn_8007922C() {
    m_ignoreInputCount++;
    field_0xA8.Set(PlayerStatus::IgnoreInput);
    fn_800790B4();
}

void PlayerBase::fn_800791BC() {
    m_ignoreInputCount--;
    if (m_ignoreInputCount == 0) {
        field_0xA8.Reset(PlayerStatus::IgnoreInput);
    }
    fn_80079074();
}

void PlayerBase::fn_8007914C(float duration) {
    if (field_0x94 < duration) {
        field_0x94 = duration;
    }
    if (!field_0xA8.Test(0x2F)) {
        field_0xA8.Set(0x2F);
        fn_800790B4();
    }
}

void PlayerBase::fn_800790EC() {
    if (!field_0xA8.Test(0x30)) {
        field_0xA8.Set(0x30);
        fn_800790B4();
    }
}

void PlayerBase::fn_800790B4() {
    m_ignoreAccelCount++;
    field_0xA8.Set(PlayerStatus::IgnoreAccel);
}

void PlayerBase::fn_80079074() {
    m_ignoreAccelCount--;
    if (m_ignoreAccelCount == 0) {
        field_0xA8.Reset(PlayerStatus::IgnoreAccel);
    }
}

void PlayerBase::fn_80079028(float duration) {
    if (duration >= field_0x27C) {
        field_0x27C = duration;
    }
    if (field_0x27C > 0.0f) {
        field_0xA8.Set(0x18);
    }
}

void PlayerBase::fn_80078FEC() {
    if (field_0x27C > 0.0f) {
        field_0x27C = 0.0f;
        field_0xA8.Reset(0x18);
    }
}

void PlayerBase::fn_80078F64(float dt) {
    if (field_0x27C > 0.0f) {
        field_0xA8.Set(0x18);
        field_0x27C -= dt;
        if (field_0x27C <= 0.0f) {
            field_0x27C = 0.0f;
            field_0xA8.Reset(0x18);
        }
    }
}

void PlayerBase::SetIgnoreCameraTranparent(int index, bool add) {
    if (add) {
        field_0x280[index]++;
    } else {
        field_0x280[index]--;
    }
}

void PlayerBase::fn_80078F1C(int index, float value) {
    field_0x288[index] = value;
}

void PlayerBase::fn_80078E84() {
    if (field_0x230 != NULL) {
        Unk801A35ACParameters *params = field_0x230->fn_800AA584();
        for (int i = 0; i < 2; ++i) {
            float value = field_0x288[i];
            if (field_0x280[i] > 0) {
                value = 1.0f;
            }
            SetMotionAlphaFactor(params, i, value);
        }
    }
}

void PlayerBase::fn_80078E58(const CharaColliMoveCallback &callback) {
    if (field_0x228 != NULL) {
        field_0x228->fn_800949E4(callback);
    }
}

void PlayerBase::fn_80078E2C() {
    if (field_0x228 != NULL) {
        field_0x228->fn_800946BC();
    }
}

void PlayerBase::fn_80078E00(const Vehicle::UnkCharaColliMoveRecord_803334A4 &record) {
    if (field_0x228 != NULL) {
        field_0x228->fn_8009414C(record);
    }
}

void PlayerBase::fn_80078DD4() {
    if (field_0x228 != NULL) {
        field_0x228->fn_80094104();
    }
}

Vehicle::UnkCharaColliMoveRecord_803334A4 *PlayerBase::fn_80078DA0() const {
    if (field_0x228 != NULL) {
        return field_0x228->fn_800940F8();
    }
    return NULL;
}

Vector3 PlayerBase::fn_80078D58() const {
    if (field_0x228 != NULL) {
        return field_0x228->fn_800940D0();
    }
    return lbl_805E07A0;
}

void PlayerBase::fn_80078D34() {
    field_0x250->fn_800A82EC();
}

void PlayerBase::fn_80078D10() {
    field_0x250->fn_800A82E8();
}

UnkPlayerRecord_80078CEC *PlayerBase::fn_80078CEC(int index) {
    return field_0x250->fn_800A82C8(index);
}

int PlayerBase::fn_80078C4C() {
    return UnkManager_80078C88Singleton::Instance()->GetResourceKey(
        UnkManager_80078C88::fn_8027A994(m_character));
}

void PlayerBase::fn_80078B54() {
    if (field_0x26C != NULL) {
        field_0x26C->Finish();
        field_0x26C = NULL;
    }
    if (field_0x268 != NULL) {
        field_0x268->Finish();
        field_0x268 = NULL;
    }
    if (field_0x248 != NULL) {
        delete field_0x248;
        field_0x248 = NULL;
    }
    if (field_0x24C != NULL) {
        delete field_0x24C;
        field_0x24C = NULL;
    }
    if (field_0x254 != NULL) {
        delete field_0x254;
        field_0x254 = NULL;
    }
    field_0x21C->m_handler.Clear();
}

} // namespace Player
