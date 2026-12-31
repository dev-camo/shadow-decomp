#ifndef GAME_GADGET_CITY_CITYBOMBSMALL_H
#define GAME_GADGET_CITY_CITYBOMBSMALL_H

#include "Game/Common/CharCommand.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/GameInfo/GiMissionTarget.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Common/VacuumObject.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

/* CityBombSmall (class name from RTTI; the gadget's descriptor is "CITY_BOMB_SMALL"): the
 * CITYBOMBSMALL.BIN model with one gadget parameter, "Range (point)" (m_range). Reading the owner
 * puts it in STATE_WAITING with a health of 5 and a countdown of 1. In STATE_WAITING,
 * FLAG_TRIGGERED gets set by a character within m_range (see UpdateBody) or by the attack after
 * which the health is below 0, or 0 as IsNearZero judges it (see OnDamage); the update in
 * STATE_WAITING that finds the flag set (the same one, when a character test sets it) starts the
 * countdown (STATE_COUNTDOWN). When the countdown runs out, the gadget creates a CommonBomb at its
 * position and finishes. A VacuumCommand in STATE_WAITING with the flag clear creates a
 * VacuumCityBombSmall, which keeps its own references to the model, m_missionTarget and the
 * particle control when its allocation succeeds; the gadget then releases its references and
 * finishes (see OnCommand). Behaviour, method, member and constant names are inferred. */
class CityBombSmall : public Gadget {
  public:
    /* m_state values (names inferred; four-byte enumeration in the GameCube builds, single-byte
     * enumeration in the PS2 release (SLUS-21261) at 0x5E704C, 0x5E715C, and 0x5E7200). */
    enum State { STATE_WAITING, STATE_COUNTDOWN, STATE_VACUUMED };
    /* m_stateFlags bits (name inferred). */
    enum Flag { FLAG_TRIGGERED = 0 };

    CityBombSmall(Task *parent, SetAdapter *owner);
    virtual ~CityBombSmall();
    /* STATE_WAITING: in Stage::Highway, when CharInfoTable::Find returns an entry for ID_BK_TANK,
     * and that entry's character info locks to a non-null pointer, sets FLAG_TRIGGERED when the
     * length of the character info's position minus that one's (Vector3::Length) is below m_range.
     * Then it makes the same test with the character info nearest to the position
     * (PlayerManager::GetNearestPlayer), when that one locks to a non-null pointer. When
     * FLAG_TRIGGERED is set (by these tests or by OnDamage), it passes 2 to the particle control's
     * PlayExternal, plays SE_Z1049_LASER1 at the character info's position, enters STATE_COUNTDOWN
     * and clears the flag. STATE_COUNTDOWN: subtracts dt from m_countdown. When the result is below
     * 0, or 0 as IsNearZero judges it, it calls the model's Hide and DisableAllCollisionSettings
     * and the particle control's Stop, starts the crash effect at the character info's place
     * (SetEffectCrash3D_R, with the resource that ResourceManager::GetData looks up for
     * RESOURCE_STAGE_GADGET under the name of the model's entry 1000, which
     * GadgetModelInfo::GetPartInfo finds and the code reads without a test; the lookup result is
     * null when the resource is absent and is not tested; the pieces keep falling), creates a
     * COMMON_BOMB_NORMAL with the damage 8 (CreateCommonBomb), plays SE_Z1076_BOMBEXPL2 there,
     * turns the switch of its com id on (SwitchManager::SetStateAndKeep), releases m_missionTarget,
     * calls SetAdapter::DeactivateAndKeepState on its owner and finishes the task. In every state
     * it then advances the model and the particle control by dt, each when it is not null. */
    virtual void UpdateBody(float dt);
    /* Rereads the owner (ReadOwner) and places the model (UpdateModelMatrix); when the model is not
     * null, it calls the model's UpdateMotion and DrawDebug. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root. */
    static void Create(SetAdapter *owner);
    /* Requests CITYBOMBSMALL.BIN. */
    static void Initialize();
    /* The descriptor's unload hook; does nothing. */
    static void Finalize();

