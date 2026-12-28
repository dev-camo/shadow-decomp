#ifndef GAME_ENEMY_H
#define GAME_ENEMY_H

#include "Game/EnemyCharInfo.h"
#include "Game/RotateOrder.h"
#include "Game/UnkEnemyKind.h"
#include "Game/ResourceKey.h"
#include "Game/EnemyBoundary.h"
#include "Game/EnemyManager.h"
#include "Game/Geometry.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
class AudioLoopHandle;
class EnemyParaFunc;
class EnemyStatFunc;
class EnemyDispFunc;
class EnemyMoveFunc;
class EnemyCtrlFunc;
class EnemySetFunc;

/* Original RTTI names. These nonpolymorphic bases each hold the corresponding
 * borrowed interface pointer; Enemy's own vptr follows the six bases. */
class EnemyParamObjBase {
  public:
    EnemyParamObjBase(EnemyParaFunc *component) : m_parameter(component) {}
    /* 0x00 */ EnemyParaFunc *m_parameter;
};
CHECK_SIZEOF(EnemyParamObjBase, 0x4);
class EnemyStatusObjBase {
  public:
    EnemyStatusObjBase(EnemyStatFunc *component) : m_status(component) {}
    /* 0x00 */ EnemyStatFunc *m_status;
};
CHECK_SIZEOF(EnemyStatusObjBase, 0x4);
class EnemyDispObjBase {
  public:
    EnemyDispObjBase(EnemyDispFunc *component) : m_display(component) {}
    /* 0x00 */ EnemyDispFunc *m_display;
};
CHECK_SIZEOF(EnemyDispObjBase, 0x4);
class EnemyMoveObjBase {
  public:
    EnemyMoveObjBase(EnemyMoveFunc *component) : m_movement(component) {}
    /* 0x00 */ EnemyMoveFunc *m_movement;
};
CHECK_SIZEOF(EnemyMoveObjBase, 0x4);
class EnemyCtrlObjBase {
  public:
    EnemyCtrlObjBase(EnemyCtrlFunc *component) : m_control(component) {}
    /* 0x00 */ EnemyCtrlFunc *m_control;
};
CHECK_SIZEOF(EnemyCtrlObjBase, 0x4);
class EnemySetObjBase {
  public:
    EnemySetObjBase(EnemySetFunc *component) : m_set(component) {}
    /* 0x00 */ EnemySetFunc *m_set;
};
CHECK_SIZEOF(EnemySetObjBase, 0x4);

/* Enemy is the original RTTI name. The 0x100 base extent is bounded by the base
 * constructor's final 0xFC store and derived components beginning at 0x100. */
