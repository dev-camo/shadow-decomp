#ifndef GAME_PLAYERBEHAVIOR_H
#define GAME_PLAYERBEHAVIOR_H

#include "Game/PlayerBase.h"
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

/* Player::Behavior::InitializeArgs (class name from RTTI): what Player::Executer's ChangeBehavior
 * is given to change the player's behaviour, 8 bytes. Its vtable (0x8051FDF8 in USA (GUPE8P)) holds
 * only the destructor (0x80072328). The constructor and the destructor are defined in the class
 * (inferred), as Player::Control::InitializeArgs's are: the callers store the vtable and the id
 * themselves. m_id is the id of the behaviour to change to (name inferred):
 * Executer::ChangeBehavior passes it to the factory's Create. */
class InitializeArgs {
  public:
    InitializeArgs(Type::Id id) : m_id(id) {}
    virtual ~InitializeArgs() {}

    /* 0x4 */ Type::Id m_id;
};
CHECK_SIZEOF(InitializeArgs, 0x8);

/* Player::Behavior::InitializeArgsDamage (class name from RTTI, with
 * Player::Behavior::InitializeArgs as its only base): the arguments for the behaviour with id
 * 0x1E, 0x14 bytes. The constructor passes 0x1E to the base constructor and copies the vector to
 * 0x8. The constructor and the destructor are defined in the class (inferred): their only copies
 * (0x800723CC and 0x80072370 in USA (GUPE8P)) and the vtable (0x8051FDEC) precede
 * Player::Shadow::ShadowExecuter's file, which calls both copies. The constructor is called out
 * of line at its use (0x800AF718); the reason is not established. ShadowExecuter passes the
 * vector at 0x18 of the DamageCommand it handles. */
class InitializeArgsDamage : public InitializeArgs {
  public:
    InitializeArgsDamage(const Vector3 &vector) : InitializeArgs(Type::Damage), field_0x8(vector) {}
    virtual ~InitializeArgsDamage() {}

    /* 0x8 */ Vector3 field_0x8;
};
CHECK_SIZEOF(InitializeArgsDamage, 0x14);

/* Player::Behavior::InitializeArgsJump (class name from RTTI at 0x804AF490, with
 * Player::Behavior::InitializeArgs as its only base): the arguments for the behaviour with id 5,
 * 0x14 bytes. The constructor (0x8007660C in USA (GUPE8P)) passes 5 to the base constructor and
 * copies vector to 0x8; both constructor and destructor (0x800765B0) are defined in the class
 * (inferred from their weak emission after ElectricCircuit::Update and vtable/RTTI placement after
 * ElectricCircuit and Behavior). */
class InitializeArgsJump : public InitializeArgs {
  public:
    InitializeArgsJump(const Vector3 &vector) : InitializeArgs(Type::Jump), field_0x8(vector) {}
    virtual ~InitializeArgsJump() {}

    /* 0x8 */ Vector3 field_0x8;
};
CHECK_SIZEOF(InitializeArgsJump, 0x14);

/* Player::Behavior::InitializeArgsWallJump (class name from RTTI at USA (GUPE8P) 0x804B1294, with
 * Player::Behavior::InitializeArgs as its only base): the arguments for the behaviour with id
 * 0x10 (WallJump), 0x20 bytes. The constructor (USA (GUPE8P) 0x80092068) passes 0x10 to the base
 * constructor and copies the two vectors to 0x8 and 0x14; the destructor (0x8009200C) and vtable
 * (0x80520BC4) are emitted in PlayerBehaviorWallHang.cpp. */
class InitializeArgsWallJump : public InitializeArgs {
  public:
    InitializeArgsWallJump(const Vector3 &arg0, const Vector3 &arg1)
        : InitializeArgs(Type::WallJump), field_0x8(arg0), field_0x14(arg1) {}
    virtual ~InitializeArgsWallJump() {}

    /* 0x08 */ Vector3 field_0x8;
    /* 0x14 */ Vector3 field_0x14;
};
CHECK_SIZEOF(InitializeArgsWallJump, 0x20);

/* Player::Behavior::Behavior (class name from RTTI): the base of the player behaviours (Super,
 * Ground, Jump and the other Player::Behavior classes), 0x1C bytes. Its constructor (0x80076C3C),
 * destructor (0x80076B38), OnCommand (0x80072420), and PrintDebug (0x80076CA4) are defined in the
 * class (inferred from their weak emission and vtable placement in PlayerBehaviorElectricCircuit).
 *
 * Its vtable (0x80520030) leaves slots 1, 2, 3 and 5 pure. Slots 1 and 3 are named after
 * Player::Behavior::Super's implementations and the others after their own implementations; their
 * purpose is unknown. Initialize's name is inferred from the class of its argument and from the
 * North American Xbox release, which prints "WallJump: initialisation parameters invalid", in
 * Japanese, when the arguments are not of the behaviour's own class (0x748E0, USA (GUPE8P)
 * 0x80092C14; EdgeHang, ExternalControl, Jump and WallHang have the same check). Player::Executer's
 * Executer::ChangeBehavior calls slot 1 of a new behaviour with the m_id of the current one (0x25
 * when there is none) and the arguments, and changes to the new behaviour only when it returns
 * true; it then calls slot 3 of the current behaviour with the new behaviour's m_id and Initialize
 * of the new one with the same two arguments as slot 1. The executer's destructor calls slot 3 with
 * 0x25. The parameter types are inferred from those calls; Super's implementations read none of
 * them. The parameter of OnCommand is inferred from Super's override, which marks the command as
 * received; the base implementation is empty. Update's name is inferred: Super's implementation
 * runs its per-state update with the float. */
class Behavior {
  public:
    /* Stores the shared pointer, the name and the id at 0x4, 0xC and 0x10 and clears the weak
     * pointer at 0x14. Super passes its own name, "Super", and 0x22, the index of its record in
     * the table of pointers to behaviour records at 0x80521CC8 (USA, GUPE8P). */
    Behavior(const boost::shared_ptr<PlayerBase> &player, const char *name, Type::Id id)
        : m_player(player), m_name(name), m_id(id), m_self() {}
    virtual ~Behavior() {}
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args) = 0;
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args) = 0;
    virtual void Finalize(Type::Id nextId) = 0;
    virtual void OnCommand(CharCommand *) {}
    virtual void Update(float dt) = 0;
    virtual void PrintDebug() {}

    /* Assigns the weak pointer at 0x14 (name inferred from the member's placeholder). Its callers
     * call the copy at 0x800AE5D8 (USA, GUPE8P), which follows the first of them,
     * Player::Shadow::ShadowBehavior::Create. */
    void SetSelf(const boost::weak_ptr<Behavior> &self) {
        m_self = self;
    }

    /* 0x04 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x0C */ const char *m_name;
    /* 0x10 */ Type::Id m_id;
    /* Player::Shadow::ShadowBehavior::Create points it at the behaviour itself: it assigns the
     * shared pointer that owns the new behaviour. */
    /* 0x14 */ boost::weak_ptr<Behavior> m_self;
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

/* Player::Behavior::Factory (class name from RTTI): the interface that creates a player's
 * behaviours. Its vtable (0x80521D78 in USA, GUPE8P) has the destructor and one pure slot;
 * Create's name and its parameter's are inferred from Player::Shadow::ShadowBehavior's override,
 * which returns a new behaviour for a behaviour id. */
class Factory {
  public:
    virtual ~Factory() {}
    virtual boost::shared_ptr<Behavior> Create(Type::Id id) = 0;
};
CHECK_SIZEOF(Factory, 0x4);

} // namespace Behavior
} // namespace Player

#endif
