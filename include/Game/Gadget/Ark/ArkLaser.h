#ifndef GAME_GADGET_ARK_ARKLASER_H
#define GAME_GADGET_ARK_ARKLASER_H

#include "Game/Gadget/Gadget.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The gadget parameters in the order of the descriptor's table (member names inferred from the
 * table's labels "Length point", "ShotSec" and "WaitSec"). */
struct ArkLaserParams {
    /* The length of the beam: the model is scaled along y by it divided by 100, and the collision
     * object gets half of it. */
    /* 0x0 */ float length;
    /* The timer value at which STATE_SHOT ends. */
    /* 0x4 */ float shotSeconds;
    /* The timer value at which STATE_WAIT ends. */
    /* 0x8 */ float waitSeconds;
};
CHECK_SIZEOF(ArkLaserParams, 0xC);

/* ArkLaser (class name from RTTI, with Gadget as its base): the gadget "ArkLaser", a laser beam
 * that goes through a cycle of states. Behaviour inferred; the method names marked "(name
 * inferred)" and the member names are not original, and the pointer and reference spellings of the
 * parameters are inferred.
 *
 * UpdateBody steps the states (m_state) and then passes dt to the model's Update. STATE_CHARGE ends
 * after one second; STATE_OPEN ends when stMtnControlWorkFlag(work, 0, 3, ST_MTN_FLAG_CTRL_READ)
 * returns non-zero, where work is the motion control of the model's motion 0 (GetMotionPlayWork(0),
 * locked and passed on without a null test); STATE_SHOT ends when the timer reaches shotSeconds;
 * STATE_CLOSE ends on the same motion test as STATE_OPEN; STATE_WAIT ends when the timer reaches
 * waitSeconds and leads back to STATE_CHARGE. STATE_RESET, which ResetFromOwner sets, leads to
 * STATE_CHARGE on the next update. The three timed tests add dt to the timer first and are ordered
 * comparisons (timer >= limit), so they are false while either value is a NaN. SetState describes
 * what each change does. */
class ArkLaser : public Gadget {
  public:
    /* m_state values (names inferred from UpdateBody, SetState, OnStateChange, the parameter
     * labels "ShotSec"/"WaitSec", and the motions in A10503ARKLASER.MTP). */
    enum State {
        STATE_INIT,   /* initial value before SetState(STATE_CHARGE) */
        STATE_CHARGE, /* plays SE_Z7055_ENERGYBEAM1 and the effect for one second */
        STATE_OPEN,   /* creates the model and plays MOTION_SHOT */
        /* Enables the laser attack and SE_Z7056_ENERGYBEAM2_LP until timer reaches shotSeconds. */
        STATE_SHOT,
        STATE_CLOSE, /* plays MOTION_CLOSE, then removes the model */
        STATE_WAIT,  /* waits waitSeconds before starting the next cycle */
        STATE_RESET  /* set by ResetFromOwner; clears the model and enters STATE_CHARGE */
    };

    /* The numbers of the motions of A10503ARKLASER.MTP and A10603ARKLASER.MTP, with their names in
     * those files. */
    enum Motion { MOTION_SHOT = 1, MOTION_CLOSE = 2 };

    /* Initialises m_state to STATE_INIT, stores the class name, resets m_effect, creates the
     * character info (CreateGadgetCharInfo with ID_ARK_LASER), reads the owner (CopyFromOwner),
     * loads the model ARKLASER.BIN (CreateGadgetModelInfo) and creates the collision object:
     * CreateCylinder with half the length and s_radius as the floats, 0x140000,
     * CULLING_GROUP_GADGET and 0, g_zeroVector, a rotation of 90 degrees about x and 0. It then
     * creates the collision object's attack object (CreateAttack), makes it a laser with the
     * strength 4, the damage 1 and the two callbacks (SetAttack), switches its attack off
     * (m_attackEnabled), calls the collision object's Disable(-1) and sets STATE_CHARGE. The locked
     * attack pointer is used without a null test. */
    ArkLaser(Task *parent, SetAdapter *owner);
    /* When m_effect has not expired: clears ELEMENT_ACTIVE of the effect if it locks, and resets
     * m_effect. Then stops m_sound. */
    virtual ~ArkLaser();
    virtual void UpdateBody(float dt);
    /* Reads the owner again (CopyFromOwner), sets STATE_RESET, places the model
     * (UpdateModelMatrix), calls the collision object's SetSize(s_radius, 0.0f, half the length,
     * -2), the model's UpdateMotion and the collision object's DrawDebug. */
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Requests ARKLASER.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();
    /* The descriptor's create function (name inferred): allocates an ArkLaser and, when the
     * allocation succeeds, constructs it under the Gadget root. */
    static void Create(SetAdapter *owner);

