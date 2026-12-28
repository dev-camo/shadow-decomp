#ifndef GAME_BOSSCTRLUNIT_H
#define GAME_BOSSCTRLUNIT_H

#include "Game/CameraModeUser.h"
#include "Game/GroundRecord.h"
#include "Game/PlayerBase.h"
#include "Game/Geometry.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct UnkCameraMotion_80012510;

struct BossVarParam;
struct RpClump;
struct MaterialParam;
namespace PJSCamera {
class ExternalCameraRequest;
}

/* BossCtrlUnit and the classes below have their names and bases from RTTI. A boss creates its
 * control units and hands them to its BossVarParam (BossVarParam::AddCtrlUnit). Most unit classes
 * have BossCtrlUnit as a virtual base, so their constructors also take the compiler's flag that
 * says whether to construct the virtual base. Besides the constructors and destructors, Update and
 * the pure methods that BossModeCtrlUnit and BossCtrlUnit_CheckMotionAttribute add and
 * BossCtrlUnit_FixLookCharCamera's own further virtual method are declared. Member names and
 * non-virtual method names are inferred from their bodies and callers; BossCtrlUnit_DamageEff's
 * tail from 0xC is unmapped. */
class BossCtrlUnit {
  public:
    /* Inline: every derived constructor expands it. */
    BossCtrlUnit(BossVarParam *param) : m_phase(0), m_param(param) {}
    /* Inline: HeavyDog0410CtrlUnit's destructor (0x8024EA8C) stores BossCtrlUnit's vtable for the
     * virtual base instead of calling this destructor. The copy the linker keeps is 0x80231EF0. */
    virtual ~BossCtrlUnit() {}
    /* Pure (null in BossCtrlUnit's vtable). BossCtrl's object (USA (GUPE8P) 0x80179BB0) calls it on
     * units in passes 0, 1 and 2 and BossAfterCtrl's object (0x801F1D1C) calls it on pass 3 (see
     * m_phase), passing g_gameState.frameTime.character.time and removing units whose Update
     * returns true (name inferred). */
    virtual bool Update(float arg) = 0;

    /* Update pass selector. BossCtrl's object updates its units in three passes, those whose word
     * here is 0, then 1, then 2 (0x80179BB0); BossAfterCtrl's object updates those whose word here
     * is 3 (0x801F1D1C). */
    /* 0x04 */ s32 m_phase;
    /* 0x08 */ BossVarParam *m_param;
};
CHECK_SIZEOF(BossCtrlUnit, 0xC);

class BossCtrlUnit_CheckEvent : public BossCtrlUnit {
  public:
    BossCtrlUnit_CheckEvent(BossVarParam *param);
    virtual ~BossCtrlUnit_CheckEvent();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BossCtrlUnit_CheckEvent, 0xC);

class BossCtrlUnit_CheckFirstDamage : public BossCtrlUnit {
  public:
    BossCtrlUnit_CheckFirstDamage(BossVarParam *param, s32 messageId, s32 messageBranch);
    virtual ~BossCtrlUnit_CheckFirstDamage();
    virtual bool Update(float arg);

    /* Passed to MessageManager::EntryMessage once health drops below max health. */
    /* 0x0C */ s32 m_messageId;
    /* 0x10 */ s32 m_messageBranch;
};
CHECK_SIZEOF(BossCtrlUnit_CheckFirstDamage, 0x14);

class BossCtrlUnit_DispGauge : public virtual BossCtrlUnit {
  public:
    BossCtrlUnit_DispGauge(BossVarParam *param);
    virtual ~BossCtrlUnit_DispGauge();
    virtual bool Update(float arg);
};
CHECK_SIZEOF(BossCtrlUnit_DispGauge, 0x18);

class BossModeCtrlUnit : public virtual BossCtrlUnit {
  public:
    BossModeCtrlUnit(BossVarParam *param);
    virtual ~BossModeCtrlUnit();
    virtual bool Update(float arg);
    /* Pure (null in BossModeCtrlUnit's vtable). Update (0x80292670) passes the word at 0xC of the
     * variables and keeps the returned unit in m_currentUnit; the Egg Mecha override (0x802A7D68)
     * creates a control unit chosen by that value (name inferred). */
    virtual BossCtrlUnit *CreateUnit(int mode) = 0;

    /* The unit from CreateUnit: Update calls its Update and deletes it through its virtual
     * destructor. Cleared by the constructor. */
    /* 0x08 */ BossCtrlUnit *m_currentUnit;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: m_currentUnit owns its unit (the destructor deletes it through its virtual
     * destructor and clears the pointer, 0x80292738-0x80292760), so a memberwise copy would share
     * the unit and both destructors would delete it. Declared and not defined. */
    BossModeCtrlUnit(const BossModeCtrlUnit &);
    BossModeCtrlUnit &operator=(const BossModeCtrlUnit &);
};
CHECK_SIZEOF(BossModeCtrlUnit, 0x1C);

