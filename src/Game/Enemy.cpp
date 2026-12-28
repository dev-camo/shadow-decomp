/* Enemy (file name inferred from RTTI class name Enemy and companion Enemy*Func base tables): enemy
 * resource-table patcher, enemy-type name lookup, sound helpers, movement/steering helpers, and
 * default Enemy*Func base instances/implementations. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * Preconditions:
 * - fn_8019A890: ResourceManager::Instance() must return a valid resource manager; when
 * ResourceManager::GetData returns non-null, the buffer must be a 16-byte-record array terminated
 * by a record with word 0x4 == 0.
 * - fn_8019A8F4: index must be in [0, 15] (s_enemyNames is indexed unchecked).
 * - fn_8019A908, fn_8019A954, fn_8019A9DC, fn_8019AA40: enemy must be non-null; when flag is true,
 *   enemy->m_charInfo must be non-null (and for fn_8019A908, stay alive while the sound handle is
 *   active); AudioManager::Instance() must return non-null.
 * - fn_8019AAA4, fn_8019AAD4, fn_8019AADC, fn_8019AEE0, fn_8019AF04, fn_8019B000, fn_8019B0B0,
 *   fn_8019B0F8, fn_8019B184, fn_8019B1D8, fn_8019B200, fn_8019B24C, fn_8019B298,
 *   Enemy::fn_8019ABF4, Enemy::fn_8019AD0C: all pointer parameters (and this->m_parameter,
 *   this->m_display, this->m_charInfo, PlayerManager::Instance()) must be non-null where
 *   dereferenced unchecked. */
#include "Game/Enemy.h"

#include "Game/AdjustAngle.h"
#include "Game/AngleConversion.h"
#include "Game/EnemyCtrlFunc.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyMoveFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemySetFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/Singleton.h"
#include "Game/GameState.h"
#include "Game/ResourceManager.h"
#include "Game/AudioLoopHandle.h"
#include "Game/AudioManager.h"
#include "Game/EnemyManager.h"
#include "Game/Random.h"
#include "Game/Geometry.h"
#include "Game/NearZero.h"
#include "layout_check.h"

extern "C" {
float fn_8019AEE0(Enemy *enemy);
}

struct UnkEnemyResourceEntry_8019A890 {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ u32 field_0x4;
    /* 0x8 */ u32 field_0x8;
    /* 0xC */ u32 field_0xC;
};
CHECK_SIZEOF(UnkEnemyResourceEntry_8019A890, 0x10);

const u32 g_unk_805F56D0[2] = {0x202, 0};

static const char *s_enemyNames[16] = {
    "GUN_SOLDIER",  "GUN_BEETLE",   "GUN_BIGFOOT",       "GUN_ROBOT", "BK_GIANT", "BK_SOLDIER",
    "BK_WINGLARGE", "BK_WINGSMALL", "BK_WORM",           "BK_LARVA",  "BK_CHAOS", "BK_NINJA",
    "EGG_PAWN",     "EGG_PIERROT",  "EGG_SHADOWANDROID", 0,
};

#include "Game/PlayerManager.h"
#include <cmath>

extern "C" float fn_8019B298(Enemy *enemy, const Vector3 *target) {
    Vector3 diff(enemy->GetPosition());
    diff -= *target;
    diff.y = 0.0f;
    return diff.Length();
}

extern "C" float fn_8019B24C(Enemy *enemy, const Vector3 *point) {
    Vector3 diff(enemy->GetPosition());
    diff -= *point;
    return diff.Length();
}

extern "C" float fn_8019B200(Enemy *enemy, const Vector3 *point) {
    Vector3 diff(enemy->GetPosition());
    diff -= *point;
    return diff.LengthSquared();
}

extern "C" float fn_8019B1D8(Enemy *enemy, const Vector3 &direction) {
    (void)enemy;
    return std::atan2(direction.x, direction.z);
}

extern "C" float fn_8019B184(Enemy *enemy, const Vector3 *direction) {
    float angle = fn_8019B1D8(enemy, *direction);
    return NormalizeAngle(enemy->GetRotation().y - angle);
}

extern "C" void fn_8019B0F8(Enemy *enemy, const Angle3 *rotation) {
    Matrix34 mtx;
    //! @bug The original rotates an uninitialized matrix before transforming the forward
    //! vector. Portable builds start with the identity matrix.
#ifndef SHADOW_MATCHING
    mtx.SetIdentity();
#endif
    Vector3 forward(0.0f, 0.0f, -1.0f);
    RotateMatrix(&mtx, rotation, ROTATE_ORDER_ZXY);
    forward = mtx * forward;
    enemy->field_0x78 = forward;
    enemy->field_0x84.x = rotation->x;
    enemy->field_0x84.y = rotation->y;
    enemy->field_0x84.z = rotation->z;
}

extern "C" void fn_8019B0B0(Enemy *enemy, const Vector3 *direction) {
    Angle2 angles = ForwardToAngles(*direction);
    enemy->field_0x84.x = angles.x;
    enemy->field_0x84.y = angles.y;
    enemy->field_0x84.z = 0.0f;
}

extern "C" void fn_8019B000(const Enemy *enemy, Vector3 *out, float range) {
    float maxRange = enemy->GetMoveRange();
    if (0.0f < range && range < maxRange) {
        maxRange = range;
    }
    Vector3 offset(0.0f, 0.0f, RandomRange(0.0f, maxRange));
    *out = enemy->GetHomePosition();
    *out += RotateY(offset, RandomRange(0.0f, ToRadians(360.0f)));
}

