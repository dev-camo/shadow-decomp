#ifndef GAME_GADGET_ARK_METEOR_H
#define GAME_GADGET_ARK_METEOR_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table (names from the table's labels). */
struct MeteorParams {
    /* 0x00 */ float range;        /* RANGE m; converted to the game's units */
    /* 0x04 */ float moveSpeed;    /* MOVE_SPD m/s; converted to units per second */
    /* 0x08 */ float directionX;   /* DIRECTION_X deg; converted to radians */
    /* 0x0C */ float directionY;   /* DIRECTION_Y deg; converted to radians */
    /* 0x10 */ float rotateSpeedX; /* ROT_SPD_X deg/s; converted to radians */
    /* 0x14 */ float rotateSpeedZ; /* ROT_SPD_Z deg/s; converted to radians */
    /* 0x18 */ float rotateSpeedY; /* ROT_SPD_Y deg/s; converted to radians */
    /* 0x1C */ float lifetime;     /* LIFETIME s */
};
CHECK_SIZEOF(MeteorParams, 0x20);

/* Meteor (class name from RTTI; the gadget's descriptor is "METEOR_L"). Method names marked
 * "(name inferred)" are not original. */
class Meteor : public Gadget {
  public:
    /* State values (names inferred from UpdateBody and OnDamage). */
    enum State { STATE_WAITING = 0, STATE_MOVING = 1, STATE_BREAKING = 2 };

    Meteor(Task *parent, SetAdapter *owner);
    virtual ~Meteor();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests METEOR.BIN and METEORS.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, rotation and parameters from the owner and starts over (name
     * inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position and rotation, and moves the target to
     * the character info's position only (name inferred). */
    void UpdateModelMatrix();
    /* The damage callback of the meteor's attack object (name inferred). */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The two callbacks the meteor gives its attack object with SetAttack (names inferred);
     * OnHitBefore passes the meteor's direction, speed and a damage of 5 to the attacked object
     * (behaviour inferred). */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ MeteorParams m_params;
    /* 0x50 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x58 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x60 */ boost::shared_ptr<Target> m_target;
    /* 0x68 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x70 */ State m_state;
    /* 0x74 */ Vector3 m_direction; /* the unit direction of the movement (inferred) */
    /* 0x80 */ float m_timer;       /* counts the lifetime down while moving (inferred) */
    /* 0x84 */ float m_health;      /* 1 at start; attacks subtract their damage (inferred) */
};
CHECK_SIZEOF_GC(Meteor, 0x88);
CHECK_SIZEOF_PS2(Meteor, 0xA0);

#endif