class BossCtrlUnit_CheckMotionAttribute : public virtual BossCtrlUnit {
  public:
    BossCtrlUnit_CheckMotionAttribute(BossVarParam *param);
    virtual ~BossCtrlUnit_CheckMotionAttribute();
    virtual bool Update(float arg);
    /* Pure (null in the class's vtable). Update (0x80290CBC) calls it for each event that
     * stMtnGetEvent reports for the motion at 0x3C of the variables, with the 16-bit event id and
     * the event's payload, and ignores any result (name inferred). */
    virtual void OnMotionEvent(u16 id, void *payload) = 0;
};
CHECK_SIZEOF(BossCtrlUnit_CheckMotionAttribute, 0x18);

class BossCtrlUnit_FixLookCharCamera : public virtual BossCtrlUnit {
  public:
    BossCtrlUnit_FixLookCharCamera(BossVarParam *param);
    virtual ~BossCtrlUnit_FixLookCharCamera();
    virtual bool Update(float arg);
    /* Update (0x8029120C) calls it while BossVarParam::m_battleActive is not zero to update camera
     * parameters and test whether the FixLookChar camera request should stay active (bool return
     * and name inferred). The base implementation (0x80291514) returns true. */
    virtual bool UpdateCondition();

    /* Returns a copy of m_request (name inferred). The Egg Mecha override of UpdateCondition calls
     * the out-of-line copy (USA (GUPE8P) 0x802A5F48). */
    boost::weak_ptr<PJSCamera::ExternalCameraRequest> GetCameraRequest() {
        return m_request;
    }

    /* Copied to params.m_float[0] and m_float[1] (CameraModeFixLookChar's m_behindOffset and
     * m_headOffset) when Update creates a camera request; EggMecaCtrlUnit_FixLookCharCamera also
     * writes them directly to the live mode. The constructor sets them to 50 and 16. */
    /* 0x08 */ float m_behindOffset;
    /* 0x0C */ float m_headOffset;
    /* Transition durations (seconds) passed to UnkCameraParams_8000B31C for entering (when
     * m_afterEvent is false) and exiting the camera request; both 1 after construction. */
    /* 0x10 */ float m_startAdjustSec;
    /* 0x14 */ float m_endAdjustSec;
    /* Passed to CameraModeFixLookChar::SetOffset when Update creates a request (zero vector at
     * construction). */
    /* 0x18 */ Vector3 m_offset;
    /* Set while BossVarParam::m_battleActive is zero and cleared at the end of every update where
     * it is non-zero. When set on an update that creates a camera request, Update passes adjust IDs
     * 0 (with null enter params) and 2 (with exit params from m_endAdjustSec) to fn_801CED24
     * instead of 4 (with enter params from m_startAdjustSec) and 4 (with exit params). */
    /* 0x24 */ bool m_afterEvent;
    /* The active external camera request (see GetCameraRequest). */
    /* 0x28 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
};
CHECK_SIZEOF(BossCtrlUnit_FixLookCharCamera, 0x40);

/* BossCtrlUnit_StageObject: a stage object of a boss arena (behaviour inferred). The constructor
 * sets m_phase to 3, keeps radius in m_radius and a copy of *position in m_position, and creates up
 * to two clumps from the resources with key RESOURCE_BOSS (model and secondModel; no second clump
 * when secondModel is -1), placed at position with the three angles at rotation. When animation is
 * not null, the first clump also gets that texture animation. The parameter names are inferred. */
class BossCtrlUnit_StageObject : public BossCtrlUnit {
  public:
    BossCtrlUnit_StageObject(BossVarParam *param, const Vector3 *position, const Vector3 *rotation,
                             float radius, int model, int secondModel, const char *animation);
    virtual ~BossCtrlUnit_StageObject();
    /* Probes from the camera to the player and, when nothing is hit, from the player to the
     * camera. When the first hit lies within m_radius of m_position, the object is drawn at half
     * alpha and its clumps that are in one of the first eight worlds move to world 9; otherwise
     * at full alpha in their own worlds. Returns false. */
    virtual bool Update(float arg);

