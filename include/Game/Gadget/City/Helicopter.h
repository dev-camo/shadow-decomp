#ifndef GAME_GADGET_CITY_HELICOPTER_H
#define GAME_GADGET_CITY_HELICOPTER_H

#include "Game/Gadget/Gadget.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;

/* The gadget parameters in the order of the descriptor's table (names from the table's strings).
 * The label callback names the three move parameters after "MoveType": the first label for
 * "Straight" (0), the second for "Circle" (1). */
struct HelicopterParams {
    /* 0x00 */ u32 moveType;     /* "MoveType" */
    /* 0x04 */ float moveParam0; /* "MoveLengthX" or "CircleRadius" */
    /* 0x08 */ float moveParam1; /* "MoveLengthY" or "MoveSpd (point/sec)" */
    /* 0x0C */ float moveParam2; /* "MoveLengthZ" or "InitPos (deg)" */
    /* 0x10 */ float moveSec;    /* "MoveSec"; labelled "Not Used" for "Circle" */
    /* 0x14 */ float pauseSec;   /* "PauseSec"; labelled "Not Used" for "Circle" */
};
CHECK_SIZEOF(HelicopterParams, 0x18);

/* Helicopter (class name from RTTI; the gadget's descriptor has the same name): the model
 * HELICOPTER.BIN, moved by its parameters, with two bars below it that the character of g_player1Id
 * can hang on (the bars and the hanging are inferred from the collision objects and the
 * Player::TouchHangCommand it sends). Behaviour inferred from the code:
 * - "Straight" moves it from the owner's position along the "MoveLength" vector on a half cosine
 *   over "MoveSec" seconds. When the timer reaches "MoveSec" (or at once when IsNearZero reports
 *   "MoveSec" as 0) it starts the pause where the last sampled position left it, without placing it
 *   at the end of the vector; once more than "PauseSec" seconds have passed it moves back the same
 *   way, and so on (MoveStraight). "Circle" turns it about the owner's position by "MoveSpd"
 *   divided by "CircleRadius" radians a second at the distance "CircleRadius" for a positive
 *   radius, unless the offset from the owner is shorter than 0.000001 (Vector3::Normalize then
 *   normalises it to the zero vector and the gadget stays at the owner's position); a negative
 *   radius puts it on the opposite side of the owner's position each update, and a zero radius is
 *   used as a divisor without a test. ReadOwner places it "CircleRadius" from the owner's position
 *   at the angle "InitPos" (MoveCircle, ReadOwner).
 * - Each update turns its yaw towards its horizontal movement and leans it forward with the speed
 *   (UpdateTilt).
 * - When a hit of one of the two bars' collision objects is the character of g_player1Id, it sends
 *   that character a TouchHangCommand with the nearest point of the bar (OnCollision). A
 *   RideCommand received after that makes the command's own weak rider the rider, without checking
 *   that it is the character the bar hit; while FLAG_RIDDEN is set, every update sends the rider a
 *   TouchHangCommand again. A LeaveCommand, or a rider that no longer exists, ends the ride
 *   (ReleaseRider). ReadOwner clears FLAG_RIDDEN without calling ReleaseRider, which stops these
 *   sends but keeps the rider and leaves the callbacks of the bars' collisions disabled.
 * - Attacks lower its health from 10 (OnDamage); once destroyed, the next update shows the break
 *   effect, ends the ride and finishes the gadget.
 * Method, member and constant names are inferred, and so are the parameters' pointer, reference and
 * const spellings unless a comment gives the evidence. */
class Helicopter : public Gadget {
  public:
    /* The values of HelicopterParams::moveType (names from the label strings). */
    enum MoveType { MOVE_STRAIGHT = 0, MOVE_CIRCLE = 1 };

    /* What a "Straight" movement does and which way it goes (names inferred from MoveStraight;
     * FootingRoll moves in the same way). */
    enum MovePhase { MOVE_PHASE_MOVING = 0, MOVE_PHASE_PAUSED = 1 };
    enum Direction { DIRECTION_FORWARD = 0, DIRECTION_BACK = 1 };

    /* The bits of m_flags (names inferred from where they are set and cleared). ReadOwner clears
     * all of them. */
    enum Flag {
        /* Set by OnDamage when the health runs out; nothing else clears it. */
        FLAG_DESTROYED = 0,
        /* Set by OnCollision after it sends a TouchHangCommand; cleared by a RideCommand and by
         * ReleaseRider. */
        FLAG_TOUCHED = 1,
        /* Set by a RideCommand received while FLAG_TOUCHED is set; cleared by ReleaseRider. */
        FLAG_RIDDEN = 2
    };

