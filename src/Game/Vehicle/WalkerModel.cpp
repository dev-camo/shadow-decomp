/* Vehicle::WalkerModel and Vehicle::WalkerModelImpl, the model of the walker vehicles (file name
 * inferred from the class names). Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Vehicle/WalkerModel.h"

#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Vehicle/TVehicleBase.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/GameState/GameState.h"
#include "Game/Vehicle/VehicleFile.h"
#include "Game/Vehicle/VehicleModel.h"
#include "Game/Resource/ResourceKey.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Vehicle/VehicleMotionId.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

using Vehicle::WalkerModel;

/* The driver's motions for each WalkerModel::Motion, which both descriptors share (table names
 * inferred). */
static const ExternalMotion s_motionCommands[WalkerModel::MOTION_COUNT] = {
    {SH_JV_IDLE, LTE_JV_IDLE, RTE_JV_IDLE},
    {SH_JV_WALK, LTE_JV_WALK, RTE_JV_WALK},
    {SH_JV_MID_RUN, LTE_JV_MID_RUN, RTE_JV_MID_RUN},
    {SH_JV_TOP_RUN, LTE_JV_TOP_RUN, RTE_JV_TOP_RUN},
    {SH_JV_DAM, LTE_JV_DAM, RTE_JV_DAM},
    {SH_JV_DAM_AIR_A, LTE_JV_DAM_AIR_A, RTE_JV_DAM_AIR_A},
    {SH_JV_DAM_AIR_B, LTE_JV_DAM_AIR_B, RTE_JV_DAM_AIR_B},
    {SH_JV_DAM_AIR_C, LTE_JV_DAM_AIR_C, RTE_JV_DAM_AIR_C},
    {SH_JV_BREAK_A, LTE_JV_BREAK_A, RTE_JV_BREAK_A},
    {SH_JV_BREAK_B, LTE_JV_BREAK_B, RTE_JV_BREAK_B},
    {SH_JV_BREAK_C, LTE_JV_BREAK_C, RTE_JV_BREAK_C},
    {SH_JV_JUMP_A, LTE_JV_JUMP_A, RTE_JV_JUMP_A},
    {SH_JV_JUMP_B, LTE_JV_JUMP_B, RTE_JV_JUMP_B},
    {SH_JV_JUMP_C, LTE_JV_JUMP_C, RTE_JV_JUMP_C},
    {SH_JV_JUMP_D, LTE_JV_JUMP_D, RTE_JV_JUMP_D},
    /* MOTION_HOVER: the driver has no motions of their own for it. */
    {SH_JV_IDLE, LTE_JV_IDLE, RTE_JV_IDLE},
};

/* The motions of the body clump by WalkerModel::Motion, which both descriptors share. The last
 * number is the motion that follows. */
