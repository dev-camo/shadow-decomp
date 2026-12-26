#ifndef GAME_PLAYERBEHAVIORELECTRICCIRCUIT_H
#define GAME_PLAYERBEHAVIORELECTRICCIRCUIT_H

#include "Game/PlayerBehavior.h"
#include "Game/PlayerPath.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsElectricCircuit (class name from RTTI, with
 * Player::Behavior::InitializeArgs as its only base): the arguments for ElectricCircuit, 0x14
 * bytes: the path, and whether its directions are blended (Path::SetRotationBlend). */
class InitializeArgsElectricCircuit : public InitializeArgs {
  public:
    InitializeArgsElectricCircuit(const Path &path, bool blendRotation)
        : InitializeArgs(Type::ElectricCircuit), m_path(path), m_blendRotation(blendRotation) {}
    virtual ~InitializeArgsElectricCircuit() {}

    /* 0x08 */ Path m_path;
    /* 0x10 */ bool m_blendRotation;
};
CHECK_SIZEOF(InitializeArgsElectricCircuit, 0x14);

/* Player::Behavior::ElectricCircuit (class name from RTTI, with Player::Behavior::Behavior as its
 * base): the player electric-circuit path-following behaviour (0x44 bytes). Parameter and private
 * member names are inferred. */
class ElectricCircuit : public Behavior {
  public:
    /* Leaves m_pathUp, m_forward, m_speed, and m_mode uninitialized; Initialize() initializes
     * m_pathUp, m_speed, and m_mode before Update() runs. */
    ElectricCircuit(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ElectricCircuit();
    /* Always returns true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters ElectricCircuit: args must be an InitializeArgsElectricCircuit (static_cast); calls
     * m_player->DropHeldObject(), copies the path of args into m_path and sets whether its
     * directions are blended, seeds m_speed and m_pathUp from the player, sets the status bits
     * ElectricCircuit, IgnoreSearchPath, NoChaosPower and KeepRotation and clears the status bit
     * OnGround, plays STATE_JUMP_DASH, calls Effect::StartElectric and fn_8034DF48(1, -2), and sets
     * m_mode =
     * 0. m_player and its m_motion and m_effect must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits ElectricCircuit: clears the status bits ElectricCircuit, IgnoreSearchPath, NoChaosPower
     * and KeepRotation, resets m_path, zeroes player pitch and roll via DegreesToRadians(0.0f), and
     * calls Effect::StopElectric and fn_8034DF48(5, -2). m_player and its m_effect must be non-null
     * (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Handles command id 7: when the status bits Invincible and InvincibleForTime are both clear,
     * requests Dead if m_player->IsDamageFatal() is true, otherwise calls ScatterRings(m_player,
     * 10) and m_player->SetInvincibleTime(2.0f); always marks the command as received for id 7. */
    virtual void OnCommand(CharCommand *command);
    /* Advances the 3-state ElectricCircuit loop (0: move to 1 and play sound 0x722F; 1: advance
     * along m_path via fn_80076390 and play loop sound 0x7230 while moving, or move to 2 when
     * finished; 2: request Jump with normalized velocity and rescale velocity to 250 units a second
     * when non-zero). Requires Initialize() to have initialized m_mode first; m_player and its
     * m_executer must be non-null when reached (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void PrintDebug();

    /* Allocates an ElectricCircuit for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;

  private:
    /* Approaches s_maxSpeed, steps m_path by dt * m_speed, updates position/rotation via
     * fn_80076318, and writes player velocity when !fn_8000A950(dt). Returns false when m_path is
     * empty or at its end, and true otherwise. */
    bool fn_80076390(float dt);
    /* Samples position/forward/up from m_path and writes player position and rotation. */
    void fn_80076318(float dt);

    /* 0x1C */ Vector3 m_pathUp;
    /* 0x28 */ Vector3 m_forward;
    /* 0x34 */ Path m_path;
    /* 0x3C */ float m_speed;
    /* 0x40 */ int m_mode;
};
CHECK_SIZEOF(ElectricCircuit, 0x44);

extern const BehaviorDesc g_electricCircuitBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