    /* The attack's callback before a hit (name inferred). It builds the beam's axis: the segment
     * from the character info's position plus h to that position minus h, where h is (0, half the
     * length, 0) turned by the character info's rotation (about y, x and z). It stores
     * param.m_point minus the segment point that GetClosestPointOnSegment returns for it in
     * param.m_direction (the closest point, except that for a segment with squared length below
     * 0.0001 GetClosestPointOnSegment takes the fraction 1, the second endpoint), normalises it in
     * place (Vector3::Normalize, which makes it the zero vector when it is too short to normalise),
     * and stores s_callbackSpeed in param.m_speed and 1 in param.m_damage. */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The attack's callback after a hit (name inferred); it does nothing. */
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Changes the state (name inferred). When the current state is STATE_SHOT, it first switches
     * off the attack of the collision object's attack object (m_attackEnabled, from
     * CharaColliManager::GetAttack), calls the collision object's Disable(-1) and stops m_sound.
     * Then, for the new STATE_CHARGE, it clears the timer and requests SE_Z7055_ENERGYBEAM1 at the
     * character info's position (AudioManager::Play returns without it when its sound setup returns
     * null); for STATE_WAIT, it clears the timer; for STATE_SHOT, it switches the attack on, calls
     * the collision object's Enable(-1) and starts SE_Z7056_ENERGYBEAM2_LP at the character info's
     * position in m_sound. Last it calls OnStateChange and stores the state. Both locked attack
     * pointers are used without a null test. The timer is not cleared for STATE_SHOT, so STATE_SHOT
     * goes on counting from the value that STATE_CHARGE left. */
    void SetState(State state);
    /* What the model and the effect do when the state changes (name inferred). For the previous
     * STATE_CHARGE, it calls RequestStop on m_effect if it locks, and resets m_effect either way;
     * for the previous STATE_CLOSE, it calls the model's ReleaseAllMotions and DeleteAllModels.
     * Then, for the next STATE_CHARGE, only when m_effect has expired, it creates
     * STAGE_EFFECT_CITY_LASER_PRE (PlayStageEffect) at the character info's position with the
     * direction (0, 0, -1) and, if the new effect locks, passes it the beam's matrix
     * (SetBaseMatrix); for STATE_OPEN, it calls the model's CreateModel(0, 0), SetupMotion(0) and
     * RequestMotion(0, MOTION_SHOT) and places the model (UpdateModelMatrix); for STATE_CLOSE, it
     * calls the model's RequestMotion(0, MOTION_CLOSE); for STATE_RESET, it calls the model's
     * ReleaseAllMotions and DeleteAllModels. */
    void OnStateChange(State previous, State next);
    /* Passes the beam's matrix (see MakeBeamMatrix in ArkLaser.cpp) to the model's SetMatrix (name
     * inferred). */
    void UpdateModelMatrix();
    /* Copies the owner's position and rotation to the character info (SetAdapter::GetPosition,
     * SetAdapter::GetRotation) and its parameter block to m_params (SetAdapter::GetParams with size
     * 0xC, which copies only when the owner's block has that size) (name inferred). */
    void CopyFromOwner(SetAdapter *owner);

    /* The class name the constructor stores in m_name (name inferred). */
    static const char *s_name;

    /* 0x30 */ ArkLaserParams m_params;
    /* 0x3C */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x44 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* The collision object that the constructor creates with CreateCylinder. */
    /* 0x4C */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* STAGE_EFFECT_CITY_LASER_PRE: created for STATE_CHARGE and asked to stop when STATE_CHARGE is
     * left (see OnStateChange). */
    /* 0x54 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x5C */ State m_state;
    /* The seconds that STATE_CHARGE, STATE_SHOT and STATE_WAIT count. The constructor does not
     * initialise it; SetState(STATE_CHARGE), which the constructor calls last, clears it. */
    /* 0x60 */ float m_timer;
    /* SE_Z7056_ENERGYBEAM2_LP: started for STATE_SHOT and stopped when STATE_SHOT is left and by
     * the destructor. */
    /* 0x64 */ AudioLoopHandle m_sound;
};
CHECK_SIZEOF_GC(ArkLaser, 0x80);
CHECK_SIZEOF_PS2(ArkLaser, 0xA0);

#endif
