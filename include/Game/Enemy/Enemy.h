#ifndef GAME_ENEMY_ENEMY_H
#define GAME_ENEMY_ENEMY_H

#include "Game/Enemy/EnemyCharInfo.h"
#include "Game/Math/RotateOrder.h"
#include "Game/Enemy/EnemyKind.h"
#include "Game/Resource/ResourceKey.h"
#include "Game/Enemy/EnemyRange.h"
#include "Game/Enemy/EnemyManager.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/Geometry.h"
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

namespace SonicteamUSA {
namespace System {
namespace Range {
struct RangeDesc;
} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* The default components are defined in Enemy.cpp. Names inferred. */
extern EnemyParaFunc g_defaultEnemyParaFunc;
extern EnemyStatFunc g_defaultEnemyStatFunc;
extern EnemyDispFunc g_defaultEnemyDispFunc;
extern EnemyMoveFunc g_defaultEnemyMoveFunc;
extern EnemyCtrlFunc g_defaultEnemyCtrlFunc;
extern EnemySetFunc g_defaultEnemySetFunc;

/* Original RTTI names. Each base borrows one of the shared components until a derived class
 * installs its own through the corresponding setter. Enemy's vptr follows the six pointers.
 * The PS2 release (SLUS-21261) calls the six default constructors in order in EnemyRefBase
 * (0x37BE14 to 0x37BE3C). The setter names are inferred. */
class EnemyParamObjBase {
  public:
    EnemyParamObjBase() : m_parameter(&g_defaultEnemyParaFunc) {}

    void SetParameter(EnemyParaFunc *component) {
        m_parameter = component;
    }

    /* 0x00 */ EnemyParaFunc *m_parameter;
};
CHECK_SIZEOF(EnemyParamObjBase, 0x4);

class EnemyStatusObjBase {
  public:
    EnemyStatusObjBase() : m_status(&g_defaultEnemyStatFunc) {}

    void SetStatus(EnemyStatFunc *component) {
        m_status = component;
    }

    /* 0x00 */ EnemyStatFunc *m_status;
};
CHECK_SIZEOF(EnemyStatusObjBase, 0x4);

class EnemyDispObjBase {
  public:
    EnemyDispObjBase() : m_display(&g_defaultEnemyDispFunc) {}

    void SetDisplay(EnemyDispFunc *component) {
        m_display = component;
    }

    /* 0x00 */ EnemyDispFunc *m_display;
};
CHECK_SIZEOF(EnemyDispObjBase, 0x4);

class EnemyMoveObjBase {
  public:
    EnemyMoveObjBase() : m_movement(&g_defaultEnemyMoveFunc) {}

    void SetMovement(EnemyMoveFunc *component) {
        m_movement = component;
    }

    /* 0x00 */ EnemyMoveFunc *m_movement;
};
CHECK_SIZEOF(EnemyMoveObjBase, 0x4);

class EnemyCtrlObjBase {
  public:
    EnemyCtrlObjBase() : m_control(&g_defaultEnemyCtrlFunc) {}

    void SetControl(EnemyCtrlFunc *component) {
        m_control = component;
    }

    /* 0x00 */ EnemyCtrlFunc *m_control;
};
CHECK_SIZEOF(EnemyCtrlObjBase, 0x4);

class EnemySetObjBase {
  public:
    EnemySetObjBase() : m_set(&g_defaultEnemySetFunc) {}

    void SetPlacement(EnemySetFunc *component) {
        m_set = component;
    }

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
    Enemy(EnemyKind kind);
    /* Sets the enemy's entry in the enemy manager's map to 0 and lowers the manager's count
     * (EnemyManager::Unregister). Defined in the class: the DOL's one copy (USA
     * (GUPE8P) 0x8018E9B0) stands in BkSoldier.cpp, the first file in link order whose destructors
     * reach it without a function of another file, and the .bss of EggPawnAI.cpp, GunRobotAI.cpp
     * and BkWingLarge.cpp has room for the static object of the manager's accessor, which the code
     * of these files does not call. */
    virtual ~Enemy() {
        EnemyManager::Instance()->Unregister(m_registrationId);
    }
    // Returns true only if the XZ distance is below 10 at the start of this step.
    // Otherwise, turn first and add to the movement delta once aligned.
    virtual bool MoveToDestination();
    // Allow at least one degree per step. Return true if the remaining yaw difference
    // is less than one degree in magnitude, without wrapping it for this test.
    virtual bool TurnToDesiredYaw();

