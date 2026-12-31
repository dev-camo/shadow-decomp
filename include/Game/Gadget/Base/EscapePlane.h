#ifndef GAME_GADGET_BASE_ESCAPEPLANE_H
#define GAME_GADGET_BASE_ESCAPEPLANE_H

#include "Game/Path/PathObject.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

class GadgetCharInfo;
class GadgetModelInfo;
class GiMissionTarget;
namespace GadgetParticle {
class GadgetParticleCtrl;
}
namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace EscapePlane {

/* EscapePlane::SetEscapePlane (class name from RTTI, with PathObject as its only base): the object
 * of ESCAPEPLANE.BIN that this file creates together with its EscapePlaneController::Controller
 * (CreateController); the ESCAPE_PLANE descriptor has no create function. It keeps two models of
 * the file (the plane and its hangar) and three frames of the plane with a Target at each. Hits
 * lower its health (800 at construction); below 600, 400 and 200 and at 0 or less it moves to the
 * next stage, and IsFinished becomes true once a 4 second countdown after the last stage has run
 * out (see Update, OnDamage and SetStage). Behaviour inferred; method, member and constant names
 * are inferred unless PathObject gives them, and so are the parameters' reference and const
 * spellings. */
class SetEscapePlane : public PathObject {
  public:
    /* The values of m_state (names inferred from what each state does; four-byte enumeration in
     * the GameCube builds, single-byte enumeration in the PS2 release (SLUS-21261) at 0x5169C4,
     * 0x5169F8, 0x516A8C, 0x516B20, 0x516BB0, 0x516BC4, and 0x516BF4). Nothing stores 1. */
    enum State {
        STATE_START = 0,
        STATE_STAGE0 = 2, /* until m_health is below 600 */
        STATE_STAGE1 = 3, /* until m_health is below 400 */
        STATE_STAGE2 = 4, /* until m_health is below 200 */
        STATE_STAGE3 = 5, /* until m_health is 0 or less */
        STATE_DEFEATED = 6,
        STATE_COUNTDOWN = 7, /* the 4 second m_timer */
        STATE_FINISHED = 8
    };

    /* The bits of m_flags (names inferred from where they are set and tested). The constructor
     * clears them (the flags constructor) and Initialize clears them again (Clear); nothing else
     * in this file clears them. */
    enum Flag {
        FLAG_FINISHED = 0, /* set on entering STATE_FINISHED; IsFinished returns it */
        /* Set by SetStage; Update then passes SE_Z8052_PLANEFLAME_LP on every update. */
        FLAG_STAGE_SOUND = 1
    };

    /* The values of SetStage's parameter, named after the share of the health that is gone, in
     * percent (names inferred): SetStage passes the same numbers, and 100 for STAGE_DESTROYED, to
     * m_particleCtrl, and the damaged plane's model file is BS0501AIRPLANE25.DFF. */
    enum Stage {
        STAGE_DAMAGE_25 = 0,
        STAGE_DAMAGE_50 = 1,
        STAGE_DAMAGE_75 = 2,
        STAGE_DESTROYED = 3
    };

    /* Stores 800 in m_health and constructs the members, which clears m_flags; the timers, the
     * state and the frame pointers are first set by Initialize and FindFrames, and Initialize
     * clears m_flags again. */
    SetEscapePlane();
    /* Clears the frame pointers and releases the targets (ReleaseFrames) before the members are
     * destroyed. */
    virtual ~SetEscapePlane();

    /* Advances both models and m_particleCtrl, when each pointer is not null, by dt and counts
     * m_hitTimer down to no less than 0. Then it runs the state:
     * - STATE_START enters STATE_STAGE0.
     * - STATE_STAGE0 to STATE_STAGE3 call SetStage with STAGE_DAMAGE_25 to STAGE_DESTROYED once
     *   m_health is below 600, 400 or 200, or is 0 or less, and enter the next state; the first
     *   three also queue the message 0x4F2, 0x4F3 or 0x4F4 in the branch of the selected mission
     *   (GetMessageBranch) if one is selected.
     * - STATE_DEFEATED sets m_timer to 4; once STATE_COUNTDOWN has counted it down to 0 or less, it
     *   sets FLAG_FINISHED and enters STATE_FINISHED.
     * Last, while FLAG_STAGE_SOUND is set, it passes SE_Z8052_PLANEFLAME_LP to AudioManager::Play
     * at the character info's position with itself as owner. */
    virtual void Update(float dt);
    /* Builds the character info and both models, requests the attachment of the character info to
     * the first model's part 0 (EnableCollisionSetting) without testing the result (nothing is
     * attached when the character info has expired or the model has no part 0) and, when the attack
     * object of that part still exists, switches its attack off (m_attackEnabled), opens it to
     * attacks (m_damageEnabled) and installs OnDamage as its damage callback. Then it finds the
     * frames, creates m_missionTarget for the dark mission (GiMissionTarget::Create) and passes it
     * true (GiMissionTarget::SetVisible), places the models, resets the timers, the state,
     * m_hitRangeId and the flags, and, when there is a first model, creates m_particleCtrl and
     * passes it to the model's parts (GadgetUtility::AddPartToParticleCtrl); when m_particleCtrl is
     * not null it passes it -1 (PlayRefExternal). */
    virtual void Initialize();
    virtual void Finalize();
    /* When there is a hangar model, passes it a matrix built from the identity, translated by the
     * character info's position and by the negated s_hangarOffset (Matrix34::Translate) and turned
     * by the character info's y angle (Matrix34::RotateY); when there is a plane model, passes it
     * the same matrix without the offset. For each frame pointer that is not null, moves the
     * matching target (the target pointer is not tested) to the position of the frame's
     * local-to-world matrix. Moves m_missionTarget, when the pointer is not null, to the character
     * info's position with s_missionTargetHeight added to y. */
    virtual void UpdateModelMatrix();
    /* Whether FLAG_FINISHED is set. */
    virtual bool IsFinished();
    /* A weak pointer to the character info. */
    virtual boost::weak_ptr<CharInfo> GetCharInfo();
    virtual void UnkSlot7();
    /* When m_particleCtrl is not null, passes it 75, 50 or 25 (PlayRefExternal) when m_health is
     * below 200, 400 or 600, and nothing from 600 up. */
    virtual void Resume();

    /* The damage callback (name inferred). While m_hitTimer is not above 0, a Chaos Blast, a
     * bullet, a stick, a laser or an explosion takes its damage from m_health, sets m_hitTimer to
     * 0.5 and keeps the id of the range that it hit in m_hitRangeId (m_id of m_defenderRange, or 0
     * without a range). While m_health stays above 0 the result is ATTACK_RESULT_DAMAGED and
     * SE_Z8048_PLANEDAMAGE is played at the character info's position; otherwise the result is
     * ATTACK_RESULT_DESTROYED. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* STAGE_DAMAGE_25 releases m_particleCtrl, the frames and the targets, calls the first model's
     * DeleteAllModels and CreateModel(1, 0) (the pointer is not tested), finds the frames again,
     * places the models and, when there is a first model, creates m_particleCtrl again. Each stage
     * then passes its values to m_particleCtrl (Deactivate, PlayRefExternal, Play) when it is not
     * null and plays SE_Z8050_PLANEEXPL2 at the character info's position. The three damage stages
     * also pass 2, 4 or 6 to m_particleCtrl's Play when m_particleCtrl is not null and m_hitRangeId
     * is 1, 3 or 5. Every call, whatever the stage, sets FLAG_STAGE_SOUND. */
    void SetStage(Stage stage);
    /* Keeps the frames with the ids of s_frameIds of the first model (not tested for null) as
     * m_frames and replaces each target with a new one (for weapons) whose range is
     * s_targetRange. */
    void FindFrames();
    /* Clears the frame pointers and releases each target whose pointer is not null
     * (Target::Release). */
    void ReleaseFrames();

    /* 0x04 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* Passed 0 ("plane") by Initialize and 1 ("damage") by STAGE_DAMAGE_25 (CreateModel). */
    /* 0x0C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* Passed 2 ("hanger" in ESCAPEPLANE.BIN, BS0501AIRPLANEHANGER.DFF) by Initialize. */
    /* 0x14 */ boost::shared_ptr<GadgetModelInfo> m_hangarModel;
    /* 0x1C */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* For the dark mission, upside down below the plane. */
    /* 0x24 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x2C */ float m_health;   /* 800 at construction */
    /* 0x30 */ float m_timer;    /* the STATE_DEFEATED/STATE_COUNTDOWN timer */
    /* 0x34 */ float m_hitTimer; /* 0.5 after an accepted hit; hits are ignored above 0 */
    /* 0x38 */ State m_state;
    /* 0x3C */ s32 m_hitRangeId; /* from OnDamage; SetStage tests it for 1, 3 and 5 */
    /* 0x40 */ BitSet32 m_flags; /* Flag bits */
    /* 0x44 */ RwFrame *m_frames[3];
    /* 0x50 */ boost::shared_ptr<Target> m_targets[3]; /* at m_frames */
};
CHECK_SIZEOF(SetEscapePlane, 0x68);

/* Stage controller helpers called by Stg0501.cpp (names and namespace placement inferred
 * from bodies and callers). */

/* Creates a SetEscapePlane and an EscapePlaneController::Controller for it under the Manager root,
 * which becomes the file's controller (null when its allocation fails). */
void CreateController();
/* Destroys the controller when there is one. */
void DestroyController();
/* Calls the controller's Resume when there is a controller. */
void ResumeController();
/* Destroys the controller when there is one and creates a new SetEscapePlane with its controller
 * (CreateController). */
void RestartController();

} // namespace EscapePlane

#endif