    /* 0x0C */ float m_radius;
    /* 0x10 */ Vector3 m_position;
    /* 0x1C */ RpClump *m_clumps[2];
    /* The draw parameters of both clumps (alpha). */
    /* 0x24 */ MaterialParam *m_materialParam;
};
CHECK_SIZEOF(BossCtrlUnit_StageObject, 0x28);

/* BossCtrlUnit_Shadow: drops a shadow below the boss (behaviour inferred from Update). The
 * constructor sets m_phase to 3 and keeps size in m_size. */
class BossCtrlUnit_Shadow : public BossCtrlUnit {
  public:
    BossCtrlUnit_Shadow(BossVarParam *param, float size);
    virtual ~BossCtrlUnit_Shadow();
    /* Shows the shadow while BossVarParam::m_fadeOut is zero, places it at the first hit of a
     * probe from the boss's position 1000 units straight down (keeping the last position when
     * nothing is hit) and passes m_groundRecord with m_size to fn_802DE99C. Returns false. */
    virtual bool Update(float arg);

    /* The shadow size passed to fn_802DE99C (meaning inferred). */
    /* 0x0C */ float m_size;
    /* 0x10 */ GroundRecord m_groundRecord;
};
CHECK_SIZEOF(BossCtrlUnit_Shadow, 0x38);

/* BossCtrlUnit_PlayCameraMotion: plays a camera motion of the boss resources (behaviour
 * inferred). The constructor at 0x802922E0 builds the motion's matrix from position and the three
 * angles at rotation; the one at 0x802923C4 takes them from the character info of param. Both then
 * call Init. The parameter names are inferred, and the meanings of arg4 and arg5 are unknown: Init
 * receives them and does not read them. */
class BossCtrlUnit_PlayCameraMotion : public BossCtrlUnit {
  public:
    /* position and rotation must not be null. The second constructor needs a live character
     * info in param. */
    BossCtrlUnit_PlayCameraMotion(BossVarParam *param, int motionId, const Vector3 *position,
                                  const Angle3 *rotation, float arg4, float arg5);
    BossCtrlUnit_PlayCameraMotion(BossVarParam *param, int motionId, float arg4, float arg5);
    /* Withdraws the camera request (fn_801CEAD4). */
    virtual ~BossCtrlUnit_PlayCameraMotion();
    /* Advances the motion time by arg scaled to frames (fn_80011B7C); returns true when the motion
     * reports its end while BossVarParam::m_battleActive is not zero. In matching builds m_motion
     * must not be null; other builds treat a missing motion as ended. */
    virtual bool Update(float arg);

    /* Sets m_phase to 3, finds the camera motion motionId in the boss resources (key
     * RESOURCE_BOSS), starts at its start time, creates a CameraModeUser whose switch callback at
     * 0xAC and update callback call OnSwitch and OnUpdate, and requests a camera with that mode
     * (name inferred). Neither constructor initializes m_motion or m_time: in matching builds, when
     * the resource has no data, both keep whatever the allocation held, and Update and ApplyMotion
     * read them (other builds clear them; see Init). The callbacks keep this, so the mode must not
     * outlive the unit; the destructor only withdraws the request. */
    void Init(int motionId, float arg4, float arg5);
    /* Applies the motion at m_time, transformed by m_matrix, to the camera mode when there is a
     * motion (fn_8000FBFC; name inferred). */
    void ApplyMotion();
    /* The camera mode's callbacks: both apply the motion (names inferred). */
    void OnSwitch(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    void OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args);

    /* 0x0C */ float m_time;
    /* 0x10 */ UnkCameraMotion_80012510 *m_motion;
    /* 0x14 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x1C */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraModeUser> m_cameraMode;
    /* 0x24 */ Matrix34 m_matrix;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered: the destructor releases a shared count at 0x1C and a weak count at 0x14
     * (0x8029180C, 0x80291818), which the bytes here would copy without taking a reference.
     * Declared and not defined. */
    BossCtrlUnit_PlayCameraMotion(const BossCtrlUnit_PlayCameraMotion &);
    BossCtrlUnit_PlayCameraMotion &operator=(const BossCtrlUnit_PlayCameraMotion &);
};
CHECK_SIZEOF(BossCtrlUnit_PlayCameraMotion, 0x54);

/* BossCtrlUnit_DamageEff: constructor at 0x80292528. It sets m_phase to 2 and passes the
 * variables' m_render and m_materialParam with four float constants to fn_80336888. The Egg
 * Mecha's damage callback creates one for each hit (0x802A63CC). The region from 0xC is not set by
 * the constructor and not mapped. */
class BossCtrlUnit_DamageEff : public BossCtrlUnit {
  public:
    BossCtrlUnit_DamageEff(BossVarParam *param);
    virtual ~BossCtrlUnit_DamageEff();
    virtual bool Update(float arg);

    /* 0x0C */ u8 field_0xC[0x14 - 0xC]; /* unknown */
};
CHECK_SIZEOF(BossCtrlUnit_DamageEff, 0x14);

#endif