    /* TEnemySetTask changes this alpha as the enemy fades in and out. Both setters take
     * the enemy in ecx on the North American Xbox release (0xC1FD0 and 0xC1FF0).
     * The method and field names are inferred. */
    void SetAlpha(float alpha);

    /* The GunBeetle update passes this value to its weapon record. The getter follows
     * the update in USA (GUPE8P, 0x80194484) and on PS2 (SLUS-21261, 0x423570).
     * Its owner and const qualifier are inferred. */
    float GetAlpha() const {
        return m_alpha;
    }

    /* EnemyBaseAI passes the enable byte of SetTransparentCommand as a float. Both
     * enabling and disabling transparency set the bit for that camera. A negative
     * index clears the mask. */
    void SetCameraTransparency(float value, int cameraIndex);

    /* All 87 calls to these four methods in each GameCube release pass true for positional.
     * The North American Xbox release passes the enemy in ecx (0xC28A0, 0xC2900 and 0xC2650).
     * The names and default arguments are inferred. */
    void PlaySound(int id, bool positional = true);

    /* EggPawnBase and BkWingSmallBase pass the only two IDs with use limits in
     * AudioDataEnemy.bin. AudioTableUnit enforces those limits. PlaySound and PlayLimitedSound
     * have identical bodies on GameCube and PS2 (SLUS-21261, 0x3B9370 and 0x3B92B0). */
    void PlayLimitedSound(int id, bool positional = true);

    /* Request at most one voice per frame, even if the audio manager refuses it. The initial
     * zero in m_lastVoiceFrame also blocks requests on the frame of construction. */
    void PlayVoice(int id, bool positional = true);

    /* A positional loop follows the enemy. Its position must stay alive until the loop stops. */
    AudioLoopHandle PlayLoopSound(u16 id, bool positional = true);

    /* Matching workaround: inferred inline setter. In UpdateMovement the PS2 release
     * (SLUS-21261) calls GetPosition at 0x3C1DA0 and EnemyBoundary::SetMoveCenter at 0x3C1DB4.
     * Calling the boundary directly expands GetPosition and changes four instructions on
     * GameCube. Saving the position first restores the GameCube code but still expands
     * GetPosition on PS2. Revisit if a copy of the setter turns up. */
    void SetMoveCenter(const Vector3 &position) {
        m_boundary.SetMoveCenter(position);
    }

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

    /* These copies follow their caller in EnemySetTask.cpp in reverse call order (USA (GUPE8P)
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

    /* GetCharInfo copies the weak pointer. The PS2 release (SLUS-21261, 0x379640) calls the weak
     * pointer copy constructor. The North American Xbox release (0xC3F80) passes the enemy in ecx.
     * On the GameCube, GetCharInfo and GetDeltaTime follow their callers in EggPawn.cpp
     * (USA 0x8017D014 and 0x8017C3B0). Names, membership and const qualifiers are inferred. */
    boost::weak_ptr<EnemyCharInfo> GetCharInfo() const {
        return m_weakCharInfo;
    }

    float GetDeltaTime() const {
        return m_charInfo->GetFrameTime()->time;
    }

    // AimSoldierArm uses this scale. The retained copy follows it at USA (GUPE8P) 0x8018F860.
    float GetTimeScale() const {
        return m_charInfo->GetFrameTime()->scale;
    }

    /* FlyerCommonBase passes the rotation order to SlerpRotation. The PS2 release (SLUS-21261,
     * 0x422650) also returns the address. The only caller reads the value. */
    const RotateOrder &GetRotateOrder() const {
        return m_charInfo->m_rotateOrder;
    }

    /* BeginStatusUpdate saves the current position and clears the displacement for this frame.
     * The AI and collision response add to the displacement. BkLarva adds it to the position.
     * The next three copies follow their first callers in EnemyStatusCommon, BkWingSmallAI and
     * EggPierrotAI (USA 0x801A89F0, 0x80181F0C and 0x8028F324). The references are inferred. */
    Vector3 &GetPreviousPosition() {
        return m_charInfo->m_previousPosition;
    }

