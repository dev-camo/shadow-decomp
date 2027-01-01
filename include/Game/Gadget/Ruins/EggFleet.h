#ifndef GAME_GADGET_RUINS_EGGFLEET_H
#define GAME_GADGET_RUINS_EGGFLEET_H

#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Common/ScoreData.h"
#include "Game/Set/SetAdapterState.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Math/Geometry.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "boost/shared_ptr.hpp"
#include <vector>
#include "layout_check.h"

class CharInfo;
class ColliDetectArgs;
class FleetHolder;
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA
class EggCannon;
class GadgetModelInfo;
class SetAdapter;
namespace GadgetParticle {
class GadgetParticleCtrl;
}
class Target;
/* One of the two fleet configurations (s_eggFleetConfigs, one per kind; names inferred). The static
 * initialiser copies them from s_battleFleetConfig and s_motherShipConfig. */
struct EggFleetConfig {
    /* 0x00 */ const float *m_health; /* starting health of the fleet */
    /* Taken from the fleet's z for the place of the lock-on target and of the destruction's
     * sound. */
    /* 0x04 */ float m_targetOffsetZ;
    /* 0x08 */ u32 m_cannonCount;
    /* 0x0C */ const int *m_baseFrames; /* frame id of each cannon in the fleet's model */
    /* The number of the emitter that starts when the cannon is destroyed. */
    /* 0x10 */ const int *m_cannonEmitters;
    /* 0x14 */ bool m_playsEmitter; /* the constructor starts m_emitter (only the battle fleet) */
    /* 0x18 */ int m_emitter;
    /* 0x1C */ ScoreId m_scoreId;    /* passed to AddScore when the fleet is destroyed */
    /* 0x20 */ u16 m_soundId;        /* the fleet's sound, started when it activates */
    /* 0x22 */ u16 m_fireSoundId;    /* played when a cannon fires */
    /* 0x24 */ u16 m_destroySoundId; /* played when the fleet is destroyed */

    /* The mission target's place in the model's space. That this member is the reference is
     * inferred: the PS2 release (SLUS-21261) copies the records into s_eggFleetConfigs in one block
     * (0x008655B0), as its compiler does for a record with a const or reference member. */
    /* 0x28 */ const Vector3 &m_missionTargetOffset;
    /* Far distance of the mission target (GiMissionTarget::SetFarDistance): 1000 plus
     * |m_missionTargetOffset.z|. */
    /* 0x2C */ float m_missionTargetFarDistance;
    /* 0x30 */ GiMissionTarget::Orientation m_missionTargetOrientation;
};
CHECK_SIZEOF_GC(EggFleetConfig, 0x34);

/* The cannon's shell (class name from the task name "EggCannonBullet" in the file's .sdata). It
 * flies from the barrel towards the target position (behaviour inferred). */
class EggCannonBullet : public Task {
  public:
    enum State { STATE_HOMING, STATE_STRAIGHT, STATE_HIT };

    EggCannonBullet(Task *parent, const Vector3 &start, const Vector3 &direction,
                    const Vector3 &target);
    virtual ~EggCannonBullet();
    /* STATE_HOMING turns the shell towards the target position by up to 150 degrees a second until
     * it is within s_bulletHomingRange of it on the ground plane (STATE_STRAIGHT). Both move it by
     * its direction times s_bulletSpeed a second. They enter STATE_HIT when the distance flown
     * exceeds s_bulletMaxDistance, or on a hit that is neither the shell's own collision object nor
     * a collision with any bit of 0x40018 in its flags. STATE_HIT, on the next update, removes the
     * collision, makes an explosion (CreateCommonBomb) and finishes the task (behaviour
     * inferred). */
    virtual void Update(float dt);

    /* Collision callback of the shell's model: enters STATE_HIT. */
    void OnCollision(ColliDetectArgs &args);
    /* The damage callback of the shell's collision: the result is ATTACK_RESULT_DESTROYED, and the
     * shell is marked as hit. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Places the model at the character info's position and rotation, and passes only the position
     * to the lock-on target (Target::SetPosition). */
    void UpdateModelMatrix();

    static const char *s_name;

    /* 0x28 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x30 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x38 */ boost::shared_ptr<Target> m_target;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x48 */ State m_state;
    /* 0x4C */ Vector3 m_targetPosition;
    /* 0x58 */ Vector3 m_direction;
    /* 0x64 */ float m_distance; /* distance flown; the shell explodes past s_bulletMaxDistance */
    /* 0x68 */ float m_spin;     /* roll angle, turning 720 degrees a second */
};
CHECK_SIZEOF_GC(EggCannonBullet, 0x70);
CHECK_SIZEOF_PS2(EggCannonBullet, 0x80);

