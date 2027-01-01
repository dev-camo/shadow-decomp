#ifndef GAME_GADGET_CITY_CITYBOMBBIG_H
#define GAME_GADGET_CITY_CITYBOMBBIG_H

#include "Game/Gadget/Gadget.h"
#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* CityBombBig (class name from RTTI; the gadget's descriptor is "CITY_BOMB_BIG"): the
 * CITYBOMBBIG.BIN model, with SE_Z1074_BOMB_LP started by the constructor (PlayLoopAt). Reading the
 * owner puts it in STATE_ARMED with a health of 10. A BindCommand puts it in STATE_IDLE unless it
 * is in STATE_COUNTDOWN, and a ReleaseCommand puts it back in STATE_ARMED from STATE_IDLE. Only in
 * STATE_ARMED do attacks subtract their damage from the health; the attack after which the health
 * is below 0, or 0 as IsNearZero judges it, sets FLAG_TRIGGERED in m_stateFlags. An update in
 * STATE_ARMED that finds FLAG_TRIGGERED set enters STATE_COUNTDOWN, and from then on each update
 * subtracts its time step from m_countdown (1 after ReadOwner). When m_countdown is below 0, or 0
 * as IsNearZero judges it, the gadget creates a CommonBomb at its position and finishes (see
 * UpdateBody). Behaviour, method, member and constant names are inferred. */
class CityBombBig : public Gadget {
  public:
    /* m_state values (names inferred: attacks only count in STATE_ARMED; four-byte enumeration in
     * the GameCube builds, single-byte enumeration in the PS2 release (SLUS-21261) at 0x5E550C,
     * 0x5E55FC, 0x5E5608, 0x5E5624, and 0x5E5634). */
    enum State { STATE_IDLE, STATE_ARMED, STATE_COUNTDOWN };
    /* m_stateFlags bits (name inferred). */
    enum Flag { FLAG_TRIGGERED = 0 };

    CityBombBig(Task *parent, SetAdapter *owner);
    virtual ~CityBombBig();
    /* STATE_ARMED, when FLAG_TRIGGERED is set in m_stateFlags: passes 1 to the particle control's
     * Stop, stops the sound, passes 2 to its PlayExternal, plays SE_Z1049_LASER1 and
     * SE_Z1050_LASER2 at the character info's position, enters STATE_COUNTDOWN and clears the flag.
     * STATE_COUNTDOWN: subtracts dt from m_countdown. When the result is below 0, or 0 as
     * IsNearZero judges it, it calls the model's Hide and DisableAllCollisionSettings and the
     * particle control's Stop, starts the crash effect at the character info's place
     * (SetEffectCrash3D_R, with the resource that ResourceManager::GetData looks up for
     * RESOURCE_STAGE_GADGET under the name of the model's entry 1000, which
     * GadgetModelInfo::GetPartInfo finds and the code reads without a test; the lookup result is
     * null when the resource is absent and is not tested; the pieces keep falling), creates a
     * COMMON_BOMB_BIG with the damage 25 (CreateCommonBomb), plays SE_Z1075_BOMBEXPL1 there, adds
     * one to the count of the dark mission (of the normal one when g_gameState.sequence.isHardMode
     * is set) if there is one, turns the switch of its com id on (SwitchManager::SetStateAndKeep),
     * shakes the camera (duration 2.2, amplitude 3, frequency 15), releases m_missionTarget, calls
     * SetAdapter::DeactivateAndKeepState on its owner and finishes the task. In every state it then
     * advances the model by dt and, when it is not null, the particle control. */
    virtual void UpdateBody(float dt);
    /* Rereads the owner (ReadOwner), places the model (UpdateModelMatrix) and calls the model's
     * UpdateMotion and DrawDebug. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests CITYBOMBBIG.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* Creates the gadget under the Gadget root. */
    static void Create(SetAdapter *owner);

    /* Copies the owner's position, rotation and com id, restores the health (10) and the
     * countdown (1), enters STATE_ARMED and clears m_stateFlags. */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position, turned about the y axis by the character
     * info's rotation, and passes that position to m_target (Target::SetPosition). When
     * m_missionTarget is not null, passes it the position s_missionTargetHeight above the character
     * info's position (GiMissionTarget::SetPosition). */
    void UpdateModelMatrix();
    /* The character info's command handler: a BindCommand enters STATE_IDLE unless the state is
     * STATE_COUNTDOWN, a ReleaseCommand enters STATE_ARMED only from STATE_IDLE. Every command is
     * marked as received. */
    void OnCommand(CharCommand &command);
    /* The damage callback. In STATE_ARMED every attack takes its damage from the health
     * (ATTACK_RESULT_DAMAGED), and the parameter's m_normal is copied to its field_0x40. When the
     * health is then below 0, or 0 as IsNearZero judges it, the result is ATTACK_RESULT_DESTROYED
     * and, unless FLAG_TRIGGERED is already set, the attacker (GetAttacker), when there is one,
     * gets SCORE_CITY_BIG_BOMB and the flag is set. Outside that state attacks are blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x48 */ boost::shared_ptr<Target> m_target;
    /* 0x50 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x58 */ State m_state;
    /* 0x5C */ BitSet32 m_stateFlags;
    /* 0x60 */ float m_health;
    /* 0x64 */ float m_countdown; /* reduced by each update's time step in STATE_COUNTDOWN */
    /* 0x68 */ s32 m_comId;       /* the owner's com id (SetAdapter::GetComId) */
    /* 0x6C */ AudioLoopHandle m_sound;
};
CHECK_SIZEOF_GC(CityBombBig, 0x88);
CHECK_SIZEOF_PS2(CityBombBig, 0xA0);

#endif