    Vector3 &GetMovementDelta() {
        return m_charInfo->m_movementDelta;
    }

    Vector3 &GetVelocity() {
        return m_charInfo->m_velocity;
    }

    // The PS2 release (SLUS-21261, 0x554D00) also returns the address of the acceleration.
    Vector3 &GetAcceleration() {
        return m_charInfo->m_acceleration;
    }

    /* The destination also serves as an aim point in BkChaos and BkSoldier.
     * The setter follows its first caller in EggPawnAI (USA 0x8017DE10).
     * The method names and qualifiers are inferred. */
    void SetDestination(const Vector3 &destination) {
        m_destination = destination;
    }

    // The PS2 release (SLUS-21261) calls this getter at 0x3B97DC in MoveToDestination.
    const Vector3 &GetDestination() const {
        return m_destination;
    }

    // XZ plane; defined in the class so the PS2 release (SLUS-21261, 0x3B9790) expands it in
    // MoveToDestination while GameCube retains a weak copy in Enemy.cpp.
    float GetDestinationDistance() {
        return GetHorizontalDistance(m_destination);
    }
    float GetHorizontalDistance(const Vector3 &target);
    float GetDistance(const Vector3 &point);
    float GetDistanceSquared(const Vector3 &point);

    /* GetDirectionYaw measures from +Z. GetYawDifference subtracts that angle from the
     * current yaw and wraps the result. SetDesiredDirection uses the enemy's forward
     * axis, -Z. EnemyStatusCommon passes a negated vector directly to GetDirectionYaw. */
    float GetDirectionYaw(const Vector3 &direction) const;
    float GetYawDifference(const Vector3 &direction);
    void SetDesiredDirection(const Vector3 &direction);
    // In the original, the forward vector also depends on the stack contents.
    void SetDesiredRotation(const Angle3 &rotation);

    /* Choose a distance between half the range and the full range. On or outside the
     * movement boundary, rescale the XZ offset from home to the movement radius minus one. */
    Vector3 GetRandomPositionAround(const Vector3 &center, float range);
    // Use the movement radius unless range is positive and smaller.
    void GetRandomPositionNearHome(Vector3 *out, float range) const;

    // Save the nearest player even when outside the search boundary. Return true only
    // when the player exists and is inside it.
    bool CheckNearestPlayer();

    /* Returns the enemy's kind (name inferred). The original keeps one copy (USA (GUPE8P)
     * 0x801A642C) in EnemyParamCommon's file, after the first caller that does not expand it. */
    EnemyKind GetKind() const {
        return m_kind;
    }

    /* Returns the key of the kind's data file. Matching workaround: an inferred inline member (name
     * inferred), of which no copy is known. EnemyShield::Create calls Impl::CreateModel at
     * 0x801A75A0 in USA (GUPE8P). The getter keeps CreateModel out of line and moves the key
     * through a second register (0x801A7DC4).
     * In EggShadowAndroid::CreateRender (0x8029D378), using this getter for either read
     * or both gives the original registers. Two direct reads or an int return change them.
     * The PS2 release (SLUS-21261, 0x3C3510) and the North American Xbox release (0xCC46D)
     * read the member directly in CreateModel. Revisit if a build retains the getter. */
    ResourceKey GetResourceKey() const {
        return m_resourceKey;
    }

    /* Whether position lies in m_boundary's cylinder, which the search parameters of the set data
     * describe.
     *
     * Matching workaround: an inferred inline member (name inferred); no release keeps a copy of
     * it. BkSoldierBase::IsTargetInBoundary and the IsAttackingTarget methods of GunRobot
     * and BkNinja::BkNinja are small enough for automatic inlining, yet their callers in
     * the same files keep the calls (USA (GUPE8P) 0x8018F6B8, 0x8019644C and 0x802ADB6C).
     * This suggests that each of the three contains a call that could
     * be expanded as well. In CheckNearestPlayer the smart pointer's operator-> stays a call
     * (0x8019AF80): when a whole statement or condition, such as one side of an &&, is one call of
     * an inline function, the calls in its arguments stay calls. Revisit when a release with a
     * copy turns up. */
    bool IsInBoundary(const Vector3 &position) {
        return m_boundary.IsInSearchRange(position);
    }

