#ifndef GAME_PLAYERBEHAVIORGRIND_H
#define GAME_PLAYERBEHAVIORGRIND_H

#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkHandle_800ABCE8.h"
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsGrind (class name from RTTI at USA (GUPE8P) 0x804AFE60, with
 * Player::Behavior::InitializeArgs as its only base): the arguments for Grind (id 0x11), 0x10
 * bytes. Its constructor (0x8009C498) passes 0x11 to the base constructor and copies the rail
 * handle to 0x8; its destructor (0x8009C428) and vtable (0x80520CD4) are emitted in the
 * GrindCommand handler TU. */
class InitializeArgsGrind : public InitializeArgs {
  public:
    InitializeArgsGrind(const UnkHandle_800ABCE8 &handle)
        : InitializeArgs(0x11), m_handle(handle) {}
    virtual ~InitializeArgsGrind() {}

    /* 0x08 */ UnkHandle_800ABCE8 m_handle;
};
CHECK_SIZEOF(InitializeArgsGrind, 0x10);
CHECK_OFFSETOF(InitializeArgsGrind, m_handle, 0x08);

/* Player::Behavior::Grind (class name from RTTI at USA (GUPE8P) 0x804AFF70, with
 * Player::Behavior::Behavior as its only base): player rail-grinding behaviour (id 0x11, name
 * "Grind"), 0x70 bytes. Layout and member names are inferred from the recovered methods. */
class Grind : public Behavior {
  public:
    Grind(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Grind();

    /* Checks whether the player can enter Grind from args (dynamic_cast to InitializeArgsGrind,
     * unchecked: caller must pass InitializeArgsGrind): queries the rail position/forward/up via
     * fn_800ABAE8, requires the player (or previous record from player->GetHistoryRecord(1),
     * unchecked) to be above the rail plane, requires dot(velocity, up) <= 0.01f, and requires
     * squared distance to the rail point to be <= s_enterRadius^2. m_player must be non-null
     * (unchecked). */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Grind from args (static_cast to InitializeArgsGrind, unchecked): copies m_handle to
     * m_rail, enables rail attachment via fn_800ABAA4(&m_rail, true), initializes m_speed from
     * player velocity magnitude, clears m_flags and sets bit 0, zeroes m_offset, copies player up
     * and rail forward, projects velocity onto m_forward, sets the status bits Grind,
     * IgnoreSearchPath, KeepRotation, AimWithBody and Lean and the abilities Jump, Attack and
     * UseWeapon, starts motion 0x15 (blend 10.0f) at rate 1.0f, registers fn_800816F0 as the
     * motion-event callback, sets m_state = 0, enables motion loop flag (fn_800AA700(true)), and
     * notifies Player::Effect via fn_800A2C70. m_player and referenced sub-tasks must be non-null
     * (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Leaves Grind: resets the status bits and abilities that Initialize sets, sets the status bit
     * IgnoreSearchPathUntilLeft, releases m_rail via fn_8007684C, zeroes player pitch and roll,
     * clears the motion-event callback, calls fn_800AA700(false), and notifies Player::Effect via
     * fn_800A2C4C. m_player and referenced sub-tasks must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Handles commands during Grind (command must be non-null, unchecked): marks the handled
     * commands as received (0x102 sets m_flags bit 5; 0x104 sets bit 2; 0x106 sets bit 3 when the
     * status bit HoldObject is clear; 0x11E sets bit 4; 2 and 0x121 consume only; 3
     * (SetAngleCommand) when fn_8007646C(&m_rail) is true copies m_angles to player rotation and
     * refreshes m_rail/m_forward, and marks it as received either way; 4 (ClrVelocityCommand)
     * zeroes m_speed; 5 (SetVelocityCommand) sets m_speed to velocity magnitude). */
    virtual void fn_80072420(CharCommand *command);
    /* Advances along m_rail by m_speed * dt (requests behaviour 2 and returns if m_rail is empty or
     * fn_800ABB14 fails), dispatches on m_state (0: plays motion 0x15 and falls through to 1; 1:
     * sends DamageCommand(1.0f, 4) if rail type == 3, handles landing/jump/switch/attack/throw
     * flags, updates pose and speed; 2: landing recovery until bit 1 clears; 3: rail-switch arc via
     * fn_800813D8; 4: throw via fn_800B7BCC; 5: melee weapon attack), resets the status bit
     * OnGround, updates the player's velocity (when !fn_8000A950(dt)), resets bits 1 to 3 of
     * m_flags, and updates grind spark effect via fn_800A2C28. m_player and referenced sub-tasks
     * must be non-null (unchecked). */
    virtual void Update(float dt);
    virtual void fn_80076CA4();

    /* Motion-event callback (name inferred from address): event 0xD003 sets m_flags bit 1; event
     * 0x5000 sets bit 6 for arg 1 or bit 7 for arg 3. */
    void fn_800816F0(MotionEventArgs &args);

    /* Factory function registered in lbl_804AFF64. */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Searches for an adjacent grind rail on the local +X side (outDir = 1) or -X side (outDir = 2)
     * selected by fn_80093C60 (written to *outDir when non-null) when the status bit HasInput is
     * set. */
    UnkHandle_800ABCE8 fn_80081788(int *outDir);
    /* Updates player position and orientation along m_rail for step dt. */
    void fn_8008156C(float dt);
    /* Updates player position and orientation during a rail switch (m_state == 3). */
    void fn_800813D8(float dt);
    /* Updates m_speed: applies drag when the status bit HasWeapon is set and
     * m_player->m_weapon->UnkSlot17() is true; then, while PlayerStatus::IgnoreAccel is clear,
     * applies slope acceleration, decays speeds above 360.0f toward 360.0f by 100.0f * dt (not
     * clamped below 360.0f), and enforces a 10.0f lower floor. */
    void fn_8008121C(float dt);
    /* Attempts a rail switch via fn_80081788; on success enters m_state = 3 and returns true. */
    bool fn_80081080();

  public:
    /* 0x1C */ Vector3 m_offset;
    /* 0x28 */ Vector3 m_up;
    /* 0x34 */ Vector3 m_forward;
    /* 0x40 */ Vector3 m_switchTargetPos;
    /* 0x4C */ Vector3 m_switchStartPos;
    /* 0x58 */ UnkHandle_800ABCE8 m_rail;
    /* 0x60 */ float m_switchTimer;
    /* 0x64 */ float m_speed;
    /* 0x68 */ UnkBitFlagWord<u32> m_flags;
    /* 0x6C */ int m_state;
};
CHECK_SIZEOF(Grind, 0x70);
CHECK_OFFSETOF(Grind, m_offset, 0x1C);
CHECK_OFFSETOF(Grind, m_up, 0x28);
CHECK_OFFSETOF(Grind, m_forward, 0x34);
CHECK_OFFSETOF(Grind, m_switchTargetPos, 0x40);
CHECK_OFFSETOF(Grind, m_switchStartPos, 0x4C);
CHECK_OFFSETOF(Grind, m_rail, 0x58);
CHECK_OFFSETOF(Grind, m_switchTimer, 0x60);
CHECK_OFFSETOF(Grind, m_speed, 0x64);
CHECK_OFFSETOF(Grind, m_flags, 0x68);
CHECK_OFFSETOF(Grind, m_state, 0x6C);

} // namespace Behavior
} // namespace Player

extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFF64;

#endif
