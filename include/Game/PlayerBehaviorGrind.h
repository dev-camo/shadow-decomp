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

/* Player::Behavior::InitializeArgsGrind (class name from RTTI): the arguments for Grind, 0x10
 * bytes. GrindCommand builds them. The constructor (0x8009C498 in USA (GUPE8P)) and the destructor
 * (0x8009C428) are defined in the class: their only copies are in the file of that command. */
class InitializeArgsGrind : public InitializeArgs {
  public:
    InitializeArgsGrind(const Path &path) : InitializeArgs(Type::Grind), m_path(path) {}
    virtual ~InitializeArgsGrind() {}

    /* 0x08 */ Path m_path; /* of the rail */
};
CHECK_SIZEOF(InitializeArgsGrind, 0x10);
CHECK_OFFSETOF(InitializeArgsGrind, m_path, 0x08);

/* Player::Behavior::Grind (class name from RTTI): the player grinds along a rail, 0x70 bytes.
 * m_mode, m_flags, m_speed, m_jumpPos and m_pathUp have their names from the debug display of the
 * E3 2005 prototype (G9SJ8P, 0x8009C0A4), which labels them "Mode", "Flag", "Speed", "JumpPos" and
 * "PathUp"; the other names are inferred. */
class Grind : public Behavior {
  public:
    enum Mode {
        MODE_START = 0, /* starts the grinding motion again; the modes after MODE_GRIND end here */
        MODE_GRIND,
        MODE_FLIP,        /* turns around with a jump */
        MODE_SWITCH_RAIL, /* leaps to another rail */
        MODE_THROW,       /* throws the object that the player holds */
        MODE_ATTACK       /* strikes with a stick */
    };
    enum Flag {
        FLAG_FORWARD = 0, /* the player faces along the rail, otherwise it slides backwards */
        FLAG_FLIPPING,    /* the motion is in the middle of the flip (event 0xD003) */
        FLAG_JUMP,        /* these four: the command has come in (see OnCommand) */
        FLAG_ACTION,
        FLAG_THROW,
        FLAG_ATTACK,
        FLAG_BLOW_ENDED,     /* event 0x5000 with the value 1 */
        FLAG_RELEASE_OBJECT, /* event 0x5000 with the value 3 */
        FLAG_WITH_WEAPON     /* the player had a weapon when the attack began */
    };

    Grind(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Grind();

    /* args: InitializeArgsGrind. True when the player is above the rail, or was so one update
     * before, does not move up from it, and is at most s_enterRadius away. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* args: InitializeArgsGrind. Directs the player's speed along the rail, plays STATE_GRIND
     * (blend 10.0f, motion parameter 1.0f), lets the head turn to the target (SetLookAtTarget) and
     * starts the grind effect (Effect::StartGrind). The player has the abilities Jump, Attack and
     * UseWeapon. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Also sets the status bit IgnoreSearchPathUntilLeft and turns the player upright. */
    virtual void Finalize(Type::Id nextId);
    /* - SetPositionCommand (2) and LaunchCommand (0x121): are marked as received, so that they have
     *   no effect.
     * - SetAngleCommand (3): turns the player, and the direction of travel with it
     *   (Path::AlignToPlayer).
     * - ClrVelocityCommand (4) and SetVelocityCommand (5): set m_speed, the first one to 0 and the
     *   second one to the length of its velocity.
     * - StartAttackCommand (0x102), StartJumpCommand (0x104), StartActionCommand (0x106) and
     *   ThrowCommand (0x11E): set their flag for Update. StartActionCommand does not while the
     *   player holds an object. */
    virtual void OnCommand(CharCommand *command);
    /* Moves the player along the rail and runs the mode. Requests Fall at the end of the rail.
     *
     * In MODE_GRIND a rail that hurts (Path::KIND_GRIND_DAMAGE) sends the player a DamageCommand,
     * and the flags of the commands have these effects:
     * - FLAG_JUMP: switches the rail (TrySwitchRail), or requests Jump along the rail's up vector
     *   if that is not possible.
     * - FLAG_ACTION: switches the rail, or turns the player around (FLAG_FORWARD) and makes it 50
     *   units a second faster.
     * - FLAG_ATTACK: starts MODE_ATTACK when the player's weapon is a stick (Weapon::Type::Stick).
     *   Another StartAttackCommand during a blow lets the motion go on after it.
     * - FLAG_THROW: starts MODE_THROW.
     *
     * The grind effect can be heard in MODE_GRIND and MODE_ATTACK (Effect::SetGrindPlaying). */
    virtual void Update(float dt);
    virtual void PrintDebug();

    /* Sets the flags for the events 0xD003 and 0x5000 of the motion (see Flag). */
    void OnMotionEvent(MotionEventArgs &args);

    /* For the descriptor (see BehaviorDesc). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* With input to the right or to the left (GetRelativeDirection), looks for a rail on that side
     * and returns it, otherwise an empty path. When side is not null, the side is stored there,
     * even if there is no rail. */
    Path FindSwitchRail(RelativeDirection *side);
    /* Puts the player on the rail, m_jumpPos away from it, and turns it smoothly to the rail's
     * directions; in MODE_FLIP it keeps its directions. */
    void UpdateTransform(float dt);
    /* MODE_SWITCH_RAIL: moves the player to the new rail in an arc, within 0.47 seconds. */
    void UpdateRailSwitch(float dt);
    /* Changes m_speed in MODE_GRIND. A weapon that has fired slows the player down
     * (WeaponBase::GetShootBrake). The rest happens only without the status bit IgnoreAccel:
     * - Uphill the player loses up to 100 units a second per second, downhill it gains up to 40.
     * - Above 360 units a second it loses 100 per second.
     * - It is never slower than 10 units a second. */
    void UpdateSpeed(float dt);
    /* Starts the leap to the rail that FindSwitchRail finds: plays STATE_RAIL_SWITCH (blend 2.0f)
     * with the motion parameter 1.0f to the right and -1.0f to the left. Returns false when there
     * is no rail. */
    bool TrySwitchRail();

  public:
    /* 0x1C */ Vector3 m_jumpPos; /* how far the motion has moved the player from the rail */
    /* 0x28 */ Vector3 m_pathUp;
    /* 0x34 */ Vector3 m_forward;
    /* 0x40 */ Vector3 m_switchTargetPos;
    /* 0x4C */ Vector3 m_switchStartPos;
    /* 0x58 */ Path m_rail;
    /* 0x60 */ float m_switchTimer;         /* seconds since the leap to the new rail began */
    /* 0x64 */ float m_speed;               /* units a second */
    /* 0x68 */ UnkBitFlagWord<u32> m_flags; /* Flag */
    /* 0x6C */ int m_mode;                  /* Mode */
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
