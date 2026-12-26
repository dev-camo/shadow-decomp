#ifndef GAME_PLAYERBEHAVIORELECTRICCIRCUIT_H
#define GAME_PLAYERBEHAVIORELECTRICCIRCUIT_H

#include "Game/PlayerBehavior.h"
#include "Game/UnkHandle_800ABCE8.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsElectricCircuit (class name from RTTI, with
 * Player::Behavior::InitializeArgs as its only base): the arguments for ElectricCircuit (id 0x21),
 * 0x14 bytes. ElectricCircuit::Initialize copies field_0x8 into m_handle and passes field_0x10 to
 * fn_800ABAA4. */
class InitializeArgsElectricCircuit : public InitializeArgs {
  public:
    InitializeArgsElectricCircuit(const UnkHandle_800ABCE8 &handle, bool flag)
        : InitializeArgs(0x21), field_0x8(handle), field_0x10(flag) {}
    virtual ~InitializeArgsElectricCircuit() {}

    /* 0x08 */ UnkHandle_800ABCE8 field_0x8;
    /* 0x10 */ bool field_0x10;
};
CHECK_SIZEOF(InitializeArgsElectricCircuit, 0x14);

/* Player::Behavior::ElectricCircuit (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the player electric-circuit path-following behaviour with id 0x21 (0x44 bytes). Parameter
 * and private member names are inferred. */
class ElectricCircuit : public Behavior {
  public:
    /* Leaves m_up, m_forward, m_speed, and m_state uninitialized; Initialize() initializes m_up,
     * m_speed, and m_state before Update() runs. */
    ElectricCircuit(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ElectricCircuit();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters ElectricCircuit: args must be an InitializeArgsElectricCircuit (static_cast); calls
     * m_player->DropHeldObject(), copies field_0x8 into m_handle and configures it via fn_800ABAA4,
     * seeds m_speed and m_up from the player, sets the status bits ElectricCircuit,
     * IgnoreSearchPath, NoChaosPower and KeepRotation and clears the status bit OnGround, plays
     * motion 6, calls fn_800A2AD8 and fn_8034DF48(1, -2), and sets m_state = 0. m_player and its
     * m_motion and m_effect must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits ElectricCircuit: clears the status bits ElectricCircuit, IgnoreSearchPath, NoChaosPower
     * and KeepRotation, resets m_handle, zeroes player pitch and roll via DegreesToRadians(0.0f),
     * and calls Effect::StopElectric and fn_8034DF48(5, -2). m_player and its m_effect must be
     * non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Handles command id 7: when the status bits Invincible and InvincibleForTime are both clear,
     * requests behaviour 0x1F if m_player->IsDamageFatal() is true, otherwise calls
     * fn_800B7D48(m_player, 10) and m_player->SetInvincibleTime(2.0f); always marks the command as
     * received for id 7. */
    virtual void fn_80072420(CharCommand *command);
    /* Advances the 3-state ElectricCircuit loop (0: move to 1 and play sound 0x722F; 1: advance
     * along m_handle via fn_80076390 and play loop sound 0x7230 while moving, or move to 2 when
     * finished; 2: request Jump with normalized velocity and rescale velocity to 250 units a second
     * when non-zero). Requires Initialize() to have initialized m_state first; m_player and its
     * m_executer must be non-null when reached (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void fn_80076CA4();

    /* Allocates an ElectricCircuit for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    /* Empty behaviour-record init callback (field_0x4 of lbl_804AF420). */
    static void fn_800762C8(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;

  private:
    /* Approaches s_maxSpeed, steps m_handle by dt * m_speed, updates position/rotation
     * via fn_80076318, and writes player velocity when !fn_8000A950(dt). Returns false when
     * m_handle is empty or fn_800ABB14 returns false, and true otherwise. */
    bool fn_80076390(float dt);
    /* Samples position/forward/up from m_handle and writes player position and rotation. */
    void fn_80076318(float dt);

    /* 0x1C */ Vector3 m_up;
    /* 0x28 */ Vector3 m_forward;
    /* 0x34 */ UnkHandle_800ABCE8 m_handle;
    /* 0x3C */ float m_speed;
    /* 0x40 */ int m_state;
};
CHECK_SIZEOF(ElectricCircuit, 0x44);

} // namespace Behavior
} // namespace Player

/* ElectricCircuit's behaviour record (placeholder name, USA GUPE8P address 0x804AF420). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AF420;

#endif
