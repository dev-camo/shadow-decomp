#ifndef GAME_PLAYER_PLAYERBEHAVIORELECTRICCIRCUIT_H
#define GAME_PLAYER_PLAYERBEHAVIORELECTRICCIRCUIT_H

#include "Game/Player/PlayerBehavior.h"
#include "Game/Player/PlayerPath.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* Player::Behavior::InitializeArgsElectricCircuit (class name from RTTI): the arguments for
 * ElectricCircuit, 0x14 bytes. ElectricCircuitCommand builds them. The names of the members are
 * inferred. */
class InitializeArgsElectricCircuit : public InitializeArgs {
  public:
    InitializeArgsElectricCircuit(const Path &path, bool blendRotation)
        : InitializeArgs(Type::ElectricCircuit), m_path(path), m_blendRotation(blendRotation) {}
    virtual ~InitializeArgsElectricCircuit() {}

    /* 0x08 */ Path m_path;
    /* 0x10 */ bool m_blendRotation; /* for Path::SetRotationBlend */
};
CHECK_SIZEOF(InitializeArgsElectricCircuit, 0x14);

/* Player::Behavior::ElectricCircuit (class name from RTTI): the player travels along a path through
 * an electric circuit, 0x44 bytes. The names of its functions, members and enumerators are
 * inferred. */
class ElectricCircuit : public Behavior {
  public:
    enum Mode { MODE_START = 0, MODE_MOVE, MODE_END };

    ElectricCircuit(const boost::shared_ptr<PlayerBase> &player);
    virtual ~ElectricCircuit();
    /* Always true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsElectricCircuit. The player lets go of what it holds, keeps its speed,
     * plays STATE_JUMP_DASH and gets the electric effect (Effect::StartElectric). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also turns the player upright. */
    virtual void Finalize(Type::Id nextId);
    /* DamageCommand: a player that is not invincible loses up to ten rings and becomes invincible
     * for two seconds. If the damage is fatal (IsDamageFatal), requests Dead instead. */
    virtual void OnCommand(CharCommand *command);
    /* Runs the mode: MODE_START plays SE_Z2047_DASH, MODE_MOVE lasts until the end of the path and
     * plays SE_Z2048_LIGHTSPEED_LP, and MODE_END requests Jump along the player's velocity and sets
     * its speed to s_exitSpeed. */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

    static const char *s_name;

  private:
    /* Brings m_speed closer to s_maxSpeed and moves the player along the path. Its velocity follows
     * from the distance moved. Returns false at the end of the path. */
    bool MoveAlongPath(float dt);
    /* Takes the player's position and rotation from its place on the path. */
    void UpdateTransform(float dt);

    /* 0x1C */ Vector3 m_pathUp;
    /* 0x28 */ Vector3 m_forward;
    /* 0x34 */ Path m_path;
    /* 0x3C */ float m_speed; /* units a second */
    /* 0x40 */ Mode m_mode;
};
CHECK_SIZEOF_GC(ElectricCircuit, 0x44);
CHECK_SIZEOF_PS2(ElectricCircuit, 0x50);

extern const BehaviorDesc g_electricCircuitBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
