#ifndef GAME_PLAYER_PLAYERBEHAVIOR_H
#define GAME_PLAYER_PLAYERBEHAVIOR_H

#include "Game/Player/PlayerBase.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharCommand;

namespace Player {
namespace Behavior {

/* The ids of the behaviours, named after their classes. They are an enumeration in the original:
 * the PS2 release (SLUS-21261) keeps them in one byte (Hide's CanInitialize, 0x4AB1E0). Type and Id
 * are inferred names; the North American Xbox release prints a weapon's type as "Type::Laser". */
namespace Type {
enum Id {
    Idle = 0x0, /* Fly for the flying NPCs */
    Ground,
    Fall,
    Landing,
    Ottotto,
    Jump,
    JumpDash,
    Sliding,
    HomingAttack,
    HomingJump,
    Throw,
    TurnOver,
    EdgeHang,
    WallHang,
    LineHang,
    SomethingHang,
    WallJump,
    Grind,
    SpinDash,
    DarkSpin,
    LightDash,
    PickupObject,
    PickupWeapon,
    Launch,
    Stream,
    GroundAttack,
    AirAttack,
    DriveVehicle,
    ChaosBlast,
    ChaosControl,
    Damage,
    Dead,
    ExternalControl,
    ElectricCircuit,
    Super,
    Hide, /* only NPCs have this one and the next */
    FirstMeet,
    Max /* also stands for no behaviour */
};
} // namespace Type

/* Player::Behavior::InitializeArgs (class name from RTTI): what Executer::ChangeBehavior is given
 * to change the player's behaviour, 8 bytes. The classes derived from it add what their behaviour
 * needs. The constructor and the destructor (0x80072328 in USA (GUPE8P)) are defined in the class
 * (inferred): the callers store the vtable and the id themselves. */
class InitializeArgs {
  public:
    InitializeArgs(Type::Id id) : m_id(id) {}
    virtual ~InitializeArgs() {}

    /* 0x4 */ Type::Id m_id; /* the behaviour to change to (name inferred) */
};
CHECK_SIZEOF(InitializeArgs, 0x8);

/* Player::Behavior::InitializeArgsDamage (class name from RTTI): the arguments for Damage, 0x14
 * bytes. The executers pass the vector at 0x18 of the DamageCommand that they handle. The
 * constructor (0x800723CC in USA (GUPE8P)) and the destructor (0x80072370) are defined in the class
 * (inferred): their only copies are among the code of NpcSonicTypeExecuter.cpp, the first file in
 * the link that uses them. */
class InitializeArgsDamage : public InitializeArgs {
  public:
    InitializeArgsDamage(const Vector3 &direction)
        : InitializeArgs(Type::Damage), m_direction(direction) {}
    virtual ~InitializeArgsDamage() {}

    /* 0x8 */ Vector3 m_direction; /* of the hit, zero when it has none (name inferred) */
};
CHECK_SIZEOF_GC(InitializeArgsDamage, 0x14);

/* Player::Behavior::InitializeArgsJump (class name from RTTI): the arguments for Jump, 0x14 bytes.
 * With the zero vector as the direction the player jumps along its own up vector. The constructor
 * (0x8007660C in USA (GUPE8P)) and the destructor (0x800765B0) are defined in the class (inferred):
 * their only copies are among the code of PlayerBehaviorElectricCircuit.cpp, the first file in the
 * link that uses them. */
class InitializeArgsJump : public InitializeArgs {
  public:
    InitializeArgsJump(const Vector3 &direction)
        : InitializeArgs(Type::Jump), m_direction(direction) {}
    virtual ~InitializeArgsJump() {}

    /* 0x8 */ Vector3 m_direction; /* name inferred */
};
CHECK_SIZEOF_GC(InitializeArgsJump, 0x14);

/* Player::Behavior::InitializeArgsWallJump (class name from RTTI): the arguments for WallJump, 0x20
 * bytes. The constructor (0x80092068 in USA (GUPE8P)) and the destructor (0x8009200C) are defined
 * in the class (inferred): their only copies are among the code of PlayerBehaviorWallHang.cpp, the
 * only file that uses them. The names of the members are inferred. */
class InitializeArgsWallJump : public InitializeArgs {
  public:
    InitializeArgsWallJump(const Vector3 &wallNormal, const Vector3 &direction)
        : InitializeArgs(Type::WallJump), m_wallNormal(wallNormal), m_direction(direction) {}
    virtual ~InitializeArgsWallJump() {}

