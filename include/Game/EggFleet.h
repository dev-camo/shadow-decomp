#ifndef GAME_EGGFLEET_H
#define GAME_EGGFLEET_H

#include "Game/GadgetCharInfo.h"
#include "Game/ScoreData.h"
#include "Game/SetAdapterState.h"
#include "Game/Task.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/AudioLoopHandle.h"
#include "Game/fn_8040_vector_types.h"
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
class GiMissionTarget;
/* One of the two fleet configurations (lbl_80522CC8, one per FleetHolder kind, 0x34 bytes each).
 * The static initialiser copies them from s_battleFleetConfig and s_motherShipConfig. */
struct UnkFleetConfig_80522CC8 {
    /* 0x00 */ const float *m_health; /* starting health of the fleet (name inferred) */
    /* 0x04 */ float field_0x4;   /* subtracted from z for the lock-on target and sound position */
    /* 0x08 */ u32 m_cannonCount; /* name inferred */
    /* 0x0C */ const int *m_baseFrames; /* frame id of each cannon in the fleet's model */
    /* The number of the emitter that starts when the cannon is destroyed (name inferred). */
    /* 0x10 */ const int *m_cannonEmitters;
    /* 0x14 */ u8 field_0x14;     /* 1 for the battle fleet, 0 for the mother ship */
    /* 0x18 */ int field_0x18;    /* 5 for the battle fleet, -2 for the mother ship */
    /* 0x1C */ ScoreId m_scoreId; /* passed to AddScore when the fleet is destroyed (inferred) */
    /* 0x20 */ u16 m_soundId;     /* the fleet's sound, started when it activates (name inferred) */
    /* 0x22 */ u16 m_fireSoundId; /* played when a cannon fires (name inferred) */
    /* 0x24 */ u16 m_destroySoundId;      /* played when the fleet is destroyed (name inferred) */
    /* 0x28 */ const Vector3 *field_0x28; /* mission target offset in the model's space */
    /* Far distance of the mission target (GiMissionTarget::SetFarDistance):
     * 1000 plus |field_0x28->z|. */
    /* 0x2C */ float m_targetFarDistance;
    /* 0x30 */ int m_targetUpsideDown; /* passed to GiMissionTarget::Create */
};
CHECK_SIZEOF(UnkFleetConfig_80522CC8, 0x34);

/* The cannon's shell (class name from the task name "EggCannonBullet" in the file's .sdata). It
 * flies from the barrel towards the target position (behaviour inferred). */
class EggCannonBullet : public Task {
  public:
    EggCannonBullet(Task *parent, const Vector3 &start, const Vector3 &direction,
                    const Vector3 &target);
    virtual ~EggCannonBullet();
    /* State 0 turns the shell towards the target position by up to 150 degrees a second until it
     * is within s_bulletHomingRange of it on the ground plane (state 1: straight on). Both move it
     * by its direction times s_bulletSpeed a second. They enter state 2 when the distance flown
     * exceeds s_bulletMaxDistance, or on a hit that is neither the shell's own probe nor a
     * collision with any bit of 0x40018 in its flags. State 2, on the next update, removes the
     * collision, makes an explosion (fn_801DD0BC) and finishes the task (behaviour inferred). */
    virtual void Update(float dt);

    /* Collision callback of the shell's model: marks it hit (state 2). */
    void OnCollision(ColliDetectArgs &args);
    /* The damage callback of the shell's collision: the result is ATTACK_RESULT_DESTROYED, and the
     * shell is marked as hit. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Places the model at the character info's position and rotation, and passes only the
     * position to the lock-on target (fn_800CCE38). */
    void UpdateModelMatrix();

    static const char *s_name;

    /* 0x28 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x30 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x38 */ boost::shared_ptr<Target> m_target;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x48 */ s32 m_state; /* 2 once the shell has hit something */
    /* 0x4C */ Vector3 m_targetPosition;
    /* 0x58 */ Vector3 m_direction;
    /* 0x64 */ float m_distance; /* distance flown; the shell explodes past s_bulletMaxDistance */
    /* 0x68 */ float m_spin;     /* roll angle, turning 720 degrees a second */
    /* 0x6C */ u32 field_0x6C;
};
CHECK_SIZEOF(EggCannonBullet, 0x70);