    /* 0x1C */ CharInfo::Id m_charInfoId;    /* for the kind (name inferred) */
    /* 0x20 */ EnemyKind m_kind;             /* name inferred */
    /* 0x24 */ ResourceKey m_resourceKey;    /* the kind's data file (name inferred) */
    /* 0x28 */ int m_registrationId;         /* from EnemyManager::Register (name inferred) */
    /* 0x2C */ unsigned int m_creationFrame; /* stage frame when this enemy was created */
    /* 0x30 */ boost::shared_ptr<EnemyCharInfo> m_charInfo;
    /* 0x38 */ boost::weak_ptr<EnemyCharInfo> m_weakCharInfo;
    /* 0x40 */ boost::weak_ptr<CharInfo> m_nearestPlayer;
    /* 0x48 */ Vector3 m_homePosition;
    /* 0x54 */ Vector3 field_0x54;
    /* 0x60 */ Angle3 m_homeRotation;
    /* 0x6C */ Vector3 m_destination;
    /* 0x78 */ Vector3 m_rotatedForward;
    /* 0x84 */ Angle3 m_desiredRotation;
    /* In the PS2 release (SLUS-21261) these two fields are at 0xA0 and 0xB0. The calls at
     * 0x37BEC0 and 0x37BEC8 repeat the Vector3 and Angle3 default constructors above. The
     * vector starts uninitialized and the three angles at zero. Their uses are unknown. */
    /* 0x90 */ Vector3 field_0x90;
    /* 0x9C */ Angle3 field_0x9C;
    /* 0xA8 */ EnemyBoundary m_boundary;
    /* 0xEC */ float m_alpha;
    /* 0xF0 */ float m_cameraTransparency;
    /* 0xF4 */ unsigned int m_cameraTransparencyMask;
    /* Stage frame when UpdateSet accepts the appearance. TYPE_BIND tests the first ten frames. */
    /* 0xF8 */ unsigned int m_appearanceFrame;
    /* Frames since creation at the last request through PlayVoice. */
    /* 0xFC */ unsigned int m_lastVoiceFrame;
};
CHECK_OFFSETOF_GC(Enemy, field_0x90, 0x90);
CHECK_OFFSETOF_GC(Enemy, field_0x9C, 0x9C);
CHECK_SIZEOF_GC(Enemy, 0x100);

/* GunSoldier and EggPierrot's ball use the first word as collision flags. The second is zero
 * in all three GameCube releases and has no known reader. The name and array size are inferred. */
extern const int g_enemyCollisionFlags[2];

/* The name that Enemy gives its CharInfo for this kind (function name inferred). */
const char *GetEnemyKindName(EnemyKind kind);

/* Sets the flags in the shared .CCL data up to the first null shape pointer. Returns the
 * range list or null if the resource is missing (function name and return type inferred). */
const SonicteamUSA::System::Range::RangeDesc *GetEnemyCollisionData(int key, int index);

/* The linker keeps the first copy, just after EnemyRefBase's constructor in BkSoldier.cpp (USA
 * (GUPE8P) 0x8018F458). The PS2 release (SLUS-21261) has a copy at 0x3DC320 and expands the
 * constructor in EnemyRefBase at 0x37BDF0. */
inline Enemy::Enemy(EnemyKind kind)
    : m_charInfoId(static_cast<CharInfo::Id>(CharInfo::ID_GUN_SOLDIER + kind)), m_kind(kind),
      m_resourceKey(static_cast<ResourceKey>(RESOURCE_GUN_SOLDIER + kind)),
      m_creationFrame(g_gameState.clock.stageFrameCount) {
    m_registrationId = EnemyManager::Instance()->Register(this);
    m_charInfo = CreateEnemyCharInfo(m_charInfoId);
    m_charInfo->SetName(GetEnemyKindName(kind));
    m_weakCharInfo = m_charInfo;
    m_homePosition.Clear();
    m_homeRotation.Clear();
    field_0x54.Clear();
    m_destination.Clear();
    m_desiredRotation.Clear();
    m_rotatedForward.Clear();
    m_alpha = 0.0f;
    m_cameraTransparency = 1.0f;
    m_cameraTransparencyMask = 0;
    m_appearanceFrame = 0;
    m_lastVoiceFrame = 0;
}

#endif
