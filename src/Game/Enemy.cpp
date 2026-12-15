/* Enemy (file name inferred from RTTI class name Enemy and companion Enemy*Func base tables):
 * enemy resource-table patcher, enemy-type name lookup, sound helpers, movement/steering helpers,
 * and default Enemy*Func base instances/implementations.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * Preconditions:
 * - fn_8019A890: UnkResourceManager_800122D4::Instance() must return a valid resource manager; when
 * UnkResourceManager_800122D4::GetData returns non-null, the buffer must be a 16-byte-record array
 * terminated by a record with word 0x4 == 0.
 * - fn_8019A8F4: index must be in [0, 15] (s_enemyNames is indexed unchecked).
 * - fn_8019A908, fn_8019A954, fn_8019A9DC, fn_8019AA40: enemy must be non-null; when flag is true,
 *   enemy->m_charInfo must be non-null (and for fn_8019A908, stay alive while the sound handle is
 *   active); UnkSoundManagerSingleton_80053164::Instance() must return non-null.
 * - fn_8019AAA4, fn_8019AAD4, fn_8019AADC, fn_8019AEE0, fn_8019AF04, fn_8019B000, fn_8019B0B0,
 *   fn_8019B0F8, fn_8019B184, fn_8019B1D8, fn_8019B200, fn_8019B24C, fn_8019B298, Enemy::fn_8019ABF4,
 *   Enemy::fn_8019AD0C: all pointer parameters (and this->m_parameter, this->m_display,
 *   this->m_charInfo, fn_80074194()) must be non-null where dereferenced unchecked. */
#include "Game/Enemy.h"

#include "Game/AngleConversion.h"
#include "Game/EnemyCtrlFunc.h"
#include "Game/EnemyDispFunc.h"
#include "Game/EnemyMoveFunc.h"
#include "Game/EnemyParaFunc.h"
#include "Game/EnemySetFunc.h"
#include "Game/EnemyStatFunc.h"
#include "Game/PlayerManage.h"
#include "Game/Singleton.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_8012773C.h"
#include "Game/fn_801A1FA0.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

extern "C" {
boost::weak_ptr<CharInfo> fn_800A8A7C(UnkManager_80074194 *manager, const Fn8040Vector3 *position);
float fn_8019AEE0(Enemy *enemy);
float fn_8019B200(Enemy *enemy, const Fn8040Vector3 *point);
void *fn_8019A890(int key, int index);
const char *fn_8019A8F4(int index);
UnkSoundHandle_801D3DC8 fn_8019A908(Enemy *enemy, u16 id, bool flag);
}

struct UnkEnemyResourceEntry_8019A890 {
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ u32 field_0x4;
    /* 0x8 */ u32 field_0x8;
    /* 0xC */ u32 field_0xC;
};
CHECK_SIZEOF(UnkEnemyResourceEntry_8019A890, 0x10);

extern const u32 g_unk_805F56D0[2];
const u32 g_unk_805F56D0[2] = {0x202, 0};

static const char *s_enemyNames[16] = {
    "GUN_SOLDIER",  "GUN_BEETLE",   "GUN_BIGFOOT",       "GUN_ROBOT", "BK_GIANT", "BK_SOLDIER",
    "BK_WINGLARGE", "BK_WINGSMALL", "BK_WORM",           "BK_LARVA",  "BK_CHAOS", "BK_NINJA",
    "EGG_PAWN",     "EGG_PIERROT",  "EGG_SHADOWANDROID", 0,
};

/* Matching workaround: Enemy::~Enemy is defined inline here (matching USA (GUPE8P) 0x8018E9B0)
 * rather than in include/Game/Enemy.h so Enemy::fn_8019AD0C acts as the key function emitting
 * __vt__5Enemy and its RTTI in Game/Enemy.cpp without pulling Singleton.h/fn_801A1FA0.h into the
 * 24 existing Enemy.h consumers. Distinct from ordinary header-defined inlines: other units that
 * call ~Enemy() rely on MWCC emitting and the linker resolving the linked weak copy. Revisit when
 * Enemy.h consumers are updated together. */
inline Enemy::~Enemy() {
    Sonicteam::System::Singleton<Unk801A2AF4,
                                 Sonicteam::System::CreateStatic<Unk801A2AF4> >::Instance()
        ->fn_801A2968(field_0x28);
}

extern "C" float fn_8019B298(Enemy *enemy, const Fn8040Vector3 *target) {
    Fn8040Vector3 diff(*fn_8017C690(enemy));
    fn_8040CE04(&diff, target);
    diff.y = 0.0f;
    return fn_8040CF50(diff);
}