/* Class name from RTTI (derived from SetAdapterState): what the owner keeps of the fleet between
 * placements. EggFleet's constructor creates it when the owner has none (0x28 bytes). Member names
 * are inferred. */
class EggFleetData : public SetAdapterState {
  public:
    /* 0x04 */ float m_health;
    /* 0x08 */ float m_cannonHealth[8];
};
CHECK_SIZEOF(EggFleetData, 0x28);

/* Class name from the original smart-pointer RTTI; member names are unknown. */
class EggFleet {
  public:
    EggFleet(FleetHolder *holder, SetAdapter *owner);
    ~EggFleet();
    /* Rereads the owner's placement, moves the model and targets there, updates the model and
     * every cannon, and draws the debug view (behaviour inferred). */
    void fn_800CCEB4();
    /* Debug view of the placement (behaviour inferred): a cylinder of the holder's RANGE_R and
     * RANGE_HEIGHT around the owner's position and a line of MOVE_LENGHT along the owner's
     * rotation. */
    void fn_800CC130();
    /* Removes the cannon with the given index, running its destruction (fn_800CE6BC) first. */
    void fn_800CC260(u32 index);
    /* Sets the fleet up for its FleetHolder kind: the battle fleet (kind 0) drops its particle
     * control and runs fn_800CCCF8; the mother ship gets a new one for its model and drops
     * field_0x24. Both play the kind's motion on the model. */
    void fn_800CC4C4();
    /* Moves the model, the lock-on target, the mission target and the sound to the character
     * info's position and rotation. */
    void fn_800CCCF8();
    /* Whether the nearest player is within the holder's RANGE_R on the ground plane and at most
     * RANGE_HEIGHT above the fleet. */
    bool fn_800CCBBC();
    /* Takes damage from the attacker's hit: unless the fleet is already destroyed (flag 1) or in
     * state 2, lowers the owner's stored health; below 0.0001 it sets flag 1, clears flag 3 and
     * passes the configuration's m_scoreId to AddScore for the attacker, otherwise it sets flag 3
     * and field_0x44 to 0.5. The North American Xbox release prints the function's name with both
     * numbers (0x1C26F0). */
    void DamageCallback(float damage, const boost::shared_ptr<CharInfo> &attacker);
    /* The damage callback of the fleet's collision: applies the hit's damage. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Reads the owner's position and rotation into the character info and resets the state. */
    void fn_800CCE5C(SetAdapter *owner);
    /* The fleet's update for state field_0x34 (behaviour inferred): 0 waits for the player to come
     * in range and then starts the sound; 1 moves the fleet forward by the holder's MOVE_SPEED up
     * to MOVE_LENGTH and makes a random cannon fire every FIRE_TIMING seconds; 2 waits for the
     * battle fleet's motion to end and then marks the holder finished. Then it updates the model,
     * the hit flash (flags 3 and 4) and every cannon. */
    void fn_800CCF30(float dt);
    /* Destroys the fleet (behaviour inferred): stops its sound, plays the destruction sound at
     * the fleet, destroys every cannon, shakes the camera and the pad, marks the owner, reports
     * to the mission, drops the mission target and sets state 2. */
    void fn_800CC814();
    /* Records an index in field_0x54. */
    void fn_800CC330(u32 index);
    /* Whether field_0x54 holds the index. */
    bool fn_800CC39C(u32 index);

