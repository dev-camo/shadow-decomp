#ifndef GAME_PLAYERSTATUS_H
#define GAME_PLAYERSTATUS_H

#include "Game/UnkBitFlags_80014E04.h"

/* The numbers of the bits in the three sets of flags that Player::PlayerBase has. */
namespace Player {

/* The bits of PlayerBase::m_status: what the player is doing, and how the executer, the controller,
 * the motion and the collision have to treat it. The North American Xbox release has the name
 * PlayerStatus::Drive in a text that complains about a player who drives without a vehicle
 * (0xA3A90, in PlayerTargetBase's Update). The other names are inferred. */
namespace PlayerStatus {
enum Bit {
    Gravity = 0x0, /* the gravity accelerates the player */
    /* Idle on nearly level ground, without input and speed. The gravity is almost 0 then. */
    StandStill = 0x1,
    OnGround = 0x2,
    FastRun = 0x3, /* from 100 units a second on */
    Jump = 0x4,
    JumpDash = 0x5,
    HomingAttack = 0x6,
    Sliding = 0x7,
    Grind = 0x8,
    SpinDash = 0x9,
    ElectricCircuit = 0xA,
    Hang = 0xB,     /* on an edge, a line or an object */
    LineHang = 0xC, /* set beside Hang */
    WallRun = 0xD,
    WallHang = 0xE,
    Stream = 0xF,
    Drive = 0x10, /* from the jump into a vehicle on */
    Damage = 0x11,
    Dead = 0x12,
    FallDead = 0x13, /* set before the DeadCommand of a fall into the abyss */
    ChaosControl = 0x14,
    Slow = 0x15, /* time runs slowly for everybody else */
    ChaosBlast = 0x16,
    Invincible = 0x17,        /* while m_invincibleCount is above 0 */
    InvincibleForTime = 0x18, /* after damage, while m_invincibleTime is above 0 */
    UseWeapon = 0x19,
    Brake = 0x1A,
    HasInput = 0x1B, /* an AccelerateInputCommand came in this frame */
    Attack = 0x1C,   /* the collision of an attack exists */
    AirAttack = 0x1D,
    HoldObject = 0x1E,
    HasWeapon = 0x1F,
    Barrier = 0x20,
    HeatBarrier = 0x21, /* explosions do no damage */
    HeroAwake = 0x22,   /* the hero gauge was full: Chaos Control is possible */
    DarkAwake = 0x23,   /* the dark gauge was full: Chaos Blast is possible */
    Super = 0x24,
    SuperFlight = 0x25, /* set beside Super in stage 710, where Super Shadow flies all the time */
    Electric = 0x26,
    Hidden = 0x27,
    InVehicle = 0x28, /* sits in it; see Drive */
    ExternalControl = 0x29,
    /* Set while m_ignoreInputCount is above 0. The next three each stand for one reason. */
    IgnoreInput = 0x2A,
    IgnoreInputForTime = 0x2B,
    IgnoreInputInArea = 0x2C, /* see PlayerTouch::NoInput */
    IgnoreInputUntilFall = 0x2D,
    /* Set while m_ignoreAccelCount is above 0. The next two each stand for one reason. */
    IgnoreAccel = 0x2E,
    IgnoreAccelForTime = 0x2F,
    IgnoreAccelUntilFall = 0x30,
    IgnoreSearchPath = 0x31, /* the controller looks for no loop and no rail */
    /* The same after a grind, until no path is near any more. */
    IgnoreSearchPathUntilLeft = 0x32,
    WeaponLocked = 0x33,     /* the weapon belongs to the character and cannot be dropped */
    NoChaosPower = 0x34,     /* Chaos Control and Chaos Blast do not start */
    BehaviorAttack = 0x35,   /* the behaviour starts and ends the attack, not the motion */
    KeepGroundNormal = 0x36, /* the behaviour sets the ground's normal, not the collision */
    OwnMoveRecord = 0x37,    /* the behaviour sets what to move along with (SetMoveRecord) */
    KeepRotation = 0x38,     /* the executer does not turn the player upright */
    KeepUpVector = 0x39,     /* the behaviour sets the up vector, not the executer */
    InputWithoutCamera = 0x3A,
    HighSpeed = 0x3B, /* above 150 units a second with ParallelMove clear */
    ParallelMove = 0x3C,
    PickupFinished = 0x3D, /* the motion of picking up the object that the player holds is over */
    UpFollowsGround = 0x3E,
    UnlimitedBullet = 0x3F,    /* while m_unlimitedBulletCount is above 0 */
    AimWithBody = 0x40,        /* the aim turns with the whole body, not only about the y axis */
    SearchWeaponTarget = 0x41, /* look for targets in the weapon's range */
    AimToSide = 0x42, /* the stick turns the aim to the side (PlayerTargetBase::GetSideAngle) */
    NoCollision = 0x43,
    NoTarget = 0x44, /* nobody can aim at the player */
    KeepTargetPosition = 0x45,
    /* The motion task sets both when the character's model and motions are loaded. Idle waits for
     * the second, the wait task in PlayerWatch.cpp for both. What sets them apart is not known. */
    Loaded1 = 0x46,
    Loaded2 = 0x47
};
} // namespace PlayerStatus

/* The type of PlayerBase::m_status. */
typedef UnkBitFlagArray<96> PlayerStatusFlags;

/* The bits of PlayerBase::m_abilities: what the player can do now. The behaviours set and reset
 * them when they start and end (names inferred). */
namespace PlayerAbility {
enum Bit {
    StickToGround = 0x0, /* gravity and input follow the ground's normal: loops, steep slopes */
    Jump = 0x1,
    HomingAttack = 0x2,
    LightDash = 0x3,
    Sliding = 0x4,
    SpinDash = 0x5,
    Attack = 0x6,
    UseWeapon = 0x7,
    UseVehicleWeapon = 0x8, /* in place of UseWeapon in a vehicle that has its own weapon */
    WaitTalking = 0x9       /* the player talks after some time without input */
};
} // namespace PlayerAbility

/* The bits of PlayerBase::m_touchFlags: what the ground or the area that the player touches does to
 * the player. The collision sets them, the behaviours and the controller read them. The names of
 * the ChaosControl bits, LaunchContinue and NoInput are labels of the SETCOLLISION gadget
 * (Game/SetCollision.cpp), which makes such areas; the others are inferred. */
namespace PlayerTouch {
enum Bit {
    Loop = 0x0,
    Damage = 0x1,
    Dead = 0x2,
    FallDead = 0x3, /* below the player */
    NoCliffCheck = 0x4,
    ChaosControlCancelOff = 0x5,
    ChaosControlCancelOn = 0x6,
    ChaosControlStop = 0x7,
    LaunchContinue = 0x8,
    NoInput = 0x9
};
} // namespace PlayerTouch

} // namespace Player

#endif
