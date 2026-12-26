#ifndef GAME_PLAYERBEHAVIORWALLHANG_H
#define GAME_PLAYERBEHAVIORWALLHANG_H

#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;
class CharInfo;

namespace Player {
namespace Behavior {

/* The collision attributes for hanging on a wall (names inferred). The player hangs only on walls
 * that have the first (2) and, coming from JumpDash or WallJump, not the second (0x200). During the
 * run along a wall, walls with the first also count as ground. */
extern u32 g_wallHangAttribute;
extern u32 g_noWallHangAttribute;

/* Player::Behavior::InitializeArgsWallHang (class name from RTTI at USA (GUPE8P) 0x804B1124, with
 * Player::Behavior::InitializeArgs as its only base): arguments for WallHang, 0x1C bytes.
 * WallHang::Initialize dynamic_casts &args to this type and reads the vector at 0x8 and the
 * CharInfo weak pointer at 0x14. JumpDash supplies the constructor and implicit destructor (USA
 * 0x80088240 and 0x800881D0). WallJump calls the same copies. */
class InitializeArgsWallHang : public InitializeArgs {
  public:
    InitializeArgsWallHang(const Vector3 &wallNormal, const boost::weak_ptr<CharInfo> &target)
        : InitializeArgs(Type::WallHang), field_0x8(wallNormal), field_0x14(target) {}

    /* 0x08 */ Vector3 field_0x8;
    /* 0x14 */ boost::weak_ptr<CharInfo> field_0x14;
};
CHECK_SIZEOF(InitializeArgsWallHang, 0x1C);
CHECK_OFFSETOF(InitializeArgsWallHang, field_0x8, 0x8);
CHECK_OFFSETOF(InitializeArgsWallHang, field_0x14, 0x14);

/* Player::Behavior::WallHang (class name from RTTI at USA (GUPE8P) 0x804B1240, with
 * Player::Behavior::Behavior as its only base): player wall-hang behaviour, 0x50 bytes. m_mode,
 * m_restTime and m_hangSide have their names from the debug display of the E3 2005 prototype
 * (G9SJ8P, 0x800AD15C), which labels them "Mode", "RestTime" and "Hang"; the other names are
 * inferred. */
class WallHang : public Behavior {
  public:
    /* Constructs WallHang. Leaves m_mode, m_wallNormal, m_inputDir, m_lockTimer, m_restTime,
     * m_wallHitCount and m_hangSide uninitialized in matching builds, as the original does.
     * Initialize sets m_mode, m_wallNormal, m_lockTimer, m_restTime, m_hangSide (via fn_800913C8)
     * and m_wallInfo before Update or OnCommand run, and Update sets m_inputDir before reading it.
     * m_wallHitCount is read in state 2 before being reset if fn_80091528 has not fired, so
     * non-matching builds zero-initialize m_wallHitCount (see SHADOW_MATCHING in
     * PlayerBehaviorWallHang.cpp). */
    explicit WallHang(const boost::shared_ptr<PlayerBase> &player);
    virtual ~WallHang();
    /* Always returns true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Dynamic-casts &args to const InitializeArgsWallHang * and dereferences the result unchecked
     * (caller must pass an InitializeArgsWallHang), sets the status bits WallHang and
     * KeepGroundNormal and the ability Jump, zeros field_0x18, calls
     * fn_800913C8(wallArgs->field_0x8), stores m_wallNormal, m_lockTimer = 0.125f, m_restTime =
     * 2.0f, m_mode = 0 and m_wallInfo, registers a CharaColliMoveRecord via
     * PlayerBase::SetMoveRecord and sets the status bit OwnMoveRecord, calls
     * m_sound->PlaySound(0x13), and calls fn_8034DF48(10, m_player->field_0x54) discarding the
     * returned weak_ptr. m_player and m_player->m_sound must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Clears the status bits Gravity, WallRun, WallHang, KeepGroundNormal, KeepUpVector and
     * OwnMoveRecord, resets the ability Jump, clears the callback at m_collisionEventHandler and
     * calls PlayerBase::ClearMoveRecord. m_player must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Handles command 0x104 (when m_lockTimer <= 0.0f: computes a vector via fn_80091228, sends
     * WallJumpCommand to the locked CharInfo if PlayerBase::GetMoveRecord returns a live record,
     * and requests WallJump via InitializeArgsWallJump; marks the command as received) and command
     * 0x106 (when m_lockTimer <= 0.0f: calls fn_80091640; marks the command as received). command,
     * m_player and m_player->m_executer must be non-null (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* Decrements m_lockTimer (clamped at 0.0f) and m_restTime (calling fn_80091640 and returning
     * when < 0.0f); updates state 0 (advances to state 1 when input length^2 > 0.16f and dot(input,
     * forward) > 0.0f, plays STATE_WALL_HANG_RIGHT or STATE_WALL_HANG_LEFT with blend 5.0f, calls
     * fn_80091640 when fn_80091598 returns false), state 1 (sets the status bits Gravity, WallRun
     * and KeepUpVector, clears WallHang, assigns m_up = m_wallNormal, binds fn_80091528 to
     * m_collisionEventHandler, sets m_mode = 2, m_restTime = 1.0f, plays STATE_WALL_RUN_RIGHT or
     * STATE_WALL_RUN_LEFT with blend 10.0f), or state 2 (adds forward * 500.0f to field_0x24, calls
     * PlayerBase::UpdatePosition, assigns m_up = m_wallNormal, calls fn_80091640 if input/dot check
     * fails or m_wallHitCount == 0, resets m_wallHitCount = 0); calls fn_80091640 when
     * m_ground->isFound is set and m_ground->distance < 10.0f; sets the status bit OnGround and
     * calls MoveWithCollision(m_player, 0). m_player, m_executer, m_motion and m_ground must be
     * non-null (unchecked). */
    virtual void Update(float dt);
    virtual void PrintDebug();

    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Computes a direction vector from m_wallNormal, m_inputDir and player orientation. */
    Vector3 fn_80091228();
    /* Updates m_player->m_rotation.y, m_player->m_normal and m_hangSide (0 or 1) from normal. */
    void fn_800913C8(const Vector3 &normal);
    /* Collision callback bound to m_player->m_collisionEventHandler in state 1; updates
     * m_wallNormal from the hit's normal, calls fn_800913C8, and increments m_wallHitCount when the
     * low 28 bits of result->GetRangeFlags() share a bit with g_wallHangAttribute. */
    void fn_80091528(CollisionEventArgs &event);
    /* Probes along -m_wallNormal for s_wallCheckOffset + m_player->m_radius using GetHitDistance
     * (mask 0x1A93, arg4 0x40000, arg5 2); returns !(distance < 0.0f). */
    bool fn_80091598();
    /* Sets m_player->field_0x18 = m_wallNormal * 50.0f and requests Fall via
     * m_player->m_executer->ChangeBehavior. */
    void fn_80091640();

    /* 0x1C */ int m_mode;
    /* 0x20 */ Vector3 m_wallNormal;
    /* 0x2C */ Vector3 m_inputDir;
    /* 0x38 */ float m_lockTimer;
    /* 0x3C */ float m_restTime;
    /* 0x40 */ int m_wallHitCount;
    /* 0x44 */ int m_hangSide;
    /* 0x48 */ boost::weak_ptr<CharInfo> m_wallInfo;
};
CHECK_SIZEOF(WallHang, 0x50);

extern const BehaviorDesc g_wallHangBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
