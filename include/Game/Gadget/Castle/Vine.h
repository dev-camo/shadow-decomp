#ifndef GAME_GADGET_CASTLE_VINE_H
#define GAME_GADGET_CASTLE_VINE_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class MotionSequenceModule;
struct RpClump;
struct RwFrame;

namespace Vine {

/* The gadget's parameters, in the order of the descriptor's table ("radius", "attack sec",
 * "revive sec"). */
struct VineParams {
    VineParams() : radius(0.0f), attackSec(0.0f), reviveSec(0.0f) {}

    /* When the vine has no target, the nearest character (by distance in x, y and z) becomes it if
     * its squared horizontal distance is less than this value squared. */
    /* 0x0 */ float radius;
    /* 0x4 */ float attackSec; /* the wait before each attack */
    /* 0x8 */ float reviveSec; /* how long the vine stays down before it grows again */
};
CHECK_SIZEOF(VineParams, 0xC);

/* Vine::Vine (class name from RTTI; the gadget's descriptor is "FIRE_VINE"): a plant of two models
 * of VINE.BIN, the vine and its seed, each playing a motion sequence table. While it waits and its
 * target has expired, it takes the nearest character (chosen by full xyz distance) if its squared
 * horizontal (x/z) distance is less than the radius squared, and it keeps that target until the
 * squared horizontal distance exceeds (radius + 10) squared; losing the target leaves the stored
 * target position unchanged. It updates that position while waiting and turns towards the stored
 * position while waiting or attacking. After "attack sec" with a target it plays its attack
 * motion, which shoots a Vine::FireBall towards the stored position from the vine's frame with
 * id 1. Attacks take its health of 3; when that is used up it dies, stays down for "revive sec"
 * and grows again (behaviour inferred). Method and member names are inferred. */
class Vine : public Gadget {
  public:
    /* The values of m_state (names inferred from what each state does). Nothing enters the unused
     * ones; UpdateBody has an empty case for STATE_UNUSED_8. */
    enum State {
        STATE_START,
        STATE_WAIT,
        STATE_ATTACK,
        STATE_DIE,
        STATE_DEAD,
        STATE_UNUSED_5,
        STATE_REVIVE,
        STATE_DAMAGE,
        STATE_UNUSED_8
    };

    /* The values of m_step (names inferred). Nothing sets STEP_UNUSED_2, for which every state
     * function has an empty case. */
    enum Step { STEP_ENTER = 0, STEP_RUN = 1, STEP_UNUSED_2 = 2 };

    /* The indices of the two models and of what belongs to them. */
    enum Model { MODEL_VINE = 0, MODEL_SEED = 1, MODEL_COUNT = 2 };

    /* The motion sequences of the vine, one for each motion of JG0000FVINE.MTP, with the motions'
     * names in that file. */
    enum VineSequence {
        VINE_SEQUENCE_WAIT = 0,
        VINE_SEQUENCE_SHOT = 1,
        VINE_SEQUENCE_HIT = 2,
        VINE_SEQUENCE_DIE = 3,
        VINE_SEQUENCE_GROW = 4
    };

    /* The same for the seed and JG0000FVINESEED.MTP. */
    enum SeedSequence { SEED_SEQUENCE_CLOSE = 0, SEED_SEQUENCE_OPEN = 1 };

    Vine(Task *parent, SetAdapter *owner);
    virtual ~Vine();
    /* Advances the motions of both models by dt, runs the state function of m_state and places the
     * models. */
    virtual void UpdateBody(float dt);
    /* Rereads the owner (ReadOwner) and places the models; when the vine model exists, also calls
     * its UpdateMotion and DrawDebug and draws the radius as a debug cylinder (half length 5,
     * rotated 90 degrees about x) at the character info's position. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root. */
    static void Create(SetAdapter *owner);
    /* Requests VINE.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Enters state and restarts its steps. */
    void SetState(State state) {
        m_state = state;
        m_step = STEP_ENTER;
    }

