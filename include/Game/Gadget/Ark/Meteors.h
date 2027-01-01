#ifndef GAME_GADGET_ARK_METEORS_H
#define GAME_GADGET_ARK_METEORS_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/Ark/Meteor.h"
#include "Game/Common/Target.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class ColliDetectArgs;

/* The 0x24-byte settings of a Meteors (inferred type name; the type has no RTTI). Meteor passes
 * them to the MeteorsTask fragments it creates and MeteorsHolder converts its gadget parameters
 * into them (0x8021FD54). The member names follow Meteors' use of them (inferred). */
struct MeteorsParams {
    /* Converts the gadget parameters, as Meteor's ReadOwner does: the range and the speed from
     * metres to the game's units, the angles to radians, the direction to the z axis turned about
     * the x axis, then about the y axis (behaviour inferred). That 0x8021FD54 is a constructor is
     * inferred: it builds the object at its first argument and returns that address. */
    explicit MeteorsParams(const MeteorParams &params);
    MeteorsParams(float range, float moveSpeed, const Vector3 &direction, Angle3 rotateSpeed,
                  float lifetime);

    /* 0x00 */ float m_range;     /* a character within it starts a waiting Meteors moving */
    /* 0x04 */ float m_moveSpeed; /* per second along m_direction */
    /* 0x08 */ Vector3 m_direction;
    /* 0x14 */ Angle3 m_rotateSpeed; /* radians per second about x, y and z */
    /* 0x20 */ float m_lifetime;     /* seconds of movement before it breaks up */
};
CHECK_SIZEOF_GC(MeteorsParams, 0x24);

/* Meteors (class name from the bound callbacks' RTTI strings; the gadget's descriptor is
 * "METEOR_S"): a meteor that waits until a character comes within its range, then flies along its
 * direction while turning, shifts its model colour in the last second of its lifetime and
 * breaks up with an effect, a CommonBomb and a sound when the lifetime runs out, when attacks have
 * used up its health or when its swept sphere hits an object (behaviour inferred). Method names
 * marked "(name inferred)" are not original. */
class Meteors {
  public:
    /* m_state values (names inferred from Update and OnDamage). */
    enum State { STATE_WAITING = 0, STATE_MOVING = 1, STATE_BROKEN = 2 };

    /* m_flags bits (names inferred from Update, OnCollision, OnDamage and OnHitAfter). */
    enum Flag {
        /* Set by the constructor; the next Update enables model collision and clears it. */
        FLAG_REQUEST_COLLISION = 0,
        /* Set when the meteor should break up at Update's final check (in the same update when
         * Update itself sets it). */
        FLAG_REQUEST_BROKEN = 1
    };

    Meteors(Task *task, const Vector3 &position, const Angle3 &rotation,
            const MeteorsParams &params, State state);
    ~Meteors();

    /* Runs the state machine for one frame (name inferred). */
    void Update(float dt);
    /* Re-reads the position and rotation from the owner, places the model and draws the range and
     * the path (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Builds the model's matrix from the character info's position and rotation, and copies only
     * the position to the target with Target::SetPosition (name inferred). */
    void UpdateModelMatrix();
    /* The model's collision callback: breaks the meteor up when it touches an object whose word at
     * 0x1C has none of the bits 0x40018 (name inferred). */
    void OnCollision(ColliDetectArgs &args);
    /* The damage callback of the meteor's attack object (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The two callbacks the meteor gives its attack object with SetAttack (names inferred);
     * OnHitBefore passes the meteor's direction, speed and a damage of 3 to the attacked object,
     * OnHitAfter breaks the meteor up when the result is ATTACK_RESULT_DAMAGED (behaviour
     * inferred). */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x00 */ Task *m_task; /* the task that owns this object (name inferred) */
    /* 0x04 */ State m_state;
    /* 0x08 */ MeteorsParams m_params;
    /* 0x2C */ BitSet32 m_flags; /* Flag bits */
    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<Target> m_target;
    /* 0x40 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x48 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x50 */ float m_timer;  /* counts the lifetime down while moving (inferred) */
    /* 0x54 */ float m_health; /* 1 at start; attacks subtract their damage (inferred) */
};
CHECK_SIZEOF_GC(Meteors, 0x58);
CHECK_SIZEOF_PS2(Meteors, 0x70);

/* MeteorsTask (class name from RTTI): a task that owns a Meteors through a shared pointer. Its
 * constructor (0x8021E334) creates the Meteors from its arguments; state is the Meteors' initial
 * state (Meteor passes Meteors::STATE_MOVING, so its fragments move at once). */
class MeteorsTask : public Task {
  public:
    MeteorsTask(Task *parent, const Vector3 &position, const Angle3 &rotation,
                const MeteorsParams &params, Meteors::State state);
    virtual ~MeteorsTask();
    virtual void Update(float dt);

    static const char *s_name;

    /* 0x28 */ boost::shared_ptr<Meteors> m_meteors;
};
CHECK_SIZEOF(MeteorsTask, 0x30);

/* MeteorsHolder (class name from RTTI; the gadget's descriptor is "METEOR_S"): the placed gadget,
 * which owns a Meteors built from its parameters. */
class MeteorsHolder : public Gadget {
  public:
    MeteorsHolder(Task *parent, SetAdapter *owner);
    virtual ~MeteorsHolder();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root and its meteor (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests METEORS.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Builds the meteor from the owner's position and rotation and the parameters (name
     * inferred). */
    void CreateMeteors(SetAdapter *owner);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<Meteors> m_meteors;
    /* 0x38 */ MeteorParams m_params;
};
CHECK_SIZEOF(MeteorsHolder, 0x58);

#endif
