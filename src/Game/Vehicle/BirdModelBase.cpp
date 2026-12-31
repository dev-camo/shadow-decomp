/* Vehicle::BirdBase::BirdModelBase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Vehicle/BirdBase.h"
#include "Game/Vehicle/TVehicleBase.h"
#include "Game/System/BitSet.h"
#include "Game/Vehicle/VehicleModel.h"
#include "Game/Resource/ResourceKey.h"
#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {
namespace BirdBase {

/* Method, flag and member names are inferred from this file and VehicleModel. */
struct BirdModelBase::Impl {
    enum Flag {
        FLAG_HIDDEN = 0,  /* clumps currently hidden via VehicleModel::Hide */
        FLAG_BLINKING = 1 /* toggle visibility every Update */
    };

    /* 0x00 */ State m_state;
    /* 0x04 */ s32 m_substate;
    /* 0x08 */ VehicleModel *m_model;
    /* 0x0C */ BitSet32 m_flags;
    /* 0x10 */ BirdBase *m_owner; /* borrowed */

    Impl(BirdBase *owner, const VehicleModelDesc *desc);
    ~Impl();

    void Update(float dt);
    void ChangeState(State state);
    void StopBlink();
    void UpdateState(float dt);
    void UpdateIdle(float dt);
    void UpdateFly(float dt);
    void UpdateClimb(float dt);
    void UpdateDamage(float dt);
    void CreateModel(const VehicleModelDesc *desc);

    /* SetState stores a state and restarts its steps, NextStep goes on to the next step.
     * Matching workaround: both are inferred inline members (names inferred). The original calls
     * ChangeState (USA (GUPE8P) 0x802C9054) and the state functions UpdateIdle, UpdateClimb and
     * UpdateDamage (0x802C9478, 0x802C9488 and 0x802C9490), although the compiler expands functions
     * of that size unless they contain a call that could be expanded as well. Revisit when a
     * release with copies turns up. */
    void SetState(State state) {
        m_state = state;
        m_substate = 0;
    }

    void NextStep() {
        m_substate++;
    }

    void DestroyModel() {
        if (m_model) {
            delete m_model;
        }
        m_model = 0;
    }

    void Hide() {
        if (!m_flags.Test(FLAG_HIDDEN)) {
            m_model->Hide();
            m_flags.Set(FLAG_HIDDEN);
        }
    }

    void Show() {
        if (m_flags.Test(FLAG_HIDDEN)) {
            m_model->Show();
            m_flags.Reset(FLAG_HIDDEN);
        }
    }

    void StartBlink() {
        m_flags.Set(FLAG_BLINKING);
    }

    float GetMotionFrame() {
        return m_model->GetFrame();
    }

    Matrix34 *GetFrameMatrix(int index) {
        return m_model->GetFrameMatrix(index);
    }

    void SetTransform(const Vector3 *position, const Angle3 *rotation) {
        m_model->SetTransform(position, rotation);
    }
};
CHECK_SIZEOF(Vehicle::BirdBase::BirdModelBase::Impl, 0x14);

BirdModelBase::Impl::Impl(BirdBase *owner, const VehicleModelDesc *desc)
    : m_model(0), m_flags(), m_owner(owner) {
    m_flags.Clear();
    CreateModel(desc);
    SetState(STATE_IDLE);
}

BirdModelBase::Impl::~Impl() {
    DestroyModel();
}

void BirdModelBase::Impl::Update(float dt) {
    if (m_flags.Test(FLAG_BLINKING)) {
        if (m_flags.Test(FLAG_HIDDEN)) {
            Show();
        } else {
            Hide();
        }
    }
    UpdateState(dt);
    m_model->Update(dt);
}

void BirdModelBase::Impl::ChangeState(State state) {
    SetState(state);
}

void BirdModelBase::Impl::StopBlink() {
    m_flags.Reset(FLAG_BLINKING);
    Show();
}

void BirdModelBase::Impl::UpdateState(float dt) {
    switch (m_state) {
    case STATE_IDLE:
        UpdateIdle(dt);
        break;
    case STATE_FLY:
        UpdateFly(dt);
        break;
    case STATE_CLIMB:
        UpdateClimb(dt);
        break;
    case STATE_DAMAGE:
        UpdateDamage(dt);
        break;
    }
}

void BirdModelBase::Impl::UpdateIdle(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->SetMotion(MOTION_IDLE, 0.0f);
        NextStep();
        break;
    }
}

void BirdModelBase::Impl::UpdateFly(float dt) {
    (void)dt;
    Vector3 up(0.0f, 1.0f, 0.0f);
    float dot = Dot(m_owner->m_velocity.Normalized(), up);
    int substate;
    if (dot > 0.259f) {
        substate = 2;
    } else if (dot >= -0.259f) {
        substate = 1;
    } else {
        substate = 3;
    }
    if (m_substate != substate) {
        m_substate = substate;
        Motion motion;
        switch (m_substate) {
        case 1:
            motion = MOTION_FLY;
            break;
        case 2:
            motion = MOTION_CLIMB;
            break;
        case 3:
            motion = MOTION_DIVE;
            break;
        }
        m_model->SetMotion(motion, 30.0f);
    }
}

void BirdModelBase::Impl::UpdateClimb(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->SetMotion(MOTION_CLIMB, 30.0f);
        NextStep();
        break;
    }
}

void BirdModelBase::Impl::UpdateDamage(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->SetMotion(MOTION_DAMAGE, 0.0f);
        NextStep();
        break;
    case 1:
        if (m_model->IsMotionFinished()) {
            SetState(STATE_FLY);
        }
        break;
    }
}

void BirdModelBase::Impl::CreateModel(const VehicleModelDesc *desc) {
    if (m_model) {
        DestroyModel();
    }
    m_model = new VehicleModel(m_owner, RESOURCE_VEHICLE, desc);
}

BirdModelBase::BirdModelBase(BirdBase *owner, const VehicleModelDesc *desc)
    : m_impl(new Impl(owner, desc)) {}

BirdModelBase::~BirdModelBase() {}

void BirdModelBase::Update(float dt) {
    m_impl->Update(dt);
}

void BirdModelBase::ChangeState(State state) {
    m_impl->ChangeState(state);
}

void BirdModelBase::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    m_impl->SetTransform(position, rotation);
}

Matrix34 *BirdModelBase::GetFrameMatrix(int index) {
    return m_impl->GetFrameMatrix(index);
}

float BirdModelBase::GetMotionFrame() {
    return m_impl->GetMotionFrame();
}

void BirdModelBase::StartBlink() {
    m_impl->StartBlink();
}

void BirdModelBase::StopBlink() {
    m_impl->StopBlink();
}

void BirdModelBase::SetMaterialParam(const MaterialParam *parameters) {
    m_impl->m_model->SetMaterialParam(parameters);
}

} // namespace BirdBase
} // namespace Vehicle