    /* Reads the position, the rotation and the parameters from the owner, restores the full
     * health and enters STATE_WAIT. */
    void ReadOwner(SetAdapter *owner);
    /* Places the models at the character info. While waiting or attacking it first turns the
     * vine about the y axis towards m_targetPosition, by at most two degrees, from the other side
     * when the vine is upside down. Then, when there are both a launch frame (m_launchFrame) and
     * a target (m_target), moves the target to that frame. */
    void UpdateModelMatrix();
    /* The damage callback of the vine model. While the vine waits or attacks, a body blow, a Chaos
     * Blast, a bullet, a stick, a laser or an explosion, or an attack whose attack object has
     * expired, takes its damage from the health and gets ATTACK_RESULT_DAMAGED; the vine enters
     * STATE_DIE when the health is used up and STATE_DAMAGE otherwise. Every other attack is
     * blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* When the first model and the launch frame (m_launchFrame) both exist, creates a
     * Vine::FireBall through FireBall::Create at that frame, flying towards m_targetPosition at a
     * speed of 3, and plays SE_Z5067_FIRE1 there; otherwise it does nothing. */
    void ShootFireBall();
    /* Keeps m_targetInfo and m_targetPosition up to date and returns whether there is a target.
     * Without a target it takes the character nearest to the character info when its squared
     * distance is less than the radius squared; it drops a target whose squared distance exceeds
     * GetLoseDistanceSq, (radius + 10) squared. These two checks use the horizontal (x/z)
     * distance; the nearest character is chosen by full xyz distance. */
    bool UpdateTarget();
    /* The squared distance beyond which a target is dropped: the radius plus 10, squared. */
    float GetLoseDistanceSq();

    /* The squared distance within which a target is taken: the radius squared.
     * Matching workaround: an inferred inline function (its name follows GetLoseDistanceSq). With
     * the product written out in UpdateTarget, 5 of the 139 words differ on USA (GUPE8P). Named
     * before or after the call, with the two sides exchanged or with DistanceSquared, the code of
     * the PS2 release (SLUS-21261) differs as well. Revisit if a plain form gives both. */
    float GetFindDistanceSq() {
        return m_params.radius * m_params.radius;
    }

    /* The state functions that UpdateBody calls for m_state (see each definition). */
    void UpdateDamage(float dt);
    void UpdateRevive(float dt);
    void UpdateDead(float dt);
    void UpdateDie(float dt);
    void UpdateAttack(float dt);
    void UpdateWait(float dt);
    void UpdateStart(float dt);

    /* Loads the motion controls and the motion bases of the "vine" and "seed" motions and creates
     * their motion sequence modules, starting each with sequence 0. */
    void SetupSequences();
    /* Deletes the two motion sequence modules and clears their pointers. */
    void DeleteSequences();
    /* Advances both motion sequence modules by dt. */
    void UpdateSequences(float dt);
    /* Starts sequence, a VineSequence or a SeedSequence, on model. */
    void SelectSequence(Model model, int sequence);
    /* Whether model has played its sequence to the end. */
    bool IsSequenceFinished(Model model);

    static const char *s_name;

    /* 0x30 */ VineParams m_params;
    /* 0x3C */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x44 */ boost::shared_ptr<GadgetModelInfo> m_models[MODEL_COUNT];
    /* 0x54 */ boost::shared_ptr<Target> m_target;
    /* 0x5C */ Vector3 m_targetPosition;
    /* 0x68 */ float m_health;
    /* 0x6C */ float m_timer;
    /* The vine model's frame with id 1, where fire balls start. */
    /* 0x70 */ RwFrame *m_launchFrame;
    /* 0x74 */ boost::weak_ptr<_stMtnPlayWork> m_motions[MODEL_COUNT];
    /* The ids of the first motions of the two files. */
    /* 0x84 */ s32 m_motionBases[MODEL_COUNT];
    /* 0x8C */ MotionSequenceModule *m_sequences[MODEL_COUNT];
    /* 0x94 */ boost::weak_ptr<CharInfo> m_targetInfo;
    /* Constructed and destroyed with the gadget; no code here reads or writes it. */
    /* 0x9C */ boost::weak_ptr<Target> field_0x9C;
    /* 0xA4 */ State m_state;
    /* 0xA8 */ Step m_step; /* STEP_ENTER until the state function has run once */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(Vine, 0xB0);

/* What a fire ball is created with (name inferred; the binary does not name it). The constructor
 * only sets the lifetime, and the assignment copies the members one by one, the vectors with their
 * out-of-line assignment. */
struct FireBallParam {
    FireBallParam();
    FireBallParam &operator=(const FireBallParam &other);