/* Class name from RTTI (derived from SetAdapterState): what the owner keeps of the fleet between
 * placements. EggFleet's constructor creates it when the owner has none (0x28 bytes). Member names
 * are inferred. */
class EggFleetData : public SetAdapterState {
  public:
    /* 0x04 */ float m_health;
    /* 0x08 */ float m_cannonHealth[8];
};
CHECK_SIZEOF(EggFleetData, 0x28);

/* Class name from the original smart-pointer RTTI; the other names are inferred. A battle fleet or
 * a mother ship with its cannons. */
class EggFleet {
  public:
    enum State {
        STATE_WAIT,   /* until a player comes in range */
        STATE_ACTIVE, /* moves forward and fires */
        STATE_DESTROYED
    };

    enum Flag {
        FLAG_ACTIVATE,  /* the next update enters STATE_ACTIVE */
        FLAG_DESTROYED, /* the health is used up; the next update destroys the fleet */
        /* The model was replaced: the next update makes a particle control for it. */
        FLAG_RESTART_PARTICLES,
        FLAG_BLINK,    /* the models blink after a hit until m_blinkTime is over */
        FLAG_BLINK_END /* set by the update that ends the blinking; the cannons show again */
    };

    EggFleet(FleetHolder *holder, SetAdapter *owner);
    ~EggFleet();
    /* Rereads the owner's placement, moves the model and targets there, updates the model and every
     * cannon, and draws the debug view. */
    void ResetFromOwner();
    /* Debug view of the placement: a cylinder of the holder's RANGE_R and RANGE_HEIGHT around the
     * owner's position and a line of MOVE_LENGHT along the owner's rotation. */
    void DrawDebug();
    /* Destroys the cannon with the given index and removes it. */
    void RemoveCannon(u32 index);
    /* Replaces the fleet by its destruction. The battle fleet's model becomes model 5 with its
     * motion, and FLAG_RESTART_PARTICLES is set; the mother ship is hidden and a new particle
     * control plays emitter 9. Both lose their collision and the lock-on target. */
    void ShowDestruction();
    /* Puts the model and both targets where the character info's position and rotation say: the
     * lock-on target at the position less m_targetOffsetZ on the z axis, the mission target at
     * m_missionTargetOffset in the model's space. It also stores the lock-on target's position in
     * m_sound. That changes only this handle: the running sound was started without a position
     * (see AudioLoopHandle::SetPosition). */
    void UpdateModelMatrix();
    /* Whether the nearest player is within the holder's RANGE_R on the ground plane and at most
     * RANGE_HEIGHT above the fleet. */
    bool IsPlayerInRange();
    /* Takes damage from the attacker's hit: unless FLAG_DESTROYED is set or the fleet is in
     * STATE_DESTROYED, lowers the owner's stored health; below 0.0001 it sets FLAG_DESTROYED,
     * clears FLAG_BLINK and passes the configuration's m_scoreId to AddScore for the attacker,
     * otherwise it sets FLAG_BLINK and m_blinkTime to 0.5. The North American Xbox release prints
     * the function's name with both numbers, and passes attacker by value (0x1C26F0). */
    void DamageCallback(float damage, boost::shared_ptr<CharInfo> attacker);
    /* The damage callback of the fleet's collision: applies the hit's damage. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Reads the owner's position and rotation into the character info and resets the state. */
    void ReadOwner(SetAdapter *owner);
    /* STATE_WAIT waits for the player to come in range and then starts the sound; STATE_ACTIVE
     * moves the fleet forward by the holder's MOVE_SPEED up to MOVE_LENGHT and makes a random
     * cannon fire every FIRE_TIMING seconds; STATE_DESTROYED waits for the battle fleet's motion to
     * end and then finishes the holder. Then it updates the model, the blinking and every
     * cannon. */
    void Update(float dt);
    /* Destroys the fleet: stops its sound, plays the destruction sound at the fleet, destroys every
     * cannon, shakes the camera and the pads, deactivates the owner (which keeps its state), counts
     * one success for the Dark mission, drops the mission target and enters STATE_DESTROYED. */
    void Destroy();
    /* Adds a cannon's index to m_destroyedCannons; the next update removes the cannon. */
    void AddDestroyedCannon(u32 index);
    bool IsCannonDestroyed(u32 index);

