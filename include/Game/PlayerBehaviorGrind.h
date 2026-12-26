#ifndef GAME_PLAYERBEHAVIORGRIND_H
#define GAME_PLAYERBEHAVIORGRIND_H

#include "Game/PlayerBehavior.h"
#include "Game/PlayerCalc.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/PlayerPath.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsGrind (class name from RTTI at USA (GUPE8P) 0x804AFE60, with
 * Player::Behavior::InitializeArgs as its only base): the arguments for Grind, 0x10 bytes: the path
 * of the rail. The constructor (0x8009C498) and the destructor (0x8009C428) are defined in the
 * class: their only copies and the vtable (0x80520CD4) are in Game/PlayerCommand.cpp, whose
 * GrindCommand is the only user. */
class InitializeArgsGrind : public InitializeArgs {
  public:
    InitializeArgsGrind(const Path &path) : InitializeArgs(Type::Grind), m_path(path) {}
    virtual ~InitializeArgsGrind() {}

    /* 0x08 */ Path m_path;
};
CHECK_SIZEOF(InitializeArgsGrind, 0x10);
CHECK_OFFSETOF(InitializeArgsGrind, m_path, 0x08);

/* Player::Behavior::Grind (class name from RTTI at USA (GUPE8P) 0x804AFF70, with
 * Player::Behavior::Behavior as its only base): player rail-grinding behaviour (name "Grind"), 0x70
 * bytes. m_mode, m_flags, m_speed, m_jumpPos and m_pathUp have their names from the debug display
 * of the E3 2005 prototype (G9SJ8P, 0x8009C0A4), which labels them "Mode", "Flag", "Speed",
 * "JumpPos" and "PathUp"; the other names are inferred. */
class Grind : public Behavior {
  public:
    Grind(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Grind();

    /* Checks whether the player can enter Grind from args (dynamic_cast to InitializeArgsGrind,
     * unchecked: caller must pass InitializeArgsGrind): queries the rail position/forward/up
     * (Path::GetTransform), requires the player (or previous record from
     * player->GetHistoryRecord(1), unchecked) to be above the rail plane, requires dot(velocity,
     * up) <= 0.01f, and requires squared distance to the rail point to be <= s_enterRadius^2.
     * m_player must be non-null (unchecked). */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters Grind from args (static_cast to InitializeArgsGrind, unchecked): copies the path to
     * m_rail and turns the blending of its directions on (Path::SetRotationBlend), initializes
     * m_speed from player velocity magnitude, clears m_flags and sets bit 0, zeroes m_jumpPos,
     * copies player up and rail forward, projects velocity onto m_forward, sets the status bits
     * Grind, IgnoreSearchPath, KeepRotation, AimWithBody and Lean and the abilities Jump, Attack
     * and UseWeapon, starts STATE_GRIND (blend 10.0f) with the motion parameter 1.0f, registers
     * fn_800816F0 as the motion-event callback, sets m_mode = 0, lets the head turn to the target
     * (SetLookAtTarget), and starts the grind effect (Effect::StartGrind). m_player and referenced
     * sub-tasks must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Leaves Grind: resets the status bits and abilities that Initialize sets, sets the status bit
     * IgnoreSearchPathUntilLeft, empties m_rail, zeroes player pitch and roll, clears the
     * motion-event callback, stops the turning of the head, and ends the grind effect. m_player and
     * referenced sub-tasks must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Handles commands during Grind (command must be non-null, unchecked): marks the handled
     * commands as received (0x102 sets m_flags bit 5; 0x104 sets bit 2; 0x106 sets bit 3 when the
     * status bit HoldObject is clear; 0x11E sets bit 4; 2 and 0x121 consume only; 3
     * (SetAngleCommand) when m_rail is not empty copies m_angles to player rotation and refreshes
     * m_rail/m_forward, and marks it as received either way; 4 (ClrVelocityCommand) zeroes m_speed;
     * 5 (SetVelocityCommand) sets m_speed to velocity magnitude). */
    virtual void OnCommand(CharCommand *command);
    /* Advances along m_rail by m_speed * dt (requests Fall and returns if m_rail is empty or at its
     * end), dispatches on m_mode (0: plays STATE_GRIND and falls through to 1; 1: sends
     * DamageCommand(1.0f, 4) if the rail hurts (Path::KIND_GRIND_DAMAGE), handles
     * landing/jump/switch/attack/throw flags, updates pose and speed; 2: landing recovery until bit
     * 1 clears; 3: rail-switch arc via fn_800813D8; 4: throw via ThrowHeldObject; 5: melee weapon
     * attack), resets the status bit OnGround, updates the player's velocity (when
     * !fn_8000A950(dt)), resets bits 1 to 3 of m_flags, and stops or starts the sound of the grind
     * effect (Effect::SetGrindPlaying). m_player and referenced sub-tasks must be non-null
     * (unchecked). */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* Motion-event callback (name inferred from address): event 0xD003 sets m_flags bit 1; event
     * 0x5000 sets bit 6 for arg 1 or bit 7 for arg 3. */
    void fn_800816F0(MotionEventArgs &args);

    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* With input to the right or to the left (GetRelativeDirection), looks for a rail on that side
     * and returns it, otherwise an invalid path. When side is not null, the side is stored there,
     * even if there is no rail. */
    Path fn_80081788(RelativeDirection *side);
    /* Updates player position and orientation along m_rail for step dt. */
    void fn_8008156C(float dt);
    /* Updates player position and orientation during a rail switch (m_mode == 3). */
    void fn_800813D8(float dt);
    /* Updates m_speed: applies drag when the status bit HasWeapon is set and
     * m_player->m_weapon->UnkSlot17() is true; then, while PlayerStatus::IgnoreAccel is clear,
     * applies slope acceleration, decays speeds above 360.0f toward 360.0f by 100.0f * dt (not
     * clamped below 360.0f), and enforces a 10.0f lower floor. */
    void fn_8008121C(float dt);
    /* Attempts a rail switch via fn_80081788; on success enters m_mode = 3 and returns true. */
    bool fn_80081080();

  public:
    /* 0x1C */ Vector3 m_jumpPos;
    /* 0x28 */ Vector3 m_pathUp;
    /* 0x34 */ Vector3 m_forward;
    /* 0x40 */ Vector3 m_switchTargetPos;
    /* 0x4C */ Vector3 m_switchStartPos;
    /* 0x58 */ Path m_rail;
    /* 0x60 */ float m_switchTimer;
    /* 0x64 */ float m_speed;
    /* 0x68 */ UnkBitFlagWord<u32> m_flags;
    /* 0x6C */ int m_mode;
};
CHECK_SIZEOF(Grind, 0x70);
CHECK_OFFSETOF(Grind, m_jumpPos, 0x1C);
CHECK_OFFSETOF(Grind, m_pathUp, 0x28);
CHECK_OFFSETOF(Grind, m_forward, 0x34);
CHECK_OFFSETOF(Grind, m_switchTargetPos, 0x40);
CHECK_OFFSETOF(Grind, m_switchStartPos, 0x4C);
CHECK_OFFSETOF(Grind, m_rail, 0x58);
CHECK_OFFSETOF(Grind, m_switchTimer, 0x60);
CHECK_OFFSETOF(Grind, m_speed, 0x64);
CHECK_OFFSETOF(Grind, m_flags, 0x68);
CHECK_OFFSETOF(Grind, m_mode, 0x6C);

extern const BehaviorDesc g_grindBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
