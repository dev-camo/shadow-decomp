#ifndef GAME_GADGET_RUINS_POWERDEVICECAGE_H
#define GAME_GADGET_RUINS_POWERDEVICECAGE_H

#include "Game/Gadget/Gadget.h"
#include "Game/Set/SetAdapterState.h"
#include "Game/System/BitSet.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class GadgetCharInfo;
class GadgetModelInfo;
class GiMissionTarget;
namespace GadgetParticle {
class GadgetParticleCtrl;
}
class ColliDetectArgs;
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* The gadget parameters in the order of the descriptor's table ("MODEL 0:Out 1:In"). */
struct PowerDeviceCageParams {
    /* 0x0 */ u32 model; /* 0 Out or 1 In; passed to the model's CreateModel */
};
CHECK_SIZEOF(PowerDeviceCageParams, 0x4);

/* PowerDeviceCage (class name from RTTI; the gadget's descriptor is "POWER_DEVICE_CAGE"): the
 * gadget of the POWERDEVICECAGE.BIN model. The touch of a player activates an idle device: the next
 * update enters STATE_ACTIVE and sets m_triggered in the owner's PowerDeviceCageSetState, with
 * which the constructor starts a gadget in STATE_ACTIVE. The gadget blocks every attack. Member
 * names, and the method names marked "(name inferred)", are not original; the parameters' pointer,
 * reference and const spellings are inferred. */
class PowerDeviceCage : public Gadget {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_IDLE = 0,
        STATE_ACTIVE = 1 /* a player has touched the device, and its core turns */
    };

    /* Flag bits (name inferred). */
    enum Flag {
        FLAG_TOUCHED = 0 /* a player has touched the idle device since the last update */
    };

    PowerDeviceCage(Task *parent, SetAdapter *owner);
    virtual ~PowerDeviceCage();
    /* In STATE_IDLE, when FLAG_TOUCHED is set: enters STATE_ACTIVE, sets m_triggered in the owner's
     * PowerDeviceCageSetState and clears the flag. Then, in both states, places the model and
     * passes dt to its Update and, when there is one, to m_particleCtrl's Update. */
    virtual void UpdateBody(float dt);
    /* Reads the owner again. When the model parameter has changed, passes the new value to the
     * model and leaves and enters the current state again. Then places the model and calls its
     * DrawDebug and UpdateMotion. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root when its allocation succeeds (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests POWERDEVICECAGE.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, the rotation, the parameters and the com id from the owner (name
     * inferred). The parameters are copied into m_params only when the owner's parameter block is 4
     * bytes (SetAdapter::GetParams compares the sizes and skips the copy otherwise). */
    void ReadOwner(SetAdapter *owner);
    /* When there is a model, places it at the character info's position and y rotation (name
     * inferred). */
    void UpdateModelMatrix();
    /* Sets up what a state shows (name inferred). For STATE_ACTIVE it sets up the model with
     * "CoreMtn" and the model parameter, creates m_particleCtrl, passes
     * GadgetUtility::AddPartToParticleCtrl and a weak pointer to m_particleCtrl to the model's
     * ForAllParts, requests SE_Z3058_POWEROTATE for m_activeSound and releases m_missionTarget. For
     * STATE_IDLE it requests SE_Z3056_POWERIDLE for m_idleSound and creates m_missionTarget, placed
     * s_missionTargetHeight above the character info. */
    void EnterState(State state);
    /* Ends what a state shows (name inferred). For STATE_ACTIVE it calls the model's
     * ReleaseAllMotions, releases m_particleCtrl and stops m_activeSound; for STATE_IDLE it stops
     * m_idleSound. */
    void ExitState(State state);
    /* The model's collision callback: the touch of a player sets FLAG_TOUCHED in STATE_IDLE (name
     * inferred). */
    void OnCollision(ColliDetectArgs &args);
    /* The damage callback (name inferred): an attack of a player or NPC that is not a jump plays
     * SE_Z3060_POWERBARRIER at the character info's position. Every attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* The names of the members below are inferred. */
    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* Created when STATE_ACTIVE is entered, released when it is left. */
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* Created when STATE_IDLE is entered, released when STATE_ACTIVE is entered. */
    /* 0x48 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x50 */ State m_state;
    /* 0x54 */ BitSet32 m_flags; /* Flag bits */
    /* 0x58 */ PowerDeviceCageParams m_params;
    /* 0x5C */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* 0x60 */ AudioLoopHandle m_idleSound;
    /* 0x7C */ AudioLoopHandle m_activeSound;
};
CHECK_SIZEOF_GC(PowerDeviceCage, 0x98);
CHECK_SIZEOF_PS2(PowerDeviceCage, 0xC0);

/* The state that the owner keeps between the creations of the gadget (class name from RTTI, derived
 * from SetAdapterState; the member name is inferred). m_triggered is false when the constructor of
 * a gadget creates the object for an owner that has none, and is set when an update enters
 * STATE_ACTIVE. */
class PowerDeviceCageSetState : public SetAdapterState {
  public:
    PowerDeviceCageSetState() : m_triggered(false) {}

    virtual ~PowerDeviceCageSetState() {}

    /* 0x4 */ bool m_triggered;
};
CHECK_SIZEOF(PowerDeviceCageSetState, 0x8);

#endif