static const VehicleModelMotionDesc s_bodyMotions[WalkerModel::MOTION_COUNT] = {
    {VehicleFile::GUN_JUMP_MTP, JV_IDLE - VEHICLE_MOTION_BASE, WalkerModel::MOTION_IDLE},
    {VehicleFile::GUN_JUMP_MTP, JV_WALK - VEHICLE_MOTION_BASE, WalkerModel::MOTION_WALK},
    {VehicleFile::GUN_JUMP_MTP, JV_MID_RUN - VEHICLE_MOTION_BASE, WalkerModel::MOTION_MID_RUN},
    {VehicleFile::GUN_JUMP_MTP, JV_TOP_RUN - VEHICLE_MOTION_BASE, WalkerModel::MOTION_TOP_RUN},
    {VehicleFile::GUN_JUMP_MTP, JV_DAM - VEHICLE_MOTION_BASE, WalkerModel::MOTION_IDLE},
    {VehicleFile::GUN_JUMP_MTP, JV_DAM_AIR_A - VEHICLE_MOTION_BASE,
     WalkerModel::MOTION_DAMAGE_AIR_B},
    {VehicleFile::GUN_JUMP_MTP, JV_DAM_AIR_B - VEHICLE_MOTION_BASE,
     WalkerModel::MOTION_DAMAGE_AIR_B},
    {VehicleFile::GUN_JUMP_MTP, JV_DAM_AIR_C - VEHICLE_MOTION_BASE, WalkerModel::MOTION_IDLE},
    {VehicleFile::GUN_JUMP_MTP, JV_BREAK_A - VEHICLE_MOTION_BASE, WalkerModel::MOTION_BREAK_B},
    {VehicleFile::GUN_JUMP_MTP, JV_BREAK_B - VEHICLE_MOTION_BASE, WalkerModel::MOTION_BREAK_B},
    {VehicleFile::GUN_JUMP_MTP, JV_BREAK_C - VEHICLE_MOTION_BASE, WalkerModel::MOTION_IDLE},
    {VehicleFile::GUN_JUMP_MTP, JV_JUMP_A - VEHICLE_MOTION_BASE, WalkerModel::MOTION_JUMP_B},
    {VehicleFile::GUN_JUMP_MTP, JV_JUMP_B - VEHICLE_MOTION_BASE, WalkerModel::MOTION_JUMP_B},
    {VehicleFile::GUN_JUMP_MTP, JV_JUMP_C - VEHICLE_MOTION_BASE, WalkerModel::MOTION_JUMP_C},
    {VehicleFile::GUN_JUMP_MTP, JV_JUMP_D - VEHICLE_MOTION_BASE, WalkerModel::MOTION_IDLE},
    {VehicleFile::GUN_JUMP_MTP, JV_HOVER - VEHICLE_MOTION_BASE, WalkerModel::MOTION_HOVER},
};

/* The clumps for Kind::Walker. */
static const VehicleModelPartDesc s_walkerParts[4] = {
    {-1, VehicleFile::JV_DFF, VehicleFile::JV_BON, s_bodyMotions, WalkerModel::MOTION_COUNT},
    {1, VehicleFile::JUMP_HLIGHTS_DFF, -1, 0, 0},
    {1, VehicleFile::JUMP_TLIGHTS_DFF, -1, 0, 0},
    {1, VehicleFile::JUMP_WINDSHILD_DFF, -1, 0, 0},
};

static const u32 s_walkerNodeIds[6] = {1, 0xF, 0xE, 1, 0x17, 0x21};

static const VehicleModelDesc s_walkerDesc = {
    /* the clumps and the frames */
    s_walkerParts,
    4,
    s_walkerNodeIds,
    6,
    /* the driver's motions */
    s_motionCommands,
    VehicleFile::GUN_JUMP_MTP,
    VEHICLE_MOTION_BASE,
};

/* The clumps for Kind::WalkerCannon use the same body with other attachments. */
static const VehicleModelPartDesc s_cannonParts[4] = {
    {-1, VehicleFile::CV_DFF, VehicleFile::CV_BON, s_bodyMotions, WalkerModel::MOTION_COUNT},
    {1, VehicleFile::CANON_HLIGHTS_DFF, -1, 0, 0},
    {1, VehicleFile::CANNON_TLIGHTS_DFF, -1, 0, 0},
    {1, VehicleFile::CANNON_WINDSHIELD_DFF, -1, 0, 0},
};

static const u32 s_cannonNodeIds[6] = {1, 0xF, 0xE, 1, 0x17, 0x21};

static const VehicleModelDesc s_cannonDesc = {
    /* the clumps and the frames */
    s_cannonParts,
    4,
    s_cannonNodeIds,
    6,
    /* the driver's motions */
    s_motionCommands,
    VehicleFile::GUN_JUMP_MTP,
    VEHICLE_MOTION_BASE,
};