    /* 0x08 */ Vector3 m_wallNormal; /* of the wall from which the player jumps */
    /* 0x14 */ Vector3 m_direction;
};
CHECK_SIZEOF_GC(InitializeArgsWallJump, 0x20);

/* Player::Behavior::Behavior (class name from RTTI): the base of the player's behaviours (Ground,
 * Jump, Super and the others), 0x1C bytes. The player's Executer runs one of them at a time:
 * - CanInitialize tells whether the player can change to this behaviour, given the id of the
 *   current one (Type::Max when there is none) and the arguments of the change.
 * - Initialize starts the behaviour. It is given the same as CanInitialize.
 * - Update runs one frame.
 * - OnCommand handles a command that was sent to the player. The executer goes on with a command
 *   only when the behaviour has not marked it as received.
 * - Finalize ends the behaviour, given the id of the next one (Type::Max when there is none).
 * - PrintDebug is empty in every behaviour, and nothing calls it.
 *
 * The comments of the derived classes do not repeat what holds for all of them:
 * - Every change makes a new object. Its constructor leaves the members that the derived class adds
 *   unset (Ground, FirstMeet and Fly set some of theirs); Initialize sets those that the other
 *   functions read.
 * - A behaviour ends by requesting another one (Executer::ChangeBehavior). When the other one
 *   refuses, the behaviour goes on.
 * - Initialize sets the status bits and the abilities that the behaviour needs, and Finalize resets
 *   them.
 * - args must belong to the behaviour, and the player must have its tasks and parts, such as
 *   m_executer, m_motion, m_effect, m_sound and m_attack. Neither is checked, with a few
 *   exceptions.
 *
 * The names of these functions are inferred. Initialize's comes from the class of its arguments and
 * from the North American Xbox release, which prints "WallJump: initialisation parameters invalid",
 * in Japanese, when they are not of the behaviour's own class (0x748E0, USA (GUPE8P) 0x80092C14;
 * EdgeHang, ExternalControl, Jump and WallHang have the same check). Other classes of that release
 * pair the word with Finalize (the texts "%s::Initialize" and "%s::Finalize" at 0x465EA8 and
 * 0x465EB8).
 *
 * In the E3 2005 prototype (G9SJ8P) PrintDebug still prints members of fifteen behaviours, each
 * with a label, and these members have their names from the labels. "Mode" tells what a behaviour
 * is doing at the moment. Nine behaviours print it, and the member with this role is called m_mode
 * in the others too.
 *
 * The constructor (0x80076C3C in USA), the destructor (0x80076B38), OnCommand (0x80072420) and
 * PrintDebug (0x80076CA4) are defined in the class (inferred): their only copies are among the code
 * of the first files in the link that need them, NpcSonicTypeExecuter.cpp for OnCommand and
 * PlayerBehaviorElectricCircuit.cpp for the others. */
class Behavior {
  public:
    /* Stores the player, the name of the behaviour ("Super", for example) and its id. */
    Behavior(const boost::shared_ptr<PlayerBase> &player, const char *name, Type::Id id)
        : m_player(player), m_name(name), m_id(id), m_self() {}
    virtual ~Behavior() {}
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args) = 0;
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args) = 0;
    virtual void Finalize(Type::Id nextId) = 0;
    virtual void OnCommand(CharCommand *) {}
    virtual void Update(float dt) = 0;
    virtual void PrintDebug() {}

    /* Sets the weak pointer to the behaviour itself (name inferred). The factories call it for each
     * new behaviour. Its only copy (0x800AE5D8 in USA (GUPE8P)) follows the first of them,
     * Player::Shadow::ShadowBehavior::Create. The pointer is taken by value: the PS2's compiler
     * expands the function when it takes a const reference, and the PS2 release calls it
     * (0x3AFDD0). */
    void SetSelf(boost::weak_ptr<Behavior> self) {
        m_self = self;
    }

    /* 0x04 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x0C */ const char *m_name;
    /* 0x10 */ Type::Id m_id;
    /* 0x14 */ boost::weak_ptr<Behavior> m_self; /* this behaviour (see SetSelf) */
};
CHECK_SIZEOF(Behavior, 0x1C);

/* The descriptor that each behaviour's file defines for the tables of the behaviour factories (type
 * and member names inferred). create returns a new behaviour for the player. A factory calls
 * onFactoryCreate of every descriptor in its table when it is created and onFactoryDestroy when it
 * is destroyed, each with its player. All the OnFactoryCreate functions are empty, and no
 * descriptor has an onFactoryDestroy. */
struct BehaviorDesc {
    /* 0x0 */ Behavior *(*create)(const boost::shared_ptr<PlayerBase> &player);
    /* 0x4 */ void (*onFactoryCreate)(const boost::shared_ptr<PlayerBase> &player);
    /* 0x8 */ void (*onFactoryDestroy)(const boost::shared_ptr<PlayerBase> &player);
};
CHECK_SIZEOF(BehaviorDesc, 0xC);

/* Player::Behavior::Factory (class name from RTTI): makes a player's behaviours. Create returns a
 * new behaviour for an id, or a null pointer when the player has none for it (name inferred). */
class Factory {
  public:
    virtual ~Factory() {}
    virtual boost::shared_ptr<Behavior> Create(Type::Id id) = 0;
};
CHECK_SIZEOF(Factory, 0x4);

} // namespace Behavior
} // namespace Player

#endif