extern "C" float fn_8019B24C(Enemy *enemy, const Fn8040Vector3 *point) {
    Fn8040Vector3 diff(*fn_8017C690(enemy));
    fn_8040CE04(&diff, point);
    return fn_8040CF50(diff);
}

extern "C" float fn_8019B200(Enemy *enemy, const Fn8040Vector3 *point) {
    Fn8040Vector3 diff(*fn_8017C690(enemy));
    fn_8040CE04(&diff, point);
    return fn_8040CF2C(diff);
}

extern "C" float fn_8019B1D8(Enemy *enemy, const Fn8040Vector3 *direction) {
    (void)enemy;
    return fn_80016260(direction->x, direction->z);
}

extern "C" float fn_8019B184(Enemy *enemy, const Fn8040Vector3 *direction) {
    float angle = fn_8019B1D8(enemy, direction);
    return fn_8040E99C(fn_8017C684(enemy)->y - angle);
}

extern "C" void fn_8019B0F8(Enemy *enemy, const UnkRotation3 *rotation) {
    /* Original behavior (USA (GUPE8P) 0x8019B0F8): mtx is default-constructed on the stack with
     * uninitialized elements and passed directly to fn_8001E070 (which multiplies into mtx rather
     * than initializing it to identity) before transforming forward. Preserved as in the original
     * bytes rather than zero-initializing or identity-initializing mtx. */
    Fn8040Matrix34 mtx;
    Fn8040Vector3 forward(0.0f, 0.0f, -1.0f);
    fn_8001E070(&mtx, rotation, 2);
    forward = fn_8040B67C(mtx, forward);
    enemy->field_0x78 = forward;
    enemy->field_0x84.x = rotation->x;
    enemy->field_0x84.y = rotation->y;
    enemy->field_0x84.z = rotation->z;
}

extern "C" void fn_8019B0B0(Enemy *enemy, const Fn8040Vector3 *direction) {
    Fn8040Vector2 angles = fn_8040F760(*direction);
    enemy->field_0x84.x = angles.x;
    enemy->field_0x84.y = angles.y;
    enemy->field_0x84.z = 0.0f;
}

extern "C" void fn_8019B000(const Enemy *enemy, Fn8040Vector3 *out, float range) {
    float maxRange = fn_8018346C(enemy);
    if (0.0f < range && range < maxRange) {
        maxRange = range;
    }
    Fn8040Vector3 offset(0.0f, 0.0f, fn_8040EC80(0.0f, maxRange));
    *out = enemy->field_0x48;
    AddVector(out, fn_8040D0AC(offset, fn_8040EC80(0.0f, fn_8000AB90(360.0f))));
}

/* Matching workaround: file-local inline helper taking the position argument keeps
 * boost::shared_ptr<CharInfo>::operator->() out of line in fn_8019AF04 under -inline level=1
 * (matching USA (GUPE8P) 0x8019AF80; calling enemy->m_boundary.fn_801A68C0(locked->m_position)
 * directly inlines operator->() and shrinks fn_8019AF04 from 0xFC to 0xF0 bytes). Revisit if a
 * shared boundary/CharInfo helper is recovered. */
static inline bool CheckTargetBoundary(Enemy *enemy, const Fn8040Vector3 &pos) {
    return enemy->m_boundary.fn_801A68C0(pos);
}