namespace Vehicle {

/* Vehicle::WalkerModelImpl (class name from the type name of the boost::bind in
 * UpdateJump). It builds the walker's model for the vehicle's kind, plays its motions
 * through a small state machine (m_state selects the handler, m_substate is the handler's step)
 * and keeps the effects attached to the model's frames. Member names are inferred.
 *
 * The object owns m_model and deletes it, so it is not copyable. Nothing here checks that the
 * model's allocation succeeded: the constructor and CreateModel call GetMatrix(0) on the new model
 * at once, and the state handlers, SetState and the show/hide helpers use m_model unchecked. */
class WalkerModelImpl {
  public:
    /* owner must be non-null and outlive the object. Its kind must be Kind::Walker or
     * Kind::WalkerCannon when the model is built. Any other kind gets the walker cannon
     * descriptor. */
    explicit WalkerModelImpl(TVehicleBase *owner);
    ~WalkerModelImpl();

    void Update(float dt);
    /* Calls SetState(state) (behaviour from its body; an out-of-line wrapper that
     * WalkerModel::ChangeState calls). */
    void ChangeState(WalkerModel::State state);
    /* Resets FLAG_BLINKING and shows the model (behaviour from its body). */
    void StopBlink();
    /* Starts state with step 0, stops the effects on frames 4 and 5 and empties the model's
     * motion event callback (behaviour from its body). */
    void SetState(WalkerModel::State state);
    void UpdateState(float dt);
    /* STATE_GROUND: picks MOTION_IDLE, MOTION_WALK or MOTION_MID_RUN from the length of the owner's
     * velocity with hysteresis (to a walk above 0.5, back to idle below 0.099999994, to a run above
     * 50, back to a walk below 30) and blends to it over 15 frames when it changes. */
    void UpdateGround(float dt);
    /* STATE_DAMAGE: plays MOTION_DAMAGE, then returns to STATE_GROUND once the model has moved on
     * to another motion. Steps 200 and 201 (MOTION_DAMAGE_AIR_C) are never set in this file. */
    void UpdateDamage(float dt);
    /* STATE_JUMP: installs OnMotionEvent as the model's motion event callback and plays
     * MOTION_JUMP_A, then moves to step 2, where it stays, once the model has moved on to another
     * motion. */
    void UpdateJump(float dt);
    /* STATE_FALL and STATE_LAND (names inferred): play MOTION_JUMP_C or MOTION_JUMP_D once. The
     * game has no copies of these two: the compiler expanded them in UpdateState (USA (GUPE8P)
     * 0x8020EF10 and 0x8020EF40) and the linker dropped the functions. The North American Xbox
     * release still has them, at 0x2576D0 and 0x2576F0. */
    void UpdateFall(float dt);
    void UpdateLand(float dt);
    /* STATE_HOVER: starts the effects on frames 4 and 5 and plays MOTION_HOVER. */
    void UpdateHover(float dt);
    /* Sets FLAG_JUMP_LAUNCH for MOTION_EVENT_ATTRIBUTE. */
    void OnMotionEvent(MotionEventArgs &args);
    /* Builds the model with the descriptor of the owner's kind, replacing any earlier one, and
     * requests COMMON_EFFECT_VH_ENGINE_VEHICLE on its frame 0. The effect requests (here and in
     * StartEffects) may return empty weak pointers. A started effect keeps a pointer to the model's
     * frame matrix and one to the scale of the owner's m_frameTime, its time-scale source.
     * RequestStop clears the matrix source, but DestroyModel deletes the model first and requests
     * the stops afterwards, so nothing may update the effects in between. The time-scale pointer is
     * not cleared: the effect manager can still read it after the stop request, so that scale must
     * outlive the effects. */
    void CreateModel();
    /* Deletes the model, then requests a stop on each effect that is still live and forgets it
     * (RequestStop clears the effect's matrix source and sets its stop-request flag). */
    void DestroyModel();
    /* Requests COMMON_EFFECT_VH_JET_VEHICLE on the model's frames 4 and 5. */
    void StartEffects();
    /* Requests a stop on each of the two frame effects that is still live and forgets it. */
    void StopEffects();