class Enemy : public EnemyParamObjBase,
              public EnemyStatusObjBase,
              public EnemyDispObjBase,
              public EnemyMoveObjBase,
              public EnemyCtrlObjBase,
              public EnemySetObjBase {
  public:
    Enemy(UnkEnemyKind kind);
    /* Sets the enemy's entry in the enemy manager's map to 0 and lowers the manager's count
     * (EnemyManager::Unregister). Defined in the class: the DOL's one copy (USA
     * (GUPE8P) 0x8018E9B0) stands in BkSoldier.cpp, the first file in link order whose destructors
     * reach it without a function of another file, and the .bss of EggPawnAI.cpp, GunRobotAI.cpp
     * and BkWingLarge.cpp has room for the static object of the manager's accessor, which the code
     * of these files does not call. */
    virtual ~Enemy() {
        EnemyManager::Instance()->Unregister(m_registrationId);
    }
    virtual bool fn_8019AD0C();
    virtual bool fn_8019ABF4();

    /* The first call (USA (GUPE8P) 0x80183360) is in BkWormAI. The copy at 0x8018346C follows
     * that caller. The PS2 release (SLUS-21261, 0x3DD558) calls the boundary getter directly.
     * The name, inline definition and const qualifier are inferred. */
    float GetMoveRange() const {
        return m_boundary.GetMoveRange();
    }

    /* TEnemySetBase stores the placement here before the enemy applies its appearance offsets. The
     * current position and rotation live in m_charInfo. Names and membership are inferred. The PS2
     * release (SLUS-21261) returns addresses at 0x373B90 and 0x3FFDE0. All callers read the
     * results, suggesting const references. An unstripped PS2 binary of Sonic Heroes uses the term
     * "home" in TObjEnemy::GetEnemyHomePosition. */
    const Vector3 &GetHomePosition() const {
        return m_homePosition;
    }

    const Angle3 &GetHomeRotation() const {
        return m_homeRotation;
    }

    /* These copies follow their caller in TEnemySetTask.cpp in reverse call order (USA (GUPE8P)
     * 0x801A7340 and 0x801A735C). */
    void SetHomePosition(const Vector3 &position) {
        m_homePosition = position;
    }

    void SetHomeRotation(const Angle3 &rotation) {
        m_homeRotation = rotation;
    }

    /* The AI changes the character's position and rotation in place. The PS2 release (SLUS-21261)
     * writes through the results of both getters in TEnemySetBase after calls at 0x47DB5C and
     * 0x47DB74. On the GameCube, both copies follow their first caller in EggPawn.cpp. Names,
     * membership and references are inferred. */
    Angle3 &GetRotation() {
        return m_charInfo->m_rotation;
    }

    Vector3 &GetPosition() {
        return m_charInfo->m_position;
    }

    /* Copies vector into field_0x6C. Defined in the class: the original calls it out of line, and
     * the DOL keeps the EggPawnAI file's copy (0x8017DE10, USA), which follows its first caller
     * there. */
    void fn_8017DE10(const Vector3 &vector) {
        field_0x6C = vector;
    }

    /* Returns the enemy's kind (name inferred). The original keeps one copy (USA (GUPE8P)
     * 0x801A642C) in EnemyParamCommon's file, after the first caller that does not expand it. */
    UnkEnemyKind GetKind() const {
        return m_kind;
    }

    /* Returns the key of the kind's data file. Matching workaround: an inferred inline member (name
     * inferred), of which no copy is known. The shield's fn_801A7D90 stays a call in fn_801A752C
     * (USA (GUPE8P) 0x801A75A0), which the compiler does only to a function that contains a call
     * that could be expanded as well, and it moves the key through a second register (0x801A7DC4).
     * EggShadowAndroid::fn_801919C0 (0x8029D378) has the original's registers only when both of its
     * reads are the result of a function that returns the enum. The PS2 release (SLUS-21261,
     * 0x3C3510) and the North American Xbox release (0xCC46D) read the member in fn_801A7D90
     * themselves. Revisit when a release with a copy turns up. */
    ResourceKey GetResourceKey() const {
        return m_resourceKey;
    }

    /* Whether position lies in m_boundary's cylinder, which the search parameters of the set data
     * describe.
     *
     * Matching workaround: an inferred inline member (name inferred); no release keeps a copy of
     * it. fn_8018D120, fn_8019531C and BkNinja::BkNinja::IsAttackingTarget are as small as the
     * functions that the compiler expands automatically but stay calls in their own files (USA
     * (GUPE8P) 0x8018F6B8, 0x8019644C and 0x802ADB6C), so each of them contains a call that could
     * be expanded as well. In fn_8019AF04 the smart pointer's operator-> stays a call
     * (0x8019AF80): when a whole statement or condition, such as one side of an &&, is one call of
     * an inline function, the calls in its arguments stay calls. Revisit when a release with a
     * copy turns up. */
    bool IsInBoundary(const Vector3 &position) {
        return m_boundary.IsInSearchRange(position);
    }

    /* 0x1C */ CharInfo::Id m_charInfoId; /* for the kind (name inferred) */
    /* 0x20 */ UnkEnemyKind m_kind;       /* name inferred */
    /* 0x24 */ ResourceKey m_resourceKey; /* the kind's data file (name inferred) */
    /* 0x28 */ int m_registrationId;      /* from EnemyManager::Register (name inferred) */
    /* 0x2C */ unsigned int field_0x2C;
    /* 0x30 */ boost::shared_ptr<EnemyCharInfo> m_charInfo;
    /* 0x38 */ boost::weak_ptr<EnemyCharInfo> field_0x38;
    /* 0x40 */ boost::weak_ptr<CharInfo> field_0x40;
    /* 0x48 */ Vector3 m_homePosition;
    /* 0x54 */ Vector3 field_0x54;
    /* 0x60 */ Angle3 m_homeRotation;
    /* 0x6C */ Vector3 field_0x6C;
    /* 0x78 */ Vector3 field_0x78;
    /* 0x84 */ Angle3 field_0x84;
    // Actual uninitialized region; field types remain unmapped, not alignment padding.
    /* 0x90 */ unsigned char field_0x90[0xC];
    /* 0x9C */ Vector3 field_0x9C;
    /* 0xA8 */ EnemyBoundary m_boundary;
    /* 0xEC */ float field_0xEC;
    /* 0xF0 */ float field_0xF0;
    /* 0xF4 */ unsigned int field_0xF4;
    /* 0xF8 */ unsigned int field_0xF8;
    /* 0xFC */ unsigned int field_0xFC;
};
CHECK_SIZEOF(Enemy, 0x100);