    /* Builds the character info (id 0x53) with its command handler (OnCommand), reads the owner
     * (ReadOwner), creates three Targets for the character info (one for weapons, two for the
     * homing attack; UpdateModelMatrix places them), loads the model and calls its CreateModel,
     * SetupMotion, EnableMotionLoop, EnableMotionYMove, RequestMotion and EnableCollisionSetting,
     * and, when the attack object that the model's CreateAttack(0) returns still exists, installs
     * OnDamage as that object's callback (SetDamageCallback with 1). Then it creates the two bars'
     * collision objects, wrapped in m_barCollisionA and m_barCollisionB with OnCollisionBarA and
     * OnCollisionBarB as their collision callbacks, places everything, hands a particle control to
     * the model's parts and starts SE_Z1059_HELLICOPTER1 at the position. */
    Helicopter(Task *parent, SetAdapter *owner);
    /* Stops the sound before the members are destroyed. */
    virtual ~Helicopter();
    /* When FLAG_DESTROYED is set: releases the particle control (when there is one), calls the
     * model's Hide and DisableAllCollisionSettings, starts the crash effect at the character info's
     * place (SetEffectCrash3D_R, with the resource that ResourceManager::GetData looks up for key 1
     * under the name of the model's entry 1000, which GadgetModelInfo::GetPartInfo finds and the
     * code reads without a test; the lookup result is null when the resource is absent and is not
     * tested; the pieces keep falling), shakes the camera (duration 0.7, amplitude 1.6, frequency
     * 8), ends the ride (ReleaseRider), stops the sound, plays SE_Z1060_HELLICOPTER2 at the
     * position, calls SetAdapter::DeactivateUntilOutOfRange with the owner and finishes the task.
     * Otherwise moves (MoveStraight or MoveCircle by the move type; other values do not move),
     * stores the movement divided by dt as the character info's velocity (the zero vector when
     * IsNearZero reports dt as 0) and tilts (UpdateTilt). Then, with FLAG_RIDDEN set, sends the
     * rider a TouchHangCommand while it still exists and ends the ride otherwise; places everything
     * and updates the model, m_barCollisionA, m_barCollisionB and the particle control (when there
     * is one). */
    virtual void UpdateBody(float dt);
    /* Rereads the owner and places everything, calls the model's UpdateMotion and DrawDebug and
     * queues a debug shape: for "Straight" a line from the position along the "MoveLength" vector,
     * for "Circle" a cylinder at the owner's position, turned by 90 degrees about x, with half
     * length 2.5 and radius "CircleRadius". */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root. */
    static void Create(SetAdapter *owner);
    /* Requests HELICOPTER.BIN. */
    static void Initialize();
    /* The descriptor's unload hook; does nothing. */
    static void Finalize();