    /* FLAG_HIDDEN records that the model is hidden. ShowModel (name inferred): when the flag is
     * set, the model's Show sets the render flag of its clumps' atomics
     * (objRpClumpForAllAtomicsToRender), then the flag is reset. HideModel (name inferred): when
     * the flag is clear, Hide clears it (objRpClumpForAllAtomicsToHide), then the flag is set.
     * Neither changes the motion. */
    void ShowModel() {
        if (m_flags.Test(WalkerModel::FLAG_HIDDEN)) {
            m_model->Show();
            m_flags.Reset(WalkerModel::FLAG_HIDDEN);
        }
    }

    void HideModel() {
        if (!m_flags.Test(WalkerModel::FLAG_HIDDEN)) {
            m_model->Hide();
            m_flags.Set(WalkerModel::FLAG_HIDDEN);
        }
    }

    bool IsBlinking() {
        return m_flags.Test(WalkerModel::FLAG_BLINKING);
    }

    void StartBlink() {
        m_flags.Set(WalkerModel::FLAG_BLINKING);
    }

    /* The model is not checked for null here. */
    Matrix34 *GetMatrix(int index) {
        return m_model->GetFrameMatrix(index);
    }

    void SetTransform(const Vector3 *position, const Angle3 *rotation) {
        if (m_model) {
            m_model->SetTransform(position, rotation);
        }
    }

    /* Goes to a step of the state. Matching workaround: an inferred inline member (name inferred),
     * of which no copy is known. UpdateGround stays a call in UpdateState (USA (GUPE8P)
     * 0x8020EEF8) although it is short enough to be expanded like the handlers of STATE_FALL and
     * STATE_LAND, which the compiler does only to a function that contains a call that could be
     * expanded as well. The four changes of the step are one candidate; an inline member around
     * its call of GetMotion would explain it as well. Revisit when a release with a copy turns
     * up. */
    void SetStep(int step) {
        m_substate = step;
    }

    WalkerModel::State GetState() {
        return m_state;
    }

    /* 0x00 */ WalkerModel::State m_state;
    /* 0x04 */ s32 m_substate;
    /* 0x08 */ u8 field_0x08[0xC]; /* not accessed in this file; type unknown */
    /* 0x14 */ VehicleModel *m_model;
    /* 0x18 */ BitSet32 m_flags;
    /* 0x1C */ TVehicleBase *m_owner; /* borrowed */
    /* 0x20 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* 0x28 */ boost::weak_ptr<Effect::System::EffectElement> m_effects[2];