/* Original address-named accessors.
 * Pointer/reference and const qualifiers are inferred at this declaration boundary. */
extern "C" {
/* Inferred inline helpers. The DOL's calls to fn_8017C3B0 and fn_8017D014 go to the copies in the
 * EggPawn file (0x8017C3B0 and 0x8017D014, USA), among the copies that follow their first caller
 * there (fn_801A7FA0 and EggPawnBase::fn_8019B3A0) and ahead of copies that caller needs, the
 * place where this compiler emits an inline function's out-of-line copy. Matching workaround: a
 * plain definition at that place in the file is emitted after those copies instead (measured for
 * both). Revisit if a copy in another file is identified. The calls stay out of line because,
 * with the game's inline options this compiler calls an inline function out of line when
 * its body makes a further inline call (here the smart pointers' operator-> and copy
 * constructor). */
/* Returns the time of the character info's m_frameTime (behaviour from its body). */
inline float fn_8017C3B0(Enemy *enemy) {
    return enemy->m_charInfo->GetFrameTime()->time;
}
/* Returns the address of m_charInfo's m_rotateOrder (0x80193714, behaviour from its body), which
 * FlyerCommonBase::fn_80193460 passes to SlerpRotation. */
RotateOrder *fn_80193714(Enemy *enemy);
/* Returns a copy of field_0x38 (behaviour from its body). */
inline boost::weak_ptr<EnemyCharInfo> fn_8017D014(Enemy *enemy) {
    return enemy->field_0x38;
}
/* Returns the address of the vector at 0x9C of the character info (behaviour from its body).
 * Defined here: the DOL keeps the BkWingSmallAI file's copy (0x80181F0C, USA), which follows its
 * first caller there. The body calls the shared pointer's operator->, so the function is not
 * expanded at its callers. */
inline Vector3 *fn_80181F0C(Enemy *enemy) {
    return &enemy->m_charInfo->field_0x9C;
}
/* Returns the address of the character info's velocity (behaviour from its body). Defined here: the
 * DOL's only copy is in the EggPierrotAI file (0x8028F324, USA (GUPE8P)), after its first caller
 * there; like fn_80181F0C it calls the shared pointer's operator->. */
inline Vector3 *fn_8028F324(Enemy *enemy) {
    return &enemy->m_charInfo->m_velocity;
}
/* Returns the address of the vector at 0x6C of the character info (behaviour from its body).
 * Defined here: the DOL's only copy is in the EnemyStatusCommon file (0x801A89F0, USA), after its
 * first caller there; like fn_80181F0C it calls the shared pointer's operator->. */
inline Vector3 *fn_801A89F0(Enemy *enemy) {
    return &enemy->m_charInfo->field_0x6C;
}
/* Returns the scale of the character info's m_frameTime (USA (GUPE8P) 0x8018F860, behaviour from
 * its body). */
float fn_8018F860(Enemy *enemy);
/* Returns the matrix that SetRotationMatrix builds from rotation and order (USA 0x8018F870,
 * behaviour from its body). */
Matrix34 fn_8018F870(const Angle3 *rotation, RotateOrder order);
/* Play sound `id` through the sound manager, passing the m_charInfo object as its position when
 * `flag` is set (behaviour inferred). fn_8019A954 first returns when field_0xFC already holds
 * g_gameState.clock.stageFrameCount less field_0x2C, and otherwise stores that value. */
void fn_8019A954(Enemy *enemy, int id, bool flag);
/* Plays sound `id` as fn_8019A954 does and returns the handle of the playing sound (behaviour
 * inferred). */
AudioLoopHandle fn_8019A908(Enemy *enemy, u16 id, bool flag);
/* Defined in Game/Enemy.cpp: {0x202, 0}. EggPierrot's ball passes the first word to its probe
 * (CreateSphere) as the flags (meaning unknown). */
extern const u32 g_unk_805F56D0[2];
/* Returns the resource that ResourceManager::GetData gives for key and index, or null, after
 * storing 0x202 in the word at 0x8 of each of its 0x10-byte entries up to the one whose word at 0x4
 * is 0 (behaviour from its body). EggLastMech and BkChaos's chibis pass it to CharaColliManager as
 * the collision data. */
void *fn_8019A890(int key, int index);
void fn_8019A9DC(Enemy *enemy, int id, bool flag);
void fn_8019AA40(Enemy *enemy, int id, bool flag);
/* Stores value in field_0xF0 and sets bit `bit` of field_0xF4 (bit must be in [0, 31]; values
 * >= 32 are out of range in C++03 and produce 0 under PowerPC slw), or clears field_0xF4 when bit
 * is negative (behaviour from its body). */
void fn_8019AAA4(Enemy *enemy, float value, int bit);
/* Stores value in field_0xEC (behaviour from its body). */
void fn_8019AAD4(Enemy *enemy, float value);
/* Returns center plus a random offset (behaviour inferred from the body, which draws a length
 * between half of range and range and an angle, and corrects a point that IsInMoveRange
 * rejects). */
Vector3 fn_8019AADC(Enemy *enemy, const Vector3 *center, float range);
/* Stores in field_0x40 the character info that PlayerManager::GetNearestPlayer returns for the
 * enemy's position and returns whether it locks to a non-null pointer whose m_position IsInBoundary
 * accepts (behaviour from its body). */
bool fn_8019AF04(Enemy *enemy);
/* Stores in out the home position plus (0, 0, length) turned by a random angle (RotateY), where
 * length is random up to range when range is above 0 and below GetMoveRange(), and up to that value
 * otherwise (behaviour from its body). */
void fn_8019B000(const Enemy *enemy, Vector3 *out, float range);
/* Returns the length of the enemy's position minus target with the y component replaced by 0.0f
 * (behaviour from its body). */
float fn_8019B298(Enemy *enemy, const Vector3 *target);
/* Stores in field_0x84 the pitch and yaw that ForwardToAngles gives for direction, and 0.0f. */
void fn_8019B0B0(Enemy *enemy, const Vector3 *direction);
/* Copies the goal angles to field_0x84. In the original, the transformed forward vector
 * stored in field_0x78 also depends on the initial contents of the stack matrix. */
void fn_8019B0F8(Enemy *enemy, const Angle3 *rotation);
/* Returns std::atan2 of direction's x and z (behaviour from its body). The reference is inferred:
 * EnemyStatusCommon::fn_801A8020 passes the result of a negation directly, without a copy. */
float fn_8019B1D8(Enemy *enemy, const Vector3 &direction);
/* The current yaw minus the angle that fn_8019B1D8 gives for direction (std::atan2 of its x and z),
 * wrapped by NormalizeAngle (behaviour from its body). */
float fn_8019B184(Enemy *enemy, const Vector3 *direction);
/* Returns the squared length (Vector3::LengthSquared) of the enemy's position minus point
 * (behaviour from its body). */
float fn_8019B200(Enemy *enemy, const Vector3 *point);
/* Returns the distance from the enemy's position to point (behaviour from its body). */
float fn_8019B24C(Enemy *enemy, const Vector3 *point);
/* The length of the x and z components of the enemy's position minus target (behaviour from its
 * body). */
float fn_8019B298(Enemy *enemy, const Vector3 *target);
}

/* The default components Enemy's constructor points each interface at until the derived class
 * installs its own (defined in Game/Enemy.cpp). */
extern EnemyParaFunc lbl_805EF6E8;
extern EnemyStatFunc lbl_805EF6EC;
extern EnemyDispFunc lbl_80580F78;
extern EnemyMoveFunc lbl_805EF6F0;
extern EnemyCtrlFunc lbl_80580F88;
extern EnemySetFunc lbl_805EF6F4;

extern "C" const char *fn_8019A8F4(int index);

#endif
