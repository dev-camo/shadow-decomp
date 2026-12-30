/* Vehicle::WalkerModel and Vehicle::WalkerModelImpl, the model of the walker vehicles (file name
 * inferred from the class names). Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/WalkerModel.h"

#include "Game/CommonEffectId.h"
#include "Game/EffectElement.h"
#include "Game/EffectLauncher.h"
#include "Game/TVehicleBase.h"
#include "Game/Task.h"
#include "Game/BitSet.h"
#include "Game/GameState.h"
#include "Game/VehicleFile.h"
#include "Game/VehicleModel.h"
#include "Game/ResourceKey.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The motion commands that both descriptors share, one entry per motion (table names inferred). */
static const ExternalMotion s_motionCommands[16] = {
    {0x99, 0x7B, 0x8A}, {0xA0, 0x82, 0x91}, {0x9E, 0x80, 0x8F}, {0x9F, 0x81, 0x90},
    {0x95, 0x77, 0x86}, {0x96, 0x78, 0x87}, {0x97, 0x79, 0x88}, {0x98, 0x7A, 0x89},
    {0x92, 0x74, 0x83}, {0x93, 0x75, 0x84}, {0x94, 0x76, 0x85}, {0x9A, 0x7C, 0x8B},
    {0x9B, 0x7D, 0x8C}, {0x9C, 0x7E, 0x8D}, {0x9D, 0x7F, 0x8E}, {0x99, 0x7B, 0x8A},
};

/* The motions of the body clump, which both descriptors share. */
static const VehicleModelMotionDesc s_bodyMotions[16] = {
    {VehicleFile::GUN_JUMP_MTP, 0x8, 0},   {VehicleFile::GUN_JUMP_MTP, 0xF, 1},
    {VehicleFile::GUN_JUMP_MTP, 0xD, 2},   {VehicleFile::GUN_JUMP_MTP, 0xE, 3},
    {VehicleFile::GUN_JUMP_MTP, 0x3, 0},   {VehicleFile::GUN_JUMP_MTP, 0x4, 6},
    {VehicleFile::GUN_JUMP_MTP, 0x5, 6},   {VehicleFile::GUN_JUMP_MTP, 0x6, 0},
    {VehicleFile::GUN_JUMP_MTP, 0x0, 9},   {VehicleFile::GUN_JUMP_MTP, 0x1, 9},
    {VehicleFile::GUN_JUMP_MTP, 0x2, 0},   {VehicleFile::GUN_JUMP_MTP, 0x9, 0xC},
    {VehicleFile::GUN_JUMP_MTP, 0xA, 0xC}, {VehicleFile::GUN_JUMP_MTP, 0xB, 0xD},
    {VehicleFile::GUN_JUMP_MTP, 0xC, 0},   {VehicleFile::GUN_JUMP_MTP, 0x7, 0xF},
};

/* The clumps for Kind::Walker. */
static const VehicleModelPartDesc s_walkerParts[4] = {
    {-1, VehicleFile::JV_DFF, VehicleFile::JV_BON, s_bodyMotions, 16},
    {1, VehicleFile::JUMP_HLIGHTS_DFF, -1, 0, 0},
    {1, VehicleFile::JUMP_TLIGHTS_DFF, -1, 0, 0},
    {1, VehicleFile::JUMP_WINDSHILD_DFF, -1, 0, 0},
};

static const u32 s_walkerNodeIds[6] = {1, 0xF, 0xE, 1, 0x17, 0x21};

static const VehicleModelDesc s_walkerDesc = {
    s_walkerParts, 4, s_walkerNodeIds, 6, s_motionCommands, VehicleFile::GUN_JUMP_MTP, 0x64,
};

/* The clumps for Kind::WalkerCannon use the same body with other attachments. */
static const VehicleModelPartDesc s_cannonParts[4] = {
    {-1, VehicleFile::CV_DFF, VehicleFile::CV_BON, s_bodyMotions, 16},
    {1, VehicleFile::CANON_HLIGHTS_DFF, -1, 0, 0},
    {1, VehicleFile::CANNON_TLIGHTS_DFF, -1, 0, 0},
    {1, VehicleFile::CANNON_WINDSHIELD_DFF, -1, 0, 0},
};

static const u32 s_cannonNodeIds[6] = {1, 0xF, 0xE, 1, 0x17, 0x21};

static const VehicleModelDesc s_cannonDesc = {
    s_cannonParts, 4, s_cannonNodeIds, 6, s_motionCommands, VehicleFile::GUN_JUMP_MTP, 0x64,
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
    /* STATE_GROUND: picks motion 0, 1 or 2 from the length of the owner's velocity with hysteresis
     * (to 1 above 0.5, back to 0 below 0.099999994, to 2 above 50, back to 1 below 30) and blends
     * to it over 15 frames when it changes. */
    void UpdateGround(float dt);
    /* STATE_DAMAGE: plays motion 4, then returns to STATE_GROUND once the model has moved on to
     * another motion. Steps 200 and 201 (motion 7) are never set in this file. */
    void UpdateDamage(float dt);
    /* STATE_JUMP: installs OnMotionEvent as the model's motion event callback and plays motion
     * 11, then moves to step 2, where it stays, once the model has moved on to another motion. */
    void UpdateJump(float dt);
    /* STATE_FALL and STATE_LAND (names inferred): play motion 13 or 14 once. The game has no
     * copies of these two: the compiler expanded them in UpdateState (USA (GUPE8P) 0x8020EF10 and
     * 0x8020EF40) and the linker dropped the functions. The North American Xbox release still has
     * them, at 0x2576D0 and 0x2576F0. */
    void UpdateFall(float dt);
    void UpdateLand(float dt);
    /* STATE_HOVER: starts the effects on frames 4 and 5 and plays motion 15. */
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
        if (m_model != 0) {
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
    if (m_model != 0) {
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
    int motion = 0;
    float speed = m_owner->m_velocity.Length();
    switch (m_substate) {
    case 0:
        motion = 0;
        if (speed > 0.5f) {
            SetStep(1);
        }
        break;
    case 1:
        motion = 1;
        /* The original's literal is 0x3DCCCCCC, one step below 0.1f (0x3DCCCCCD). */
        if (speed < 0.099999994f) {
            SetStep(0);
        }
        if (speed > 50.0f) {
            SetStep(2);
        }
        break;
    case 2:
        motion = 2;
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
        m_model->SetMotion(4, 5.0f);
        SetStep(100);
        break;
    case 100:
        if (m_model->GetMotion() != 4) {
            SetState(WalkerModel::STATE_GROUND);
        }
        break;
    case 200:
        /* Nothing in this file sets step 200 or 201. */
        break;
    case 201:
        if (m_model->GetMotion() != 7) {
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
        m_model->SetMotion(11, 5.0f);
        m_substate++;
        break;
    case 1:
        if (m_model->GetMotion() != 11) {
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
        m_model->SetMotion(13, 30.0f);
        m_substate++;
        break;
    }
}

void WalkerModelImpl::UpdateLand(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->SetMotion(14, 0.0f);
        m_substate++;
        break;
    }
}

void WalkerModelImpl::UpdateHover(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        StartEffects();
        m_model->SetMotion(15, 20.0f);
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
    if (m_model != 0) {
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
    if (m_model != 0) {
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
    if (m_impl->m_model != 0) {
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