extern "C" bool fn_8019AF04(Enemy *enemy) {
    boost::weak_ptr<CharInfo> nearest =
        PlayerManager::Instance()->GetNearestPlayer(&enemy->GetPosition());
    boost::shared_ptr<CharInfo> locked = nearest.lock();
    if (locked && enemy->IsInBoundary(locked->m_position)) {
        enemy->field_0x40 = nearest;
        return true;
    }
    enemy->field_0x40 = nearest;
    return false;
}

extern "C" float fn_8019AEE0(Enemy *enemy) {
    return fn_8019B298(enemy, &enemy->field_0x6C);
}

bool Enemy::fn_8019AD0C() {
    if (fn_8019AEE0(this) < 10.0f) {
        return true;
    }
    Vector3 dir = field_0x6C - GetPosition();
    dir.y = 0.0f;
    fn_8019B0B0(this, &dir);
    if (fn_8019ABF4()) {
        float dt = fn_8017C3B0(this);
        float speed = m_parameter->fn_80181F04();
        float step = speed * dt;
        float dist = dir.Length();
        if (step > dist) {
            step = dist;
        }
        dir.Normalize();
        dir *= step;
        *fn_80181F0C(this) += dir;
        m_display->fn_8017F234(true);
    } else if (IsNearZero(dir)) {
        m_display->fn_8017F234(false);
    } else {
        float dot = Dot(dir.Normalized(), RotateY(Vector3(0.0f, 0.0f, -1.0f), GetRotation().y));
        if (dot < 0.0f) {
            dot = 0.2f;
        }
        m_display->fn_80188E0C(dot);
    }
    return false;
}

bool Enemy::fn_8019ABF4() {
    float dt = fn_8017C3B0(this);
    float turnSpeed = m_parameter->fn_8019AD04();
    float maxStep = turnSpeed * dt;
    float halfDiff = std::fabs(0.5f * NormalizeAngle(field_0x84.y - GetRotation().y));
    float step = maxStep < halfDiff ? maxStep : halfDiff;
    float minStep = DegreesToRadians(1.0f);
    float turnStep = step > minStep ? step : minStep;
    float newY = AdjustAngle(field_0x84.y, GetRotation().y, turnStep);
    GetRotation().y = newY;
    float tol = DegreesToRadians(1.0f);
    if (std::fabs(field_0x84.y - GetRotation().y) < tol) {
        return true;
    }
    return false;
}

extern "C" Vector3 fn_8019AADC(Enemy *enemy, const Vector3 *center, float range) {
    float len = RandomRange(0.5f * range, range);
    Vector3 offset(0.0f, 0.0f, len);
    float angle = RandomRange(0.0f, DegreesToRadians(360.0f));
    offset = *center + RotateY(offset, angle);
    if (!enemy->m_boundary.IsInMoveRange(offset)) {
        Vector3 diff = offset - enemy->GetHomePosition();
        diff.y = 0.0f;
        diff.Normalize();
        diff *= enemy->GetMoveRange() - 1.0f;
        offset.x = diff.x + enemy->GetHomePosition().x;
        offset.z = diff.z + enemy->GetHomePosition().z;
    }
    return offset;
}

extern "C" void fn_8019AAD4(Enemy *enemy, float value) {
    enemy->field_0xEC = value;
}

extern "C" void fn_8019AAA4(Enemy *enemy, float value, int bit) {
    enemy->field_0xF0 = value;
    /* bit must be in [0, 31] when non-negative; negative values clear field_0xF4. */
    if (bit >= 0) {
        enemy->field_0xF4 |= (1u << bit);
    } else {
        enemy->field_0xF4 = 0;
    }
}

extern "C" void fn_8019AA40(Enemy *enemy, int id, bool flag) {
    if (flag) {
        AudioManager::Instance()->Play(id, &enemy->m_charInfo->m_position, 0, SE_OPTION_POSITION);
    } else {
        AudioManager::Instance()->Play(id, 0, 0);
    }
}

extern "C" void fn_8019A9DC(Enemy *enemy, int id, bool flag) {
    if (flag) {
        AudioManager::Instance()->Play(id, &enemy->m_charInfo->m_position, 0, SE_OPTION_POSITION);
    } else {
        AudioManager::Instance()->Play(id, 0, 0);
    }
}

extern "C" void fn_8019A954(Enemy *enemy, int id, bool flag) {
    u32 frame = g_gameState.clock.stageFrameCount;
    if (enemy->field_0xFC != frame - enemy->field_0x2C) {
        enemy->field_0xFC = frame - enemy->field_0x2C;
        if (flag) {
            AudioManager::Instance()->Play(id, &enemy->m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        } else {
            AudioManager::Instance()->Play(id, 0, 0);
        }
    }
}

extern "C" AudioLoopHandle fn_8019A908(Enemy *enemy, u16 id, bool flag) {
    if (flag) {
        return PlayLoopFollowingByTable(id, &enemy->m_charInfo->m_position, enemy);
    }
    return PlayLoop(id, enemy);
}

extern "C" const char *fn_8019A8F4(int index) {
    return s_enemyNames[index];
}

extern "C" void *fn_8019A890(int key, int index) {
    UnkEnemyResourceEntry_8019A890 *entries = static_cast<UnkEnemyResourceEntry_8019A890 *>(
        ResourceManager::Instance()->GetData(key, index));
    if (entries != 0) {
        UnkEnemyResourceEntry_8019A890 *entry = entries;
        while (entry->field_0x4 != 0) {
            entry->field_0x8 = 0x202;
            ++entry;
        }
    }
    return entries;
}

EnemyParaFunc lbl_805EF6E8;
EnemyStatFunc lbl_805EF6EC;
EnemyDispFunc lbl_80580F78;
EnemyMoveFunc lbl_805EF6F0;
EnemyCtrlFunc lbl_80580F88;
EnemySetFunc lbl_805EF6F4;