extern "C" bool fn_8019AF04(Enemy *enemy) {
    boost::weak_ptr<CharInfo> nearest = fn_800A8A7C(fn_80074194(), fn_8017C690(enemy));
    boost::shared_ptr<CharInfo> locked = nearest.lock();
    if (locked && CheckTargetBoundary(enemy, locked->m_position)) {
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
    Fn8040Vector3 dir = fn_8040CD74(&field_0x6C, fn_8017C690(this));
    dir.y = 0.0f;
    fn_8019B0B0(this, &dir);
    if (fn_8019ABF4()) {
        float dt = fn_8017C3B0(this);
        float speed = m_parameter->fn_80181F04();
        float step = speed * dt;
        float dist = fn_8040CF50(dir);
        if (step > dist) {
            step = dist;
        }
        fn_8040CE74(&dir);
        fn_8040CE38(&dir, step);
        fn_8040CFF8(fn_80181F0C(this), &dir);
        m_display->fn_8017F234(true);
    } else if (dir.x * dir.x + dir.y * dir.y + dir.z * dir.z < 0.0001f) {
        m_display->fn_8017F234(false);
    } else {
        float dot = fn_8040CF90(
            fn_8040CEE8(dir), fn_8040D0AC(Fn8040Vector3(0.0f, 0.0f, -1.0f), fn_8017C684(this)->y));
        if (dot < 0.0f) {
            dot = 0.2f;
        }
        m_display->fn_80188E0C(dot);
    }
    return false;
}

inline float EnemyParaFunc::fn_8019AD04() const {
    return 0.0f;
}

bool Enemy::fn_8019ABF4() {
    float dt = fn_8017C3B0(this);
    float turnSpeed = m_parameter->fn_8019AD04();
    float maxStep = turnSpeed * dt;
    float halfDiff = fn_8000A980(0.5f * fn_8040E99C(field_0x84.y - fn_8017C684(this)->y));
    float step = maxStep < halfDiff ? maxStep : halfDiff;
    float minStep = DegreesToRadians(1.0f);
    float turnStep = step > minStep ? step : minStep;
    float newY = fn_8012773C(field_0x84.y, fn_8017C684(this)->y, turnStep);
    fn_8017C684(this)->y = newY;
    float tol = DegreesToRadians(1.0f);
    if (fn_8000A980(field_0x84.y - fn_8017C684(this)->y) < tol) {
        return true;
    }
    return false;
}

extern "C" Fn8040Vector3 fn_8019AADC(Enemy *enemy, const Fn8040Vector3 *center, float range) {
    float len = fn_8040EC80(0.5f * range, range);
    Fn8040Vector3 offset(0.0f, 0.0f, len);
    float angle = fn_8040EC80(0.0f, DegreesToRadians(360.0f));
    offset = *center + fn_8040D0AC(offset, angle);
    if (!enemy->m_boundary.fn_801A6944(offset)) {
        Fn8040Vector3 diff = fn_8040CD74(&offset, &enemy->field_0x48);
        diff.y = 0.0f;
        fn_8040CE74(&diff);
        fn_8040CE38(&diff, fn_8018346C(enemy) - 1.0f);
        offset.x = diff.x + enemy->field_0x48.x;
        offset.z = diff.z + enemy->field_0x48.z;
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
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), id,
                    &enemy->m_charInfo->m_position, 0, 1);
    } else {
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), id, 0, 0);
    }
}

extern "C" void fn_8019A9DC(Enemy *enemy, int id, bool flag) {
    if (flag) {
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), id,
                    &enemy->m_charInfo->m_position, 0, 1);
    } else {
        fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), id, 0, 0);
    }
}

extern "C" void fn_8019A954(Enemy *enemy, int id, bool flag) {
    u32 frame = lbl_8057D6A0.field_0x88.field_0x8;
    if (enemy->field_0xFC != frame - enemy->field_0x2C) {
        enemy->field_0xFC = frame - enemy->field_0x2C;
        if (flag) {
            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), id,
                        &enemy->m_charInfo->m_position, 0, 1);
        } else {
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), id, 0, 0);
        }
    }
}

extern "C" UnkSoundHandle_801D3DC8 fn_8019A908(Enemy *enemy, u16 id, bool flag) {
    if (flag) {
        return fn_801D3C38(id, &enemy->m_charInfo->m_position, enemy);
    }
    return fn_801D3EF0(id, enemy);
}

extern "C" const char *fn_8019A8F4(int index) {
    return s_enemyNames[index];
}

extern "C" void *fn_8019A890(int key, int index) {
    UnkEnemyResourceEntry_8019A890 *entries = static_cast<UnkEnemyResourceEntry_8019A890 *>(
        UnkResourceManager_800122D4::Instance()->GetData(key, index));
    if (entries != 0) {
        UnkEnemyResourceEntry_8019A890 *entry = entries;
        while (entry->field_0x4 != 0) {
            entry->field_0x8 = 0x202;
            ++entry;
        }
    }
    return entries;
}

/* Matching workaround: EnemyCtrlFunc::EnemyCtrlFunc and the trivial EnemyDispFunc / EnemyCtrlFunc /
 * EnemyMoveFunc / EnemyParaFunc base virtuals below are defined inline in this file so their weak
 * copies and vtables are emitted after __sinit in exact original order without changing unrelated
 * units that include those headers. Distinct from ordinary header-defined inlines: other units
 * that call them rely on MWCC emitting and the linker resolving the linked weak copies. Revisit
 * when those headers are refactored to inline defaults. */