    /* Copies the owner's position, rotation, com id and parameter block (m_range, when the
     * block's size is 4), restores the health (5) and the countdown (1), enters STATE_WAITING and
     * clears m_stateFlags. */
    void ReadOwner(SetAdapter *owner);
    /* Places the model, when it is not null, at the character info's position, turned about the y
     * axis by the character info's rotation; passes that position to m_target (Target::SetPosition)
     * when m_target is not null; and when m_missionTarget is not null, passes it the position
     * s_missionTargetHeight above the character info's position (GiMissionTarget::SetPosition). */
    void UpdateModelMatrix();
    /* The character info's command handler. A VacuumCommand, only in STATE_WAITING with
     * FLAG_TRIGGERED clear: creates a VacuumCityBombSmall with the command, the model,
     * m_missionTarget and the particle control at the character info's position and rotation
     * (CreateVacuumCityBombSmall; when the task's allocation fails, no task retains the vacuum
     * object, and the creator releases it, with its references, before it returns), releases the
     * gadget's own references to the model, the particle control and m_missionTarget and enters
     * STATE_VACUUMED; adds one to the count of the hero mission if there is one; turns the switch
     * of its com id on (SwitchManager::SetStateAndKeep); passes the character info that
     * PlayerManager::GetPlayerByUser returns for 0, when it locks to a non-null pointer, to
     * AddScore with SCORE_CITY_SMALL_BOMB_2; calls SetAdapter::DeactivateAndKeepState on its owner
     * and finishes the task. Every command is marked as received. */
    void OnCommand(CharCommand &command);
    /* The damage callback. In STATE_WAITING every attack takes its damage from the health
     * (ATTACK_RESULT_DAMAGED), and the parameter's m_normal is copied to its field_0x40. When the
     * health is then below 0, or 0 as IsNearZero judges it, the result is ATTACK_RESULT_DESTROYED
     * and, unless FLAG_TRIGGERED is already set, the attacker (GetAttacker), when there is one,
     * gets SCORE_CITY_SMALL_BOMB_1 and the flag is set. Outside that state attacks are blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x48 */ float m_range; /* the "Range (point)" parameter */
    /* 0x4C */ boost::shared_ptr<Target> m_target;
    /* Created by the constructor only in Stage::City2. */
    /* 0x54 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x5C */ State m_state;
    /* 0x60 */ BitSet32 m_stateFlags;
    /* 0x64 */ float m_health;
    /* 0x68 */ float m_countdown; /* reduced by each update's time step in STATE_COUNTDOWN */
    /* 0x6C */ s32 m_comId;       /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF(CityBombSmall, 0x70);

/* VacuumCityBombSmall (class name from RTTI, with VacuumObject as its only base): the
 * CITY_BOMB_SMALL gadget's model, mission target and particle control while a character pulls it in
 * (inferred from the names). Behaviour and member names are inferred. */
class VacuumCityBombSmall : public VacuumObject {
  public:
    VacuumCityBombSmall(VacuumCommand *command, const boost::shared_ptr<GadgetModelInfo> &model,
                        const boost::shared_ptr<GiMissionTarget> &missionTarget,
                        const boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> &particleCtrl);
    virtual ~VacuumCityBombSmall();
    /* Advances the base object by dt. When the model is not null, places it at the object's
     * position (GetPosition) turned by its rotation (GetRotation: y, then x, then z) and advances
     * it by dt; when m_missionTarget is not null, passes it the object's position plus (0,
     * s_missionTargetHeight, 0) (GiMissionTarget::SetPosition); when the particle control is not
     * null, advances it by dt. */
    virtual void Update(float dt);
    /* Empty, as VacuumObject's own implementation is; the vtable still points at this class's
     * copy (0x802F4924). */
    virtual void OnArrived();

    /* 0x08 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x10 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x18 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
};
CHECK_SIZEOF(VacuumCityBombSmall, 0x20);

#endif