  private:
    /* Not copyable: the object owns m_model (declared only). */
    WalkerModelImpl(const WalkerModelImpl &);
    WalkerModelImpl &operator=(const WalkerModelImpl &);
};
CHECK_SIZEOF(WalkerModelImpl, 0x38);

WalkerModelImpl::WalkerModelImpl(TVehicleBase *owner) : m_model(0), m_flags(), m_owner(owner) {
    CreateModel();
    SetState(WalkerModel::STATE_GROUND);
}

WalkerModelImpl::~WalkerModelImpl() {
    DestroyModel();
}

/* While FLAG_BLINKING is set, the model is shown while the task system's flag is set or bit 0 of
 * g_gameState.clock.frameCount is clear, and hidden otherwise. The motion advances in every
 * case. */
void WalkerModelImpl::Update(float dt) {
    m_flags.Reset(WalkerModel::FLAG_JUMP_LAUNCH);
    if (m_flags.Test(WalkerModel::FLAG_BLINKING)) {
        if (g_tasksPaused || (g_gameState.clock.frameCount & 1) == 0) {
            ShowModel();
        } else {
            HideModel();
        }
    }
    UpdateState(dt);
    if (m_model) {
        m_model->Update(dt);
    }
}

void WalkerModelImpl::ChangeState(WalkerModel::State state) {
    SetState(state);
}

void WalkerModelImpl::StopBlink() {
    m_flags.Reset(WalkerModel::FLAG_BLINKING);
    ShowModel();
}

void WalkerModelImpl::SetState(WalkerModel::State state) {
    m_state = state;
    SetStep(0);
    StopEffects();
    m_model->ClearMotionEventCallback();
}

/* State 2 has no handler. */
void WalkerModelImpl::UpdateState(float dt) {
    switch (m_state) {
    case WalkerModel::STATE_GROUND:
        UpdateGround(dt);
        break;
    case WalkerModel::STATE_DAMAGE:
        UpdateDamage(dt);
        break;
    case WalkerModel::STATE_JUMP:
        UpdateJump(dt);
        break;
    case WalkerModel::STATE_FALL:
        UpdateFall(dt);
        break;
    case WalkerModel::STATE_LAND:
        UpdateLand(dt);
        break;
    case WalkerModel::STATE_HOVER:
        UpdateHover(dt);
        break;
    }
}

void WalkerModelImpl::UpdateGround(float dt) {
    (void)dt;
    int motion = WalkerModel::MOTION_IDLE;
    float speed = m_owner->m_velocity.Length();
    switch (m_substate) {
    case 0:
        motion = WalkerModel::MOTION_IDLE;
        if (speed > 0.5f) {
            SetStep(1);
        }
        break;
    case 1:
        motion = WalkerModel::MOTION_WALK;
        /* The original's literal is 0x3DCCCCCC, one step below 0.1f (0x3DCCCCCD). */
        if (speed < 0.099999994f) {
            SetStep(0);
        }
        if (speed > 50.0f) {
            SetStep(2);
        }
        break;
    case 2:
        motion = WalkerModel::MOTION_MID_RUN;
        if (speed < 30.0f) {
            SetStep(1);
        }
        break;
    }
    if (m_model->GetMotion() != motion) {
        m_model->SetMotion(motion, 15.0f);
    }
}

void WalkerModelImpl::UpdateDamage(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->SetMotion(WalkerModel::MOTION_DAMAGE, 5.0f);
        SetStep(100);
        break;
    case 100:
        if (m_model->GetMotion() != WalkerModel::MOTION_DAMAGE) {
            SetState(WalkerModel::STATE_GROUND);
        }
        break;
    case 200:
        /* Nothing in this file sets step 200 or 201. */
        break;
    case 201:
        if (m_model->GetMotion() != WalkerModel::MOTION_DAMAGE_AIR_C) {
            SetState(WalkerModel::STATE_GROUND);
        }
        break;
    }
}

void WalkerModelImpl::UpdateJump(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->SetMotionEventCallback(
            MotionEventCallback(boost::bind(&WalkerModelImpl::OnMotionEvent, this, _1)));
        m_model->SetMotion(WalkerModel::MOTION_JUMP_A, 5.0f);
        m_substate++;
        break;
    case 1:
        if (m_model->GetMotion() != WalkerModel::MOTION_JUMP_A) {
            m_substate++;
        }
        break;
    case 2:
        /* The last step has nothing to do. */
        break;
    }
}

void WalkerModelImpl::UpdateFall(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->SetMotion(WalkerModel::MOTION_JUMP_C, 30.0f);
        m_substate++;
        break;
    }
}

void WalkerModelImpl::UpdateLand(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->SetMotion(WalkerModel::MOTION_JUMP_D, 0.0f);
        m_substate++;
        break;
    }
}

void WalkerModelImpl::UpdateHover(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        StartEffects();
        m_model->SetMotion(WalkerModel::MOTION_HOVER, 20.0f);
        m_substate++;
        break;
    }
}

void WalkerModelImpl::OnMotionEvent(MotionEventArgs &args) {
    switch (args.eventId) {
    case MOTION_EVENT_ATTRIBUTE:
        m_flags.Set(WalkerModel::FLAG_JUMP_LAUNCH);
        break;
    }
}

