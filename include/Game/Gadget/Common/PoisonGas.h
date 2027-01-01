#ifndef GAME_GADGET_COMMON_POISONGAS_H
#define GAME_GADGET_COMMON_POISONGAS_H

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

namespace PoisonGas {

/* The gadget's parameters "scale X", "scale Y" and "scale Z" (1 each by default). Nothing reads
 * them (structure name inferred). */
struct PoisonGasParams {
    PoisonGasParams() : scaleX(1.0f), scaleY(1.0f), scaleZ(1.0f) {}

    /* 0x0 */ float scaleX;
    /* 0x4 */ float scaleY;
    /* 0x8 */ float scaleZ;
};
CHECK_SIZEOF(PoisonGasParams, 0xC);

/* PoisonGas::PoisonGas (class name from RTTI; the gadget's descriptor is "POISON_GAS"): a gas cloud
 * without a model. It starts COMMON_EFFECT_BKGAS at the owner's position and keeps a collision
 * sphere of radius 10 there with a GadgetCharCollision, and a Target. The constructor also asks
 * CreateAttack for an attack object on the collision object; only when the returned weak pointer
 * locks does it switch its attack off (m_attackEnabled), open it to attacks (m_damageEnabled) and
 * install OnDamage as its damage callback. Each update first updates m_charCollision, whose
 * collision callback (OnCollision) can move the gadget to STATE_OFF, and then acts on the state:
 * STATE_START becomes STATE_WAITING; in STATE_OFF it starts COMMON_EFFECT_BKGAS_OFF at its position
 * and finishes. A waiting gadget also moves to STATE_OFF on a VacuumCommand (OnCommand) or a Chaos
 * Blast (OnDamage). Behaviour inferred; method names marked "(name inferred)" are not original. */
class PoisonGas : public Gadget {
  public:
    /* The values of m_state (names inferred from the effects COMMON_EFFECT_BKGAS and
     * COMMON_EFFECT_BKGAS_OFF). */
    enum State {
        STATE_START = 0, /* after construction or a reset, until the next update */
        STATE_WAITING = 1,
        STATE_OFF = 2 /* the next update finishes the task */
    };

    PoisonGas(Task *parent, SetAdapter *owner);
    virtual ~PoisonGas();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* The descriptor's load hook; does nothing (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and com id into the gadget, and its scale parameters
     * when the owner's parameter block has their size (SetAdapter::GetParams), and returns to
     * STATE_START (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Passes the character info's position to the effect, while it exists, and to the Target, when
     * there is one (name inferred). */
    void UpdatePositions();
    /* The collision callback of m_charCollision (name inferred): when players or NPCs are in the
     * gas, adds a score for each (AddTouchScore) and moves the gadget to STATE_OFF, whatever its
     * state. */
    void OnCollision(ColliDetectArgs &args);
    /* Clears the effect's active flag while the effect exists (name inferred). */
    void StopEffect();
    /* The character info's command handler: a VacuumCommand moves a waiting gadget to STATE_OFF
     * (name inferred). */
    void OnCommand(CharCommand &command);
    /* The damage callback (name inferred). A Chaos Blast moves the waiting gadget to STATE_OFF and
     * gets ATTACK_RESULT_DESTROYED. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetCharCollision> m_charCollision; /* of the collision sphere */
    /* 0x40 */ boost::shared_ptr<Target> m_target;
    /* 0x48 */ boost::weak_ptr<Effect::System::EffectElement> m_effect; /* COMMON_EFFECT_BKGAS */
    /* 0x50 */ State m_state;
    /* 0x54 */ PoisonGasParams m_params;
    /* The owner's com id (SetAdapter::GetComId); nothing in this file reads it. */
    /* 0x60 */ u8 m_comId;
};
/* The last member ends at 0x61; the size is rounded up to Task's 8-byte alignment. */
CHECK_SIZEOF(PoisonGas, 0x68);

} // namespace PoisonGas

#endif