inline EnemyCtrlFunc::EnemyCtrlFunc() {
    field_0xC.x = 0.0f;
    field_0xC.y = 0.0f;
    field_0xC.z = 0.0f;
}

inline void EnemyDispFunc::fn_8019B3A0() {}
inline void EnemyDispFunc::fn_8019B3A4(float) {}
inline void EnemyDispFunc::fn_8019B3A8(float) {}
inline const Fn8040Matrix34 *EnemyDispFunc::fn_8019B3AC() {
    return 0;
}
inline Unk801A35AC *EnemyDispFunc::fn_8019B3B4() {
    return 0;
}
inline Fn8040Vector3 EnemyDispFunc::fn_8019B3BC() {
    return field_0x0;
}
inline Fn8040Vector3 EnemyDispFunc::fn_8019B3DC() {
    return field_0x0;
}
inline float EnemyDispFunc::fn_8019B3FC() {
    return 1.0f;
}
inline void EnemyDispFunc::fn_8019B404(const Fn8040Vector3 &, UnkRotation3) {}
inline void EnemyDispFunc::fn_8019B408(EnemyMotionEventArg &) {}
inline bool EnemyDispFunc::fn_8019B40C(UnkEnemyDispEvent_8019B40C *) {
    return false;
}
inline void EnemyDispFunc::fn_8019B414() {}
inline void EnemyDispFunc::fn_8019B418() {}
inline void EnemyDispFunc::fn_8019B41C(bool) {}

inline void EnemyCtrlFunc::fn_8019B420() {}
inline void EnemyCtrlFunc::fn_8019B424(float) {}
inline const UnkRotation3 *EnemyCtrlFunc::fn_8019B428() {
    return &field_0xC;
}
inline float EnemyCtrlFunc::fn_8019B430() {
    return 0.0f;
}

inline void EnemyMoveFunc::fn_8019B438() {}
inline void EnemyMoveFunc::fn_8019B43C(float) {}
inline bool EnemyMoveFunc::fn_8019B440() {
    return false;
}
inline bool EnemyMoveFunc::fn_8019B448() {
    return false;
}
inline bool EnemyMoveFunc::fn_8019B450() {
    return false;
}
inline float EnemyMoveFunc::fn_8019B458() {
    return 0.0f;
}
inline void EnemyMoveFunc::fn_8019B460() {}

inline int EnemyParaFunc::fn_8019B464() const {
    return -1;
}
inline const char *EnemyParaFunc::fn_8019B46C() const {
    return 0;
}
inline const char *EnemyParaFunc::fn_8019B474() const {
    return 0;
}
inline const char *EnemyParaFunc::fn_8019B47C() const {
    return 0;
}
inline const char *EnemyParaFunc::fn_8019B484() const {
    return 0;
}
inline const float *EnemyParaFunc::fn_8019B48C() const {
    return 0;
}
inline float EnemyParaFunc::fn_8019B494() const {
    return 0.0f;
}
inline float EnemyParaFunc::fn_8019B49C() const {
    return 0.0f;
}
inline float EnemyParaFunc::fn_8019B4A4() const {
    return 0.0f;
}
inline float EnemyParaFunc::fn_8019B4AC() const {
    return 0.0f;
}
inline int EnemyParaFunc::fn_8019B4B4() const {
    return 0;
}
inline void EnemyParaFunc::fn_8019B4BC(const UnkEnemyParaData_8017B8E4 *) {}
inline const UnkEnemyParaData_8017B8E4 *EnemyParaFunc::fn_8019B4C0() {
    return 0;
}
inline int EnemyParaFunc::fn_8019B4C8() {
    return -1;
}
inline int EnemyParaFunc::fn_8019B4D0() {
    return -1;
}
inline int EnemyParaFunc::fn_8019B4D8() {
    return -1;
}
inline float EnemyParaFunc::fn_8019B4E0() const {
    return 0.0f;
}
inline float EnemyParaFunc::fn_8019B4E8() const {
    return 0.0f;
}
inline const float *EnemyParaFunc::fn_8019B4F0() const {
    return 0;
}
inline const UnkEnemyParaEntry_801A6230 *EnemyParaFunc::fn_8019B4F8() const {
    return 0;
}

EnemyParaFunc lbl_805EF6E8;
EnemyStatFunc lbl_805EF6EC;
EnemyDispFunc lbl_80580F78;
EnemyMoveFunc lbl_805EF6F0;
EnemyCtrlFunc lbl_80580F88;
EnemySetFunc lbl_805EF6F4;
