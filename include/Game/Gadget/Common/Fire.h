#ifndef GAME_GADGET_COMMON_FIRE_H
#define GAME_GADGET_COMMON_FIRE_H

#include "Game/Gadget/Gadget.h"
#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Common/Target.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Fire {

/* The gadget's parameters "scale X", "scale Y" and "scale Z" (1 each by default). Nothing reads
 * them (structure name inferred). */
struct FireParams {
    FireParams() : scaleX(1.0f), scaleY(1.0f), scaleZ(1.0f) {}

    /* 0x0 */ float scaleX;
    /* 0x4 */ float scaleY;
    /* 0x8 */ float scaleZ;
};
CHECK_SIZEOF(FireParams, 0xC);

/* Fire::Fire (class name from RTTI; the gadget's descriptor is "FIRE"): a fire without a model. It
 * starts COMMON_EFFECT_FLAME at the owner's position and keeps a collision sphere of radius 10
 * there, with a GadgetCharCollision and an attack object, and a Target. While it waits
 * (STATE_WAITING), a VacuumCommand, a hit of its own attack (OnHitBefore) or an attack on it with a
 * body blow, a dash, a Chaos Blast or a stick (OnDamage) puts it out: on the next update it starts
 * COMMON_EFFECT_FLAME_OFF at its position and finishes. Behaviour inferred; method names marked
 * "(name inferred)" are not original. */
class Fire : public Gadget {
  public:
    /* The values of m_state (names inferred from the effects COMMON_EFFECT_FLAME and
     * COMMON_EFFECT_FLAME_OFF). */
    enum State {
        STATE_START = 0, /* after construction or a reset, until the next update */
        STATE_WAITING = 1,
        STATE_OFF = 2 /* put out; the next update finishes the task */
    };

    Fire(Task *parent, SetAdapter *owner);
    virtual ~Fire();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* The descriptor's load hook; does nothing (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and scale parameters into the gadget and returns to
     * STATE_START (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Passes the character info's position to the effect, while it exists, and to the Target, when
     * there is one (name inferred). */
    void UpdatePositions();
    /* Clears the effect's active flag while the effect exists (name inferred). */
    void StopEffect();
    /* The character info's command handler: a VacuumCommand puts a waiting fire out (name
     * inferred). */
    void OnCommand(CharCommand &command);
    /* The damage callback (name inferred). A body blow, a dash, a Chaos Blast or a stick puts a
     * waiting fire out: the attacker, if any, is passed to AddScore with SCORE_FIRE and the result
     * is ATTACK_RESULT_DESTROYED. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack's callback before a hit (name inferred): puts a waiting fire out. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetCharCollision> m_charCollision; /* of the collision sphere */
    /* 0x40 */ boost::shared_ptr<Target> m_target;
    /* 0x48 */ boost::weak_ptr<Effect::System::EffectElement> m_effect; /* COMMON_EFFECT_FLAME */
    /* 0x50 */ State m_state;
    /* 0x54 */ FireParams m_params;
};
CHECK_SIZEOF(Fire, 0x60);

} // namespace Fire

#endif
