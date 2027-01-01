#ifndef GAME_GADGET_CASTLE_EGGBALLOON_H
#define GAME_GADGET_CASTLE_EGGBALLOON_H

#include "Game/Path/PathObject.h"
#include "Game/Common/Target.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"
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

namespace EggBalloon {

/* EggBalloon::SetEggBalloon (class name from RTTI, with PathObject as its only base): the object of
 * EGGBALLOON.BIN that this file creates together with its EggBalloonController::Controller
 * (CreateController); the EGG_BALLOON descriptor has no create function. While a command keeps its
 * firing time running it shoots from three of six frames (Weapon::Bullet::Create) or drops bombs
 * from another frame (SpawnThrowBomb); AttackStartCommand::KIND_FAN clears the other kinds' firing,
 * aiming and drop flags, and either sets FLAG_FAN_ATTACK with a new firing time or, when that flag
 * is already set, adds to the firing time; Fire does nothing for it. While either aiming flag is
 * set it turns three of its six aim frames towards the nearest character (towards the zero vector
 * when there is none), and without one it turns all six back towards zero. Update runs Aim and Fire
 * only when GadgetUtility::IsEventAction returns false, whatever flags and firing time remain set.
 * It switches to its second model set once its health (400 at construction) falls below 300 (see
 * Update, OnCommand, Aim and OnDamage). Behaviour inferred; method, member and constant names are
 * inferred unless PathObject gives them, and so are the parameters' reference and const
 * spellings. */
class SetEggBalloon : public PathObject {
  public:
    /* The values of m_state (names inferred from what each state does). Nothing stores 1. */
    enum State {
        STATE_START = 0,
        STATE_STAGE0 = 2, /* until m_health is below 300 */
        STATE_STAGE1 = 3, /* until m_health is below 200 */
        STATE_STAGE2 = 4, /* until m_health is below 100 */
        STATE_STAGE3 = 5, /* until m_health is 0 or less */
        STATE_DEFEATED = 6,
        STATE_COUNTDOWN = 7, /* the 2 second m_timer */
        STATE_FINISHED = 8
    };

    /* The bits of m_flags (names inferred from where they are set, cleared and tested, and from
     * the E_B_COLI gadget's AttackStartCommand labels). */
    enum Flag {
        FLAG_FINISHED = 0,       /* set on entering STATE_FINISHED; IsFinished returns it */
        FLAG_FIRE_RIGHT_GUN = 1, /* shots from m_shotFrames[3-5] (KIND_RIGHT_GUN) */
        FLAG_FIRE_LEFT_GUN = 2,  /* shots from m_shotFrames[0-2] (KIND_LEFT_GUN) */
        FLAG_BOMB_ATTACK = 3,    /* bomb drops from m_dropFrames[0] (KIND_BOMB) */
        FLAG_FAN_ATTACK = 4,     /* KIND_FAN; can set m_fireTime, Fire does nothing for it */
        FLAG_AIM_RIGHT_GUN = 5,  /* aim m_angles[3-5] (set with FLAG_FIRE_RIGHT_GUN) */
        FLAG_AIM_LEFT_GUN = 6,   /* aim m_angles[0-2] (set with FLAG_FIRE_LEFT_GUN) */
        FLAG_HIT_SOUND = 7       /* toggled by each accepted hit that leaves m_health above 0 */
    };

    /* The values of SetStage's parameter, named after the share of the health that is gone, in
     * percent (names inferred): SetStage passes the same numbers, and 100 for STAGE_DESTROYED, to
     * m_damageParticleCtrl. */
    enum Stage {
        STAGE_DAMAGE_25 = 0,
        STAGE_DAMAGE_50 = 1,
        STAGE_DAMAGE_75 = 2,
        STAGE_DESTROYED = 3
    };

    /* Stores 400 in m_health and constructs the members; the timers, the state, the flags and
     * the frame pointers are first set by Initialize and FindFrames. */
    SetEggBalloon();
    /* Clears the frame pointers and releases the targets (ReleaseFrames) before the members are
     * destroyed. */
    virtual ~SetEggBalloon();