    /* 0x00 */ UnkFleetConfig_80522CC8 *field_0x0;
    /* 0x04 */ FleetHolder *field_0x4;
    /* 0x08 */ SetAdapter *field_0x8;
    /* 0x0C */ boost::shared_ptr<GadgetCharInfo> field_0xC;
    /* 0x14 */ boost::shared_ptr<GadgetModelInfo> field_0x14;
    /* 0x1C */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x24 */ boost::shared_ptr<Target> field_0x24;
    /* 0x2C */ boost::shared_ptr<GiMissionTarget> field_0x2C;
    /* 0x34 */ s32 field_0x34;
    /* 0x38 */ UnkBitFlags_80014E04 field_0x38;
    /* 0x3C */ float field_0x3C;
    /* 0x40 */ float field_0x40;
    /* 0x44 */ float field_0x44;
    /* 0x48 */ std::vector<boost::shared_ptr<EggCannon> > field_0x48;
    /* Cannon indices (inferred). The game's code shows only that they are four-byte values in the
     * shared vector (see <vector>); that they are unsigned is inferred. */
    /* 0x54 */ std::vector<u32> field_0x54;
    /* 0x60 */ AudioLoopHandle field_0x60;
};
CHECK_SIZEOF(EggFleet, 0x7C);

/* Class name from the original smart-pointer RTTI; member and method names are inferred. One gun
 * of the fleet: a base that turns about its vertical axis and a barrel that pitches, each with its
 * own character info and model. EggFleet's constructor creates them (0x800CF2D0, USA). */
class EggCannon {
  public:
    EggCannon(u32 index, EggFleet *fleet);
    ~EggCannon();
    /* Places the base at its frame of the fleet's model (the frame id is the cannon's entry in the
     * fleet configuration's table at 0xC). */
    void fn_800CEBE8();
    /* Turns the base matrix by m_yaw and moves the base's character info and model with it. */
    void fn_800CEA8C();
    /* Places the barrel at frame 0xFDF60 of part 2 of the base's model. */
    void fn_800CE9E8();
    /* Pitches the barrel matrix by m_pitch, moves the barrel's character info and model with it
     * and puts the lock-on target at the barrel. */
    void fn_800CE858();
    /* Destruction (behaviour inferred): clears the fleet's target entry for this cannon unless
     * flag 1 of the fleet is set, vibrates the controller and plays an effect at each part. */
    void fn_800CE6BC();
    /* The damage callback of the base's and the barrel's collision: lowers the cannon's stored
     * health; at below 0.0001 a cannon not yet in the fleet's destroyed list deals 12.0 damage to
     * the fleet from the attacker and is added to the list. The North American Xbox release prints
     * the function's name with the damage and the health (0x1C4AA0). */
    void DamageCallback(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Turns the base towards the player (behaviour inferred): m_yaw becomes the signed angle
     * between the base's forward axis and the player's direction on the base's ground plane. The
     * time step is not used. */
    void fn_800CEB20(boost::shared_ptr<CharInfo> player, float dt);
    /* Tilts the barrel towards the player (behaviour inferred): m_pitch becomes the angle
     * between the barrel's up axis and the player's direction in the barrel's vertical plane,
     * limited to 0..60 degrees. The time step is not used. */
    void fn_800CE900(boost::shared_ptr<CharInfo> player, float dt);
    /* Updates both matrices and both models (behaviour inferred). */
    void fn_800CEC68();
    /* The cannon's update (behaviour inferred): aims the base and the barrel at the nearest
     * player, updates the models, shows the fleet's hit flash, and fires a shell when flag 0 is
     * set (the fleet sets it on the cannon it picks). */
    void fn_800CECCC(float dt);
    /* Has the next update fire a shell.
     * Matching workaround: this inline member stands for an unknown original one (name inferred).
     * EggFleet::fn_800CCF30 calls the smart pointer's operator-> out of line for it (USA (GUPE8P)
     * 0x800CD244), which it does not do when it sets the flag itself. Revisit when a copy of the
     * original function is found. */
    void Fire() {
        field_0x8.Set(0);
    }

    /* 0x00 */ u32 m_index;
    /* 0x04 */ EggFleet *m_fleet;
    /* 0x08 */ UnkBitFlagWord<unsigned long> field_0x8;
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
CHECK_SIZEOF(EggCannon, 0x9C);

#endif