    /* 0x00 */ Vector3 m_position;
    /* Added to the position at each flying update whose segment meets no world. */
    /* 0x0C */ Vector3 m_velocity;
    /* 0x18 */ float m_lifetime;
};
CHECK_SIZEOF_GC(FireBallParam, 0x1C);

/* Vine::FireBall (class name from RTTI): the fire ball that the vine shoots. A clone of the clump
 * JG0000FVINEBALL.DFF with the collision of JG0000FVINEBALL.CCL. Its first update enters
 * STATE_FLYING without moving it; the clump and m_charCollision are still updated in that update,
 * and m_charCollision can already call the collision callback. Each flying update adds its velocity
 * to the position unless the segment to its next position meets the world, in which case it moves
 * to the hit point and enters STATE_BURST; its collision callback also does so while it flies.
 * STATE_BURST creates a Vine::FireBallBlast at the next update and enters STATE_FINISHED. When the
 * lifetime, which only flying updates reduce, becomes negative the update also enters
 * STATE_FINISHED (still updating the clump and m_charCollision that time); in an update where the
 * segment hits and the lifetime runs out, the expiry overwrites STATE_BURST and no blast is
 * created. STATE_FINISHED finishes the task at the next update (behaviour inferred). Method and
 * member names are inferred. */
class FireBall : public Task {
  public:
    /* The values of m_state (names inferred). */
    enum State { STATE_START = 0, STATE_FLYING = 1, STATE_BURST = 2, STATE_FINISHED = 3 };

    FireBall(Task *parent, const FireBallParam &param);
    virtual ~FireBall();
    virtual void Update(float dt);

    /* Creates a fire ball under the Gadget root. */
    static void Create(const FireBallParam &param);

    /* Moves the clump's frame to the character info's position. */
    void UpdateClumpPosition();
    /* The collision callback: in STATE_FLYING, enters STATE_BURST. */
    void OnCollision(ColliDetectArgs &args);

    static const char *s_name;

    /* 0x28 */ RpClump *m_clump;
    /* 0x2C */ FireBallParam m_param;
    /* 0x48 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x50 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x58 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x60 */ State m_state;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(FireBall, 0x68);
CHECK_SIZEOF_PS2(FireBall, 0x80);

/* Vine::FireBallBlast (class name from RTTI): the blast of a fire ball, a collision sphere at a
 * fixed position. It plays SE_Z5068_FIRE2 and starts STAGE_EFFECT_FIREBALL_EXP. After 0.13 seconds,
 * if m_charCollision is not null, it requests an attack object for its collision object, configures
 * the attack only if the returned weak pointer locks, and sizes the collision object to the radius.
 * The radius, 5 from its first update, grows to 15 over the next 0.87 seconds, resizing the
 * collision object only when m_charCollision is not null; then it finishes (behaviour inferred).
 * Method and member names are inferred. */
class FireBallBlast : public Task {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0, /* until the first update */
        STATE_DELAY = 1, /* the 0.13 seconds before the attack */
        STATE_GROWING = 2,
        STATE_FINISHED = 3
    };

    FireBallBlast(Task *parent, const Vector3 *position);
    virtual ~FireBallBlast();
    virtual void Update(float dt);

    /* Creates a blast at position under the Gadget root. */
    static void Create(const Vector3 *position);

    /* The attack object's callback; it does nothing. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x28 */ Vector3 m_position;
    /* 0x34 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x3C */ float m_radius;
    /* 0x40 */ float m_timer;
    /* 0x44 */ State m_state;
};
CHECK_SIZEOF_GC(FireBallBlast, 0x48);
CHECK_SIZEOF_PS2(FireBallBlast, 0x60);

} // namespace Vine

#endif