    /* Copies the owner's position and its rotation (converted to radians) into the character info,
     * with the x and z angles set to 0, clears its velocity and copies the owner's parameters when
     * the owner's parameter size equals sizeof(HelicopterParams), 0x18 (SetAdapter::GetParams);
     * otherwise m_params keeps its previous values. For "Circle" it then moves the position by
     * (0, 0, -"CircleRadius") turned about y by "InitPos" degrees and, unless IsNearZero reports
     * the radius or the speed as 0, turns the yaw along the circle (the other way for a negative
     * speed). Last it clears the flags, starts moving forward from the beginning, and sets the
     * health to 10 and the turn speed to 0. */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the position, turned about y and x by the rotation, the first Target at
     * the position and the bar Targets at the bar centres. With FLAG_RIDDEN set it also moves the
     * hang position with the model (m_hangOffset) and points the hang angles from the position
     * towards it in the horizontal plane. */
    void UpdateModelMatrix();
    /* "Straight": adds dt to the timer. Moving (MOVE_PHASE_MOVING): while the timer is below
     * "MoveSec" and IsNearZero does not report "MoveSec" as 0, places the gadget at the owner's
     * position plus the "MoveLength" vector times 0.5 * (1 - cos(pi * timer / "MoveSec")), or times
     * 1 minus that while m_moveDirection is DIRECTION_BACK; otherwise zeroes the timer and pauses
     * (MOVE_PHASE_PAUSED) without moving the gadget, so it stays at the last sampled position, not
     * at the end of the vector. Paused: once the timer is above "PauseSec", zeroes it, flips
     * m_moveDirection and moves again. */
    void MoveStraight(float dt);
    /* "Circle": unless IsNearZero reports "MoveSpd" as 0, normalises the offset from the owner's
     * position, turns it about y by "MoveSpd" * dt / "CircleRadius" radians and multiplies it by
     * "CircleRadius". For a positive radius that keeps the gadget "CircleRadius" from the owner's
     * position, except when the offset is shorter than 0.000001: Vector3::Normalize then makes it
     * the zero vector (USA (GUPE8P) 0x8040CE90) and the gadget stays at the owner's position. A
     * negative radius puts it on the opposite side, and a zero radius is used as the divisor
     * without a test. */
    void MoveCircle(float dt);
    /* Unless the squared length of the character info's velocity is below 0.0001, takes its part
     * across the y axis. When that part is that short too, sets the x angle to 0. Otherwise, unless
     * IsNearZero reports the angle between the facing and that part as 0, raises the turn speed by
     * 10 degrees a second each second up to 15 degrees a second and turns the yaw towards the part
     * by at most the turn speed times dt; when it reports 0, sets the turn speed to 0. Then sets
     * the x angle to 16 degrees times the part's length divided by 60, clamped to 0 to 1. */
    void UpdateTilt(float dt);
    /* Sends rider a Player::TouchHangCommand with this gadget's character info, the hang position
     * and the hang angles; rider can jump off and shoot. The command is null when its allocation
     * fails; the send happens either way. rider is passed by value: the callers copy it into a
     * temporary. */
    void SendTouchHang(boost::shared_ptr<CharInfo> rider);
    /* The collision callbacks of m_barCollisionA and m_barCollisionB: OnCollision for bar A or bar
     * B. */
    void OnCollisionBarA(ColliDetectArgs &args);
    void OnCollisionBarB(ColliDetectArgs &args);
    /* Does nothing without a hit list. Otherwise takes the character info that
     * CharaColliManager::GetOwner finds for each hit; at the first one that still exists and is the
     * character info that PlayerManager::GetPlayer returns for g_player1Id (only when that one
     * still exists), sets the hang position to the point of the bar (in the gadget's current
     * placement) nearest the gadget's position, keeps it in the model's space (m_hangOffset), sends
     * that character a TouchHangCommand, sets FLAG_TOUCHED and stops. */
    void OnCollision(ColliDetectArgs &args, bool barA);
    /* The character info's command handler. A RideCommand, only while FLAG_TOUCHED is set: clears
     * it, makes the command's rider the rider, disables the callbacks of both bars' collisions and
     * sets FLAG_RIDDEN. A LeaveCommand: ReleaseRider. Marks every command as received. */
    void OnCommand(CharCommand &command);
    /* Clears FLAG_RIDDEN and FLAG_TOUCHED, enables the callbacks of both bars' collisions again,
     * but only after 1 second (DisableCollisionCallbacks with a time), and resets the rider. */
    void ReleaseRider();
    /* The damage callback. An attack that is not a jump and whose attack object still exists gets
     * ATTACK_RESULT_DAMAGED and, unless FLAG_DESTROYED is already set, takes its damage from the
     * health. When that is then below 0, or 0 as IsNearZero judges it, the result is
     * ATTACK_RESULT_DESTROYED, the attacker (GetAttacker), when there is one, gets
     * SCORE_CITY_HELICOPTER, and FLAG_DESTROYED is set. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ HelicopterParams m_params;
    /* 0x48 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x50 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x58 */ boost::shared_ptr<GadgetCharCollision> m_barCollisionA;
    /* 0x60 */ boost::shared_ptr<GadgetCharCollision> m_barCollisionB;
    /* 0x68 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x70 */ AudioLoopHandle m_sound;                /* SE_Z1059_HELLICOPTER1 */
    /* 0x8C */ boost::shared_ptr<Target> m_target;     /* at the position */
    /* 0x94 */ boost::shared_ptr<Target> m_barTargetA; /* at the centre of bar A */
    /* 0x9C */ boost::shared_ptr<Target> m_barTargetB; /* at the centre of bar B */
    /* 0xA4 */ BitSet32 m_flags;                       /* Flag bits */
    /* 0xA8 */ MovePhase m_movePhase;
    /* 0xAC */ Direction m_moveDirection;
    /* 0xB0 */ float m_moveTimer; /* "Straight": seconds in the current move or pause */
    /* 0xB4 */ float m_health;
    /* 0xB8 */ float m_turnSpeed; /* radians a second */
    /* 0xBC */ boost::weak_ptr<CharInfo> m_rider;
    /* 0xC4 */ Vector3 m_hangPosition;
    /* 0xD0 */ Angle3 m_hangAngles;
    /* 0xDC */ Vector3 m_hangOffset; /* the hang position in the model's space */
};
CHECK_SIZEOF_GC(Helicopter, 0xE8);
CHECK_SIZEOF_PS2(Helicopter, 0x110);

#endif
