#ifndef GAME_BOSS_BOSSCTRLUNIT_H
#define GAME_BOSS_BOSSCTRLUNIT_H

#include "Game/Camera/CameraModeUser.h"
#include "Game/Player/GroundRecord.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Math/Geometry.h"
/* Matching workaround: nothing in this header uses the next one, but 14 of the 20 files of the
 * control units use g_gameState. The files of five bosses (BlackBull0210, BlackBull0412, DevilDoom,
 * HeavyDog0410 and HeavyDog0510) have the sound manager's static object in .bss and the record of
 * its destructor in front of their own statics. Both come with GameState.h (see
 * LanguageSettings.h), so a header that the five share includes it. That it is this one is
 * inferred. Revisit if another header of the bosses turns out to need it. */
#include "Game/GameState/GameState.h"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

struct KeyFrameMotion;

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
    /* Update pass selector for m_phase (type and enumerator names inferred from BossCtrl,
     * BossModeCtrlUnit, and BossAfterCtrl; the GameCube builds access four bytes and the PS2
     * release (SLUS-21261) one: sb at 0x56DDD0, 0x56E080, 0x56DDF0, and 0x56B928; lbu at 0x440234
     * and 0x4AAA74, which supports an enumeration). BossCtrlUnit initializes m_phase to
     * PHASE_PRE_MODE (kept by units that do not reassign it, such as
     * BossCtrlUnit_CheckFirstDamage, HeavyDogCtrlUnit_Barrier, and HeavyDog0410CtrlUnit_Mine),
     * while BossModeCtrlUnit selects PHASE_MODE. */
    enum Phase { PHASE_PRE_MODE = 0, PHASE_MODE = 1, PHASE_POST_MODE = 2, PHASE_AFTER_CTRL = 3 };

    /* Inline: every derived constructor expands it. */
    BossCtrlUnit(BossVarParam *param) : m_phase(PHASE_PRE_MODE), m_param(param) {}
    /* Matching workaround: an inferred inline member (name inferred). The update of BossCtrl's
     * object compares the result through a temporary smart pointer: it loads the phase, destroys
     * the pointer and compares after that (USA (GUPE8P) 0x80179BB0). With m_phase in its place,
     * this compiler compares first. A local for the phase gives the GameCube code too, but not that
     * of the PS2 release (SLUS-21261) at 0x4401E0. Revisit when a release with a copy turns up. */
    Phase GetPhase() const {
        return m_phase;
    }
    /* Inline: HeavyDog0410CtrlUnit's destructor (0x8024EA8C) stores BossCtrlUnit's vtable for the
     * virtual base instead of calling this destructor. The copy the linker keeps is 0x80231EF0. */
    virtual ~BossCtrlUnit() {}
    /* Pure (null in BossCtrlUnit's vtable). BossCtrl's object (USA (GUPE8P) 0x80179BB0) calls it on
     * units in passes PHASE_PRE_MODE, PHASE_MODE, and PHASE_POST_MODE and BossAfterCtrl's object
     * (0x801F1D1C) calls it on PHASE_AFTER_CTRL (see m_phase), passing
     * g_gameState.frameTime.character.time and removing units whose Update returns true (name
     * inferred). */
    virtual bool Update(float arg) = 0;

    /* Update pass selector. BossCtrl's object updates its units in three passes, those whose phase
     * is PHASE_PRE_MODE, then PHASE_MODE, then PHASE_POST_MODE (0x80179BB0); BossAfterCtrl's object
     * updates those whose phase is PHASE_AFTER_CTRL (0x801F1D1C). */
    /* 0x04 */ Phase m_phase;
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
    /* Transition durations (seconds) passed to CameraAdjustParam for entering (when m_afterEvent is
     * false) and exiting the camera request; both 1 after construction. */
    /* 0x10 */ float m_startAdjustSec;
    /* 0x14 */ float m_endAdjustSec;
    /* Passed to CameraModeFixLookChar::SetOffset when Update creates a request (zero vector at
     * construction). */
    /* 0x18 */ Vector3 m_offset;
    /* Set while BossVarParam::m_battleActive is zero and cleared at the end of every update where
     * it is non-zero. When it is set on an update that creates a camera request, the camera cuts to
     * the boss (PJSCamera::Adjust::None) and goes back with Adjust::LinerLocal; otherwise it uses
     * Adjust::CosRot both ways. */
    /* 0x24 */ bool m_afterEvent;
    /* The active external camera request (see GetCameraRequest). */
    /* 0x28 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
};
CHECK_SIZEOF_GC(BossCtrlUnit_FixLookCharCamera, 0x40);
CHECK_SIZEOF_PS2(BossCtrlUnit_FixLookCharCamera, 0x50);

/* BossCtrlUnit_StageObject: a stage object of a boss arena (behaviour inferred). The constructor
 * sets m_phase to PHASE_AFTER_CTRL, keeps radius in m_radius and a copy of *position in
 * m_position, and creates up to two clumps from the resources with key RESOURCE_BOSS (model and
 * secondModel; no second clump when secondModel is -1), placed at position with the three angles
 * at rotation. When animation is not null, the first clump also gets that texture animation. The
 * parameter names are inferred. */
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
CHECK_SIZEOF_GC(BossCtrlUnit_StageObject, 0x28);
CHECK_SIZEOF_PS2(BossCtrlUnit_StageObject, 0x30);