    /* Advances the model and each particle control that exists (each pointer is tested for null) by
     * dt and counts m_hitTimer down to no less than 0; unless GadgetUtility::IsEventAction returns
     * true, it counts m_fireTime and m_shotTimer down the same way. Then it runs the state:
     * - STATE_START creates m_particleCtrl when there is a model and enters STATE_STAGE0.
     * - STATE_STAGE0 to STATE_STAGE3 call SetStage with STAGE_DAMAGE_25 to STAGE_DESTROYED once
     *   m_health is below 300, 200 or 100, or is 0 or less, and enter the next state; the first
     *   three also queue the message 0x430, 0x431 or 0x432 in the branch of the selected mission
     *   (GetMessageBranch) if one is selected.
     * - STATE_DEFEATED sets m_timer to 2; once STATE_COUNTDOWN has counted it down to 0 or less, it
     *   enters STATE_FINISHED, sets FLAG_FINISHED and clears the four firing flags (bits 1-4).
     * Last, when GadgetUtility::IsEventAction returned false (the second count-down ran), it calls
     * Aim and, while m_fireTime is above 0, Fire; when it returned true neither runs, even if an
     * aiming flag is set and m_fireTime is above 0 (USA branch at 0x80146F1C). */
    virtual void Update(float dt);
    /* Builds the character info ("SetEggBalloon") and the model with its first set, attaches the
     * character info to the model's part 0 and, when the attack object of that part still exists,
     * switches its attack off (m_attackEnabled), opens it to attacks (m_damageEnabled) and installs
     * OnDamage as its damage callback. Then it finds the frames (FindFrames(0)), creates
     * m_missionTarget for the hero mission (GiMissionTarget::Create) and passes it true and 300,
     * keeps the aim frames' matrices (FindMatrixFrames(0)), places the model, and resets the
     * timers, m_shotInterval (1), the state, the flags and the angles. */
    virtual void Initialize();
    virtual void Finalize();
    /* When there is a model, passes it the character info's matrix. Turns each frame of m_aimFrames
     * by its angles (y with RotateY, x with RotateX) and applies its kept matrix after them
     * (RwFrameTransform with 2); the frame pointers are not tested. Moves m_missionTarget, when the
     * pointer is not null, to 105 below the character info's position, and each target whose
     * pointer is not null to the position of the matching m_aimFrames frame. */
    virtual void UpdateModelMatrix();
    /* Whether FLAG_FINISHED is set. */
    virtual bool IsFinished();
    /* A weak pointer to the character info. */
    virtual boost::weak_ptr<CharInfo> GetCharInfo();
    virtual void UnkSlot7();
    /* When m_damageParticleCtrl is not null, passes it 75, 50 or 25 (PlayRefExternal) when m_health
     * is below 100, 200 or 300, and nothing from 300 up; passes 666 to m_particleCtrl's
     * PlayRefExternal when that pointer is not null. */
    virtual void Resume();
    /* A GadgetCommand::AttackStartCommand selects the firing of the command's kind (KIND_RIGHT_GUN:
     * FLAG_FIRE_RIGHT_GUN with FLAG_AIM_RIGHT_GUN, KIND_LEFT_GUN: FLAG_FIRE_LEFT_GUN with
     * FLAG_AIM_LEFT_GUN, KIND_BOMB: FLAG_BOMB_ATTACK, KIND_FAN: FLAG_FAN_ATTACK, which sets a
     * firing time but fires nothing): it clears the other kinds' flags, adds the command's time to
     * m_fireTime when the kind's firing flag is already set, otherwise stores the time and sets the
     * kind's flags, and, except for KIND_FAN, stores the command's interval in m_shotInterval. A
     * GadgetCommand::AttackEndCommand, whose members are not read, clears the four firing flags and
     * both aiming flags and zeroes m_fireTime. Other commands and kinds are ignored. */
    virtual void OnCommand(CharCommand &command);

