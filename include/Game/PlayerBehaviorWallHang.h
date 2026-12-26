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

/* Global collision attribute masks defined in PlayerBehaviorWallHang.cpp (USA (GUPE8P)
 * 0x805E4514 = 2 and 0x805E4518 = 0x200; Japan (GUPJ8P) 0x805E4B34/0x805E4B38; PAL (GUPP8P)
 * 0x805E55D4/0x805E55D8; placeholder names). lbl_805E4514 is tested by WallHang::fn_80091528 and
 * other collision checks; lbl_805E4518 is tested by WallJump and other collision checks. */
extern u32 lbl_805E4514;
extern u32 lbl_805E4518;

/* Player::Behavior::InitializeArgsWallHang (class name from RTTI at USA (GUPE8P) 0x804B1124, with
 * Player::Behavior::InitializeArgs as its only base): arguments for WallHang (id 0xD), 0x1C bytes.
 * WallHang::Initialize dynamic_casts &args to this type and reads the vector at 0x8 and the
 * CharInfo weak pointer at 0x14. JumpDash supplies the constructor and implicit destructor
 * (USA 0x80088240 and 0x800881D0). WallJump calls the same copies. */
class InitializeArgsWallHang : public InitializeArgs {
  public:
    InitializeArgsWallHang(const Vector3 &wallNormal, const boost::weak_ptr<CharInfo> &target)
        : InitializeArgs(0xD), field_0x8(wallNormal), field_0x14(target) {}

    /* 0x08 */ Vector3 field_0x8;
    /* 0x14 */ boost::weak_ptr<CharInfo> field_0x14;
};
CHECK_SIZEOF(InitializeArgsWallHang, 0x1C);
CHECK_OFFSETOF(InitializeArgsWallHang, field_0x8, 0x8);
CHECK_OFFSETOF(InitializeArgsWallHang, field_0x14, 0x14);

/* Player::Behavior::WallHang (class name from RTTI at USA (GUPE8P) 0x804B1240, with
 * Player::Behavior::Behavior as its only base): player wall-hang behaviour (id 0xD), 0x50 bytes.
 * Member names and private helper signatures are inferred from its implementation and vtable
 * (USA (GUPE8P) 0x80520B94). */
class WallHang : public Behavior {
  public:
    /* Constructs WallHang with name "WallHang" and behaviour id 0xD. Leaves m_state,
     * m_wallNormal, m_inputDir, m_lockTimer, m_hangTimer, m_wallHitCount and m_side uninitialized
     * in matching builds, as the original does. Initialize sets m_state, m_wallNormal,
     * m_lockTimer, m_hangTimer, m_side (via fn_800913C8) and m_wallInfo before Update or
     * fn_80072420 run, and Update sets m_inputDir before reading it. m_wallHitCount is read in
     * state 2 before being reset if fn_80091528 has not fired, so non-matching builds
     * zero-initialize m_wallHitCount (see SHADOW_MATCHING in PlayerBehaviorWallHang.cpp). */
    explicit WallHang(const boost::shared_ptr<PlayerBase> &player);
    virtual ~WallHang();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Dynamic-casts &args to const InitializeArgsWallHang * and dereferences the result unchecked
     * (caller must pass an InitializeArgsWallHang), sets the status bits WallHang and
     * KeepGroundNormal and the ability Jump, zeros field_0x18, calls
     * fn_800913C8(wallArgs->field_0x8), stores m_wallNormal, m_lockTimer = 0.125f, m_hangTimer =
     * 2.0f, m_state = 0 and m_wallInfo, registers a CharaColliMoveRecord via
     * PlayerBase::SetMoveRecord and sets the status bit OwnMoveRecord, calls
     * m_sound->PlaySound(0x13), and calls fn_8034DF48(10, m_player->field_0x54) discarding the
     * returned weak_ptr. m_player and m_player->m_sound must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Clears the status bits Gravity, WallRun, WallHang, KeepGroundNormal, KeepUpVector and
     * OwnMoveRecord, resets the ability Jump, clears the callback at m_collisionEventHandler and
     * calls PlayerBase::ClearMoveRecord. m_player must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Handles command 0x104 (when m_lockTimer <= 0.0f: computes a vector via fn_80091228, sends
     * WallJumpCommand to the locked CharInfo if PlayerBase::GetMoveRecord returns a live record,
     * and requests behaviour 0x10 via InitializeArgsWallJump; marks the command as received) and
     * command 0x106 (when m_lockTimer <= 0.0f: calls fn_80091640; marks the command as received).
     * command, m_player and m_player->m_executer must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Decrements m_lockTimer (clamped at 0.0f) and m_hangTimer (calling fn_80091640 and returning
     * when < 0.0f); updates state 0 (advances to state 1 when input length^2 > 0.16f and dot(input,
     * forward) > 0.0f, plays motion 0x11 or 0x12 with blend 5.0f, calls fn_80091640 when
     * fn_80091598 returns false), state 1 (sets the status bits Gravity, WallRun and KeepUpVector,
     * clears WallHang, assigns m_up = m_wallNormal, binds fn_80091528 to m_collisionEventHandler,
     * sets m_state = 2, m_hangTimer = 1.0f, plays motion 0x13 or 0x14 with blend 10.0f), or state 2
     * (adds forward * 500.0f to field_0x24, calls PlayerBase::UpdatePosition, assigns m_up =
     * m_wallNormal, calls fn_80091640 if input/dot check fails or m_wallHitCount == 0, resets
     * m_wallHitCount = 0); calls fn_80091640 when m_ground->field_0x24 is set and
     * m_ground->field_0x20 < 10.0f; sets the status bit OnGround and calls fn_8009728C(m_player,
     * 0). m_player, m_executer, m_motion and m_ground must be non-null (unchecked). */
    virtual void Update(float dt);
    virtual void fn_80076CA4();

    /* Behaviour factory callbacks registered in lbl_804B1234 (USA (GUPE8P) 0x804B1234). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void Init(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Computes a direction vector from m_wallNormal, m_inputDir and player orientation. */
    Vector3 fn_80091228();
    /* Updates m_player->m_rotation.y, m_player->m_normal and m_side (0 or 1) from normal. */
    void fn_800913C8(const Vector3 &normal);
    /* Collision callback bound to m_player->m_collisionEventHandler in state 1; updates
     * m_wallNormal from the hit's normal, calls fn_800913C8, and increments m_wallHitCount when the
     * low 28 bits of result->GetRangeFlags() share a bit with lbl_805E4514. */
    void fn_80091528(CollisionEventArgs &event);
    /* Probes along -m_wallNormal for s_wallCheckOffset + m_player->m_radius using fn_800979A0
     * (mask 0x1A93, arg4 0x40000, arg5 2); returns !(distance < 0.0f). */
    bool fn_80091598();
    /* Sets m_player->field_0x18 = m_wallNormal * 50.0f and requests behaviour 2 (Fall) via
     * m_player->m_executer->fn_800A7F14. */
    void fn_80091640();

    /* 0x1C */ int m_state;
    /* 0x20 */ Vector3 m_wallNormal;
    /* 0x2C */ Vector3 m_inputDir;
    /* 0x38 */ float m_lockTimer;
    /* 0x3C */ float m_hangTimer;
    /* 0x40 */ int m_wallHitCount;
    /* 0x44 */ int m_side;
    /* 0x48 */ boost::weak_ptr<CharInfo> m_wallInfo;
};
CHECK_SIZEOF(WallHang, 0x50);

} // namespace Behavior
} // namespace Player

extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B1234;

#endif