void WalkerModelImpl::CreateModel() {
    if (m_model) {
        DestroyModel();
    }
    if (m_owner->GetKind() == Kind::Walker) {
        m_model = new VehicleModel(m_owner, RESOURCE_VEHICLE, &s_walkerDesc);
    } else {
        m_model = new VehicleModel(m_owner, RESOURCE_VEHICLE, &s_cannonDesc);
    }
    m_effect = LaunchEffectFollowingMatrix(EFFECT_LAUNCHER_COMMON, GetMatrix(0),
                                           COMMON_EFFECT_VH_ENGINE_VEHICLE,
                                           &m_owner->GetFrameTime()->scale);
}

void WalkerModelImpl::DestroyModel() {
    if (m_model) {
        delete m_model;
    }
    m_model = 0;
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
        m_effect.reset();
    }
    StopEffects();
}

void WalkerModelImpl::StartEffects() {
    for (int i = 0; i < 2; i++) {
        m_effects[i] = LaunchEffectFollowingMatrix(EFFECT_LAUNCHER_COMMON, GetMatrix(i + 4),
                                                   COMMON_EFFECT_VH_JET_VEHICLE,
                                                   &m_owner->GetFrameTime()->scale);
    }
}

void WalkerModelImpl::StopEffects() {
    for (int i = 0; i < 2; i++) {
        if (!m_effects[i].expired()) {
            m_effects[i].lock()->RequestStop();
            m_effects[i].reset();
        }
    }
}

WalkerModel::WalkerModel(TVehicleBase *vehicle) : m_impl(new WalkerModelImpl(vehicle)) {}

WalkerModel::~WalkerModel() {}

void WalkerModel::ChangeState(State state) {
    m_impl->ChangeState(state);
}

WalkerModel::State WalkerModel::GetState() {
    return m_impl->GetState();
}

void WalkerModel::Update(float dt) {
    m_impl->Update(dt);
}

void WalkerModel::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    m_impl->SetTransform(position, rotation);
}

Matrix34 *WalkerModel::GetFrameMatrix(int index) {
    return m_impl->GetMatrix(index);
}

float WalkerModel::GetMotionFrame() const {
    if (m_impl->m_model) {
        return m_impl->m_model->GetFrame();
    }
    return 0.0f;
}

void WalkerModel::StartBlink() {
    m_impl->StartBlink();
}

void WalkerModel::StopBlink() {
    m_impl->StopBlink();
}

bool WalkerModel::IsBlinking() {
    return m_impl->IsBlinking();
}

void WalkerModel::Hide() {
    m_impl->HideModel();
}

void WalkerModel::Show() {
    m_impl->ShowModel();
}

void WalkerModel::SetMaterialParam(const MaterialParam *parameters) {
    m_impl->m_model->SetMaterialParam(parameters);
}

bool WalkerModel::IsMotionFinished() {
    return m_impl->m_model->IsMotionFinished();
}

BitSet32 *WalkerModel::GetFlags() {
    return &m_impl->m_flags;
}

void WalkerModel::RequestWalkerResources() {
    RequestResourceByIndex(VehicleFile::JV_BON, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::JV_DFF, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::JUMP_HLIGHTS_DFF, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::JUMP_TLIGHTS_DFF, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::JUMP_WINDSHILD_DFF, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::GUN_JUMP_MTP, REQUEST_FILE);
}

void WalkerModel::RequestWalkerCannonResources() {
    RequestResourceByIndex(VehicleFile::JV_BON, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::CV_BON, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::CANNON_BON, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::CV_DFF, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::CANNON_DFF, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::CANON_HLIGHTS_DFF, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::CANNON_TLIGHTS_DFF, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::CANNON_WINDSHIELD_DFF, REQUEST_FILE);
    RequestResourceByIndex(VehicleFile::GUN_JUMP_MTP, REQUEST_FILE);
}

} // namespace Vehicle
