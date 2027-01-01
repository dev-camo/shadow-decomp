#ifndef GAME_GADGET_CASTLE_BREAKWALL_H
#define GAME_GADGET_CASTLE_BREAKWALL_H

#include "Game/Gadget/Gadget.h"
#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetBuilderCrashInfoCtrl.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace BreakWall {

/* BreakWall::BreakWall (class name from RTTI; the gadget's descriptor is "BREAKWALL"): a wall that
 * shows the model of BREAKWALL.BIN that its crash info names. An accepted attack that leaves it
 * health (of 3), or a RideCommand, while it is intact makes it cracked and switches to the model of
 * the same name with "_crack" behind it when there is one; an accepted attack that uses up its
 * health breaks it directly, as does a WallJumpCommand once it is cracked (attacks without the
 * required bits at 0x250 are rejected). On the next update it starts the crash effect, passes the
 * character info that broke it to AddScore with SCORE_STAGE_BREAK_OBJ and switches to the wreck
 * model, or marks itself finished when there is none (behaviour inferred). Method and member names
 * are inferred. */
class BreakWall : public Gadget {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0, /* after construction or a reset, until the next update */
        STATE_INTACT = 1,
        STATE_CRACKED = 2,
        STATE_BREAKING = 3, /* the next update breaks the wall */
        STATE_BROKEN = 4    /* the wreck model is shown */
    };

    BreakWall(Task *parent, SetAdapter *owner);
    virtual ~BreakWall();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests BREAKWALL.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation and model parameter into the gadget, returns to
     * STATE_START and restores the full health (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info, turned about the y axis by the character info's
     * rotation (name inferred). */
    void UpdateModelMatrix();
    /* The character info's command handler: a RideCommand cracks the intact wall, a WallJumpCommand
     * breaks the cracked wall (name inferred). */
    void OnCommand(CharCommand &command);
    /* The damage callback of the model (name inferred). While the wall is intact or cracked, a
     * Chaos Blast, a bullet or an explosion takes its damage from the health, and so does an attack
     * whose attack object is gone, which leaves the breaker empty. Once the health is used up the
     * wall breaks (ATTACK_RESULT_DESTROYED); until then an intact wall becomes a cracked one
     * (ATTACK_RESULT_DAMAGED). Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Starts the crash effect (SetEffectCrash3D_R) with the clump of the crash part and plays the
     * crash sound, both at the wall's position plus the offset in their record (name inferred). */
    void StartCrashEffect();
    /* Switches to the wreck model and its collision and enters STATE_BROKEN; returns false, without
     * a change, when there is no wreck model (name inferred). */
    bool ShowBrokenModel();
    /* Switches to the model with the name of the intact one and "_crack" behind it, and plays the
     * sound of that name (name inferred). It returns false without a model, and also when there is
     * no such model; m_particleCtrl is released then too. */
    bool ShowCrackedModel();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* The owner of the attack that used up the health, or the character info of the
     * WallJumpCommand that broke the wall. */
    /* 0x48 */ boost::weak_ptr<CharInfo> m_breaker;
    /* 0x50 */ GadgetBuilder::GadgetData *m_gadgetData; /* the data of the model's file */
    /* 0x54 */ boost::shared_ptr<GadgetBuilder::CrashInfoCtrl> m_crashInfo;
    /* 0x5C */ s32 m_modelIndex; /* the "model" parameter */
    /* 0x60 */ State m_state;
    /* 0x64 */ s32 m_loadedModelIndex; /* the model parameter of m_crashInfo */
    /* 0x68 */ float m_health;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF(BreakWall, 0x70);

} // namespace BreakWall

#endif