    /* The damage callback (name inferred). While m_hitTimer is not above 0, a Chaos Blast, a
     * bullet, a stick, a laser or an explosion takes its damage from m_health and sets m_hitTimer
     * to 0.5. While m_health stays above 0 the result is ATTACK_RESULT_DAMAGED and SE_Z5079_BESHOT2
     * (FLAG_HIT_SOUND set, which it clears) or SE_Z5078_BESHOT1 (FLAG_HIT_SOUND clear, which it
     * sets) is played at the character info's position; otherwise the result is
     * ATTACK_RESULT_DESTROYED. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* For the shot frames 3-5 (FLAG_FIRE_RIGHT_GUN) or else 0-2 (FLAG_FIRE_LEFT_GUN), shoots a
     * bullet of Weapon::Kind::EggBazooka (Weapon::Bullet::Create) from each frame whose pointer is
     * not null, along (0, 0, 1) transformed by the frame's matrix (RwV3dTransformVector) and with
     * the character info as owner. It then returns 1 when m_shotInterval is 0 or less (<= 0) and
     * m_shotInterval otherwise, so a NaN interval is returned unchanged. Without either flag it
     * shoots nothing and returns 1. */
    float FireShots();
    /* When m_dropFrames[0] is not null, passes its position, the velocity (0, -1, 0), the fuse time
     * 5 and a clear flag to SpawnThrowBomb (ThrowBomb::KIND_STANDARD, the Gadget root). Returns 2
     * when m_shotInterval is 0 or less (<= 0) and m_shotInterval otherwise, so a NaN interval is
     * returned unchanged. */
    float Drop();
    /* Unless m_shotTimer is above 0 (a NaN timer is not), stores in it what FireShots returns for
     * FLAG_FIRE_RIGHT_GUN or FLAG_FIRE_LEFT_GUN, or what Drop returns for FLAG_BOMB_ATTACK, testing
     * the flags in that order. FLAG_FAN_ATTACK is tested (USA 0x80146068) and Fire then returns, so
     * KIND_FAN fires nothing even with a positive m_fireTime. Update calls Fire only when
     * GadgetUtility::IsEventAction returned false and m_fireTime is above 0. */
    void Fire();
    /* For each index from first to last - 1: views the nearest character info's position (the zero
     * vector when the weak pointer that PlayerManager::GetNearestPlayer returns for the character
     * info's position is expired) in the space of the sight frame's local-to-world matrix, takes
     * the angles of that direction (ZAxisToRotation), clamps both to -40..40 degrees and moves
     * m_angles towards them by at most half a degree (AdjustAngle). */
    void AimAt(int first, int last);
    /* Aims the angles 3-5 (FLAG_AIM_RIGHT_GUN) or else 0-2 (FLAG_AIM_LEFT_GUN); without either
     * flag, moves every angle towards 0 by at most half a degree. Update calls it only when
     * GadgetUtility::IsEventAction returned false; otherwise the angles keep their values. */
    void Aim();
    /* Keeps the frames 0x1E and 0x14 of the model as m_dropFrames, the frames 10 of the shot parts
     * of the given set as m_shotFrames and the frames 1-6 as m_sightFrames, and replaces each
     * target with a new one (for weapons). The model pointer is not tested. */
    void FindFrames(int set);
    /* STAGE_DAMAGE_25 releases the frames, the targets and both particle controls, switches the
     * model (not tested for null) to its second set, finds the frames of set 1 and, when there is a
     * model, creates m_damageParticleCtrl and m_particleCtrl again. Each stage then passes its
     * values to m_damageParticleCtrl (Play, PlayRefExternal) when it is not null and plays the
     * SE_Z5080_EBEXPLOSION at the character info's position. */
    void SetStage(Stage stage);
    /* Keeps the frames 0xC9 of the aim parts of the given set as m_aimFrames and copies each
     * one's modelling matrix to m_aimMatrices; the found frames are not tested. */
    void FindMatrixFrames(int set);

    /* Clears the drop and shot frame pointers and releases the six targets (Target::Release). */
    void ReleaseFrames() {
        for (int i = 0; i < 2; i++) {
            m_dropFrames[i] = 0;
        }
        for (int i = 0; i < 6; i++) {
            m_shotFrames[i] = 0;
        }
        for (int i = 0; i < 6; i++) {
            Target::Release(m_targets[i]);
        }
    }

    /* 0x004 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x00C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x014 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_damageParticleCtrl;
    /* 0x01C */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* For the hero mission. */
    /* 0x024 */ boost::shared_ptr<GiMissionTarget> m_missionTarget;
    /* 0x02C */ float m_health;       /* 400 at construction */
    /* 0x030 */ float m_hitTimer;     /* 0.5 after an accepted hit; hits are ignored above 0 */
    /* 0x034 */ float m_fireTime;     /* the firing time left (OnCommand) */
    /* 0x038 */ float m_shotTimer;    /* the time to the next shot or drop */
    /* 0x03C */ float m_shotInterval; /* from OnCommand; 1 after Initialize */
    /* 0x040 */ float m_timer;        /* the STATE_DEFEATED/STATE_COUNTDOWN timer */
    /* 0x044 */ State m_state;
    /* 0x048 */ BitSet32 m_flags;         /* Flag bits */
    /* 0x04C */ RwFrame *m_dropFrames[2]; /* frames 0x1E and 0x14 */
    /* 0x054 */ RwFrame *m_shotFrames[6];
    /* 0x06C */ RwFrame *m_aimFrames[6];   /* turned by m_angles */
    /* 0x084 */ RwFrame *m_sightFrames[6]; /* aimed from */
    /* 0x09C */ RwMatrix m_aimMatrices[6]; /* the modelling matrices of m_aimFrames */
    /* 0x21C */ Angle3 m_angles[6];
    /* 0x264 */ boost::shared_ptr<Target> m_targets[6];
};
CHECK_SIZEOF_GC(SetEggBalloon, 0x294);
CHECK_SIZEOF_PS2(SetEggBalloon, 0x2A0);

/* Stage controller helpers called by EggBalloonColi.cpp (names and namespace placement
 * inferred from bodies and callers). */

/* Creates a SetEggBalloon and an EggBalloonController::Controller for it under the Manager root,
 * which becomes the file's controller (null when its allocation fails). */
void CreateController();
/* Destroys the controller when there is one. */
void DestroyController();
/* Calls the controller's Resume when there is a controller. */
void ResumeController();
/* Destroys the controller when there is one and creates a new SetEggBalloon with its controller
 * (CreateController). */
void RestartController();

} // namespace EggBalloon

#endif