/* BossCtrlUnit_Shadow: drops a shadow below the boss (behaviour inferred from Update). The
 * constructor sets m_phase to PHASE_AFTER_CTRL and keeps size in m_size. */
class BossCtrlUnit_Shadow : public BossCtrlUnit {
  public:
    BossCtrlUnit_Shadow(BossVarParam *param, float size);
    virtual ~BossCtrlUnit_Shadow();
    /* Casts a line 1000 units down from the boss. The first hit supplies the position and normal.
     * A miss leaves both unchanged. Passes the record to AddGroundShadow with isFound set while
     * the boss is not fading out. Returns false. */
    virtual bool Update(float arg);

    /* The shadow size passed to AddGroundShadow (meaning inferred). */
    /* 0x0C */ float m_size;
    /* 0x10 */ GroundRecord m_groundRecord;
};
CHECK_SIZEOF_GC(BossCtrlUnit_Shadow, 0x38);
CHECK_SIZEOF_PS2(BossCtrlUnit_Shadow, 0x40);

/* BossCtrlUnit_PlayCameraMotion: plays a camera motion of the boss resources (behaviour inferred).
 * The constructor at 0x802922E0 builds the motion's matrix from position and the three angles at
 * rotation; the one at 0x802923C4 takes them from the character info of param. Both then call Init.
 * The parameter names are inferred. Init receives unused0 and unused1 and does not read them, here
 * and in the North American Xbox release (0xD3AA0). */
class BossCtrlUnit_PlayCameraMotion : public BossCtrlUnit {
  public:
    /* position and rotation must not be null. The second constructor needs a live character
     * info in param. */
    BossCtrlUnit_PlayCameraMotion(BossVarParam *param, int motionId, float unused0, float unused1,
                                  const Vector3 *position, const Angle3 *rotation);
    BossCtrlUnit_PlayCameraMotion(BossVarParam *param, int motionId, float unused0, float unused1);
    /* Releases the camera request. */
    virtual ~BossCtrlUnit_PlayCameraMotion();
    /* Moves the motion on by arg, converted to frames (AdvanceMotionFrame); returns true when it
     * reports its end while BossVarParam::m_battleActive is not zero. In matching builds m_motion
     * must not be null; other builds treat a missing motion as ended. */
    virtual bool Update(float arg);

    /* Sets m_phase to PHASE_AFTER_CTRL, finds the camera motion motionId in the boss resources
     * (key RESOURCE_BOSS), starts at its first frame, creates a CameraModeUser whose switch-on
     * callback and update callback call OnSwitchOn and OnUpdate, and requests a camera with that
     * mode (name inferred). Neither constructor initializes m_motion or m_frame: in matching
     * builds, when the resource has no data, both keep whatever the allocation held, and Update
     * and ApplyMotion read them (other builds clear them; see Init). The callbacks keep this, so
     * the mode must not outlive the unit; the destructor only releases the request. */
    void Init(int motionId, float unused0, float unused1);
    /* Applies the motion at m_frame, transformed by m_matrix, to the camera mode when there is a
     * motion (ApplyCameraMotionToMode; name inferred). */
    void ApplyMotion();
    /* The camera mode's callbacks: both apply the motion (names inferred). */
    void OnSwitchOn(SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args);
    void OnUpdate(SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args);

    /* 0x0C */ float m_frame;
    /* 0x10 */ KeyFrameMotion *m_motion;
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
CHECK_SIZEOF_GC(BossCtrlUnit_PlayCameraMotion, 0x54);
CHECK_SIZEOF_PS2(BossCtrlUnit_PlayCameraMotion, 0x70);

/* BossCtrlUnit_DamageEff: constructor at 0x80292528. It sets m_phase to PHASE_POST_MODE and passes
 * the variables' m_render and m_materialParam with four float constants to CreateMaterialBlink.
 * The Egg Mecha's damage callback creates one for each unblocked hit (0x802A63CC). The region
 * from 0xC is not set by the constructor and not mapped. */
class BossCtrlUnit_DamageEff : public BossCtrlUnit {
  public:
    BossCtrlUnit_DamageEff(BossVarParam *param);
    virtual ~BossCtrlUnit_DamageEff();
    virtual bool Update(float arg);

    /* 0x0C */ u8 field_0xC[0x14 - 0xC]; /* unknown */
};
CHECK_SIZEOF(BossCtrlUnit_DamageEff, 0x14);

#endif