    /* 0x00 */ const EggFleetConfig *m_config;
    /* 0x04 */ FleetHolder *m_holder;
    /* 0x08 */ SetAdapter *m_owner;
    /* 0x0C */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x14 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x1C */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x24 */ boost::shared_ptr<Target> m_target;
    /* 0x2C */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x34 */ State m_state;
    /* 0x38 */ BitSet32 m_flags;      /* numbered by Flag */
    /* 0x3C */ float m_movedDistance; /* up to the holder's moveLength */
    /* 0x40 */ float m_fireTimer;     /* time until the next shot */
    /* 0x44 */ float m_blinkTime;
    /* 0x48 */ std::vector<boost::shared_ptr<EggCannon> > m_cannons;
    /* The indices of the cannons destroyed since the last update. The game's code shows only that
     * they are four-byte values in the shared vector (see <vector>); that they are unsigned is
     * inferred. */
    /* 0x54 */ std::vector<u32> m_destroyedCannons;
    /* 0x60 */ AudioLoopHandle m_sound;
};
CHECK_SIZEOF_GC(EggFleet, 0x7C);
CHECK_SIZEOF_PS2(EggFleet, 0x90);

/* Class name from the original smart-pointer RTTI; the other names are inferred. One gun of the
 * fleet: a base that turns about its vertical axis and a barrel that pitches, each with its own
 * character info and model. EggFleet's constructor creates them (0x800CF2D0, USA). */
class EggCannon {
  public:
    enum Flag { FLAG_FIRE /* the next update fires a shell */ };

    EggCannon(u32 index, EggFleet *fleet);
    ~EggCannon();
    /* Places the base at its frame of the fleet's model (the frame id is the cannon's entry in the
     * fleet configuration's m_baseFrames). */
    void AttachBase();
    /* Turns the base matrix by m_yaw and moves the base's character info and model with it. */
    void UpdateBaseModelMatrix();
    /* Places the barrel at frame 0xFDF60 of part 2 of the base's model. */
    void AttachBarrel();
    /* Pitches the barrel matrix by m_pitch, moves the barrel's character info and model with it
     * and puts the lock-on target at the barrel. */
    void UpdateBarrelModelMatrix();
    /* Destroys the cannon: starts the crash effects of the base and the barrel. Unless the whole
     * fleet is destroyed (its FLAG_DESTROYED), it also starts the cannon's emitter in the fleet's
     * particle control and lets the pads vibrate. */
    void Destroy();
    /* The damage callback of the base's and the barrel's collision: lowers the cannon's stored
     * health; at below 0.0001 a cannon not yet in the fleet's destroyed list deals 12.0 damage to
     * the fleet from the attacker and is added to the list. The North American Xbox release prints
     * the function's name with the damage and the health (0x1C4AA0). */
    void DamageCallback(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Turns the base towards the player: m_yaw becomes the signed angle between the base's forward
     * axis and the player's direction on the base's ground plane. The time step is not used. */
    void AimBase(float dt, boost::shared_ptr<CharInfo> player);
    /* Tilts the barrel towards the player: m_pitch becomes the angle between the barrel's up axis
     * and the player's direction in the barrel's vertical plane, limited to 0..60 degrees. The time
     * step is not used. */
    void AimBarrel(float dt, boost::shared_ptr<CharInfo> player);
    /* Places both models and updates their motions and debug views, without aiming. */
    void UpdateModels();
    /* Aims the base and the barrel at the nearest player, updates the models, blinks with the fleet
     * and fires a shell when FLAG_FIRE is set (the fleet sets it on the cannon it picks). */
    void Update(float dt);
    /* Has the next update fire a shell.
     * Matching workaround: this inline member stands for an unknown original one (name inferred).
     * EggFleet::Update calls the smart pointer's operator-> out of line for it (USA (GUPE8P)
     * 0x800CD244), which it does not do when it sets the flag itself. Revisit when a copy of the
     * original function is found. */
    void Fire() {
        m_flags.Set(FLAG_FIRE);
    }

    /* 0x00 */ u32 m_index;
    /* 0x04 */ EggFleet *m_fleet;
    /* 0x08 */ BitSet32 m_flags; /* numbered by Flag */
    /* 0x0C */ boost::shared_ptr<GadgetCharInfo> m_baseInfo;
    /* 0x14 */ boost::shared_ptr<GadgetCharInfo> m_barrelInfo;
    /* 0x1C */ boost::shared_ptr<GadgetModelInfo> m_baseModel;
    /* 0x24 */ boost::shared_ptr<GadgetModelInfo> m_barrelModel;
    /* 0x2C */ boost::shared_ptr<Target> m_target;
    /* 0x34 */ float m_yaw;
    /* 0x38 */ float m_pitch;
    /* 0x3C */ Matrix34 m_baseMatrix;
    /* 0x6C */ Matrix34 m_barrelMatrix;
};
CHECK_SIZEOF_GC(EggCannon, 0x9C);
CHECK_SIZEOF_PS2(EggCannon, 0xC0);

#endif
