/* Vehicle::BirdBase::BirdModelBase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/BirdBase.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/VehicleModel.h"
#include "Game/UnkResourceKey.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {
namespace BirdBase {

/* Method, flag and member names are inferred from this file and VehicleModel. */
struct BirdModelBase::Impl {
    enum Flag {
        FLAG_HIDDEN = 0,  /* clumps currently hidden via VehicleModel::fn_8022EC90 */
        FLAG_BLINKING = 1 /* toggle visibility every Update */
    };

    /* 0x00 */ State m_state;
    /* 0x04 */ s32 m_substate;
    /* 0x08 */ VehicleModel *m_model;
    /* 0x0C */ UnkBitFlags_80014E04 m_flags;
    /* 0x10 */ BirdBase *m_owner; /* borrowed */

    Impl(BirdBase *owner, const UnkModelDesc_804CD5E4 *desc);
    ~Impl();

    void Update(float dt);
    void ChangeState(State state);
    void StopBlink();
    void UpdateState(float dt);
    void UpdateIdle(float dt);
    void UpdateFly(float dt);
    void UpdateClimb(float dt);
    void UpdateDamage(float dt);
    void CreateModel(const UnkModelDesc_804CD5E4 *desc);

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
        if (m_model != 0) {
            delete m_model;
        }
        m_model = 0;
    }

    void Hide() {
        if (!m_flags.Test(FLAG_HIDDEN)) {
            m_model->fn_8022EC90();
            m_flags.Set(FLAG_HIDDEN);
        }
    }

    void Show() {
        if (m_flags.Test(FLAG_HIDDEN)) {
            m_model->fn_8022EC6C();
            m_flags.Reset(FLAG_HIDDEN);
        }
    }

    void StartBlink() {
        m_flags.Set(FLAG_BLINKING);
    }

    float GetMotionFrame() {
        return m_model->fn_8022EEC4();
    }

    Matrix34 *GetFrameMatrix(int index) {
        return m_model->GetFrameMatrix(index);
    }

    void SetTransform(const Vector3 *position, const UnkRotation3 *rotation) {
        m_model->fn_8022EF78(position, rotation);
    }
};
CHECK_SIZEOF(Vehicle::BirdBase::BirdModelBase::Impl, 0x14);

BirdModelBase::Impl::Impl(BirdBase *owner, const UnkModelDesc_804CD5E4 *desc)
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
    m_model->fn_8022EF54(dt);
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
        m_model->fn_8022EF30(0, 0.0f);
        NextStep();
        break;
    }
}

void BirdModelBase::Impl::UpdateFly(float dt) {
    (void)dt;
    Vector3 up(0.0f, 1.0f, 0.0f);
    float dot = Dot(m_owner->field_0x18.Normalized(), up);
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
        int anim;
        switch (m_substate) {
        case 1:
            anim = 1;
            break;
        case 2:
            anim = 2;
            break;
        case 3:
            anim = 3;
            break;
        }
        m_model->fn_8022EF30(anim, 30.0f);
    }
}

void BirdModelBase::Impl::UpdateClimb(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->fn_8022EF30(2, 30.0f);
        NextStep();
        break;
    }
}

void BirdModelBase::Impl::UpdateDamage(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->fn_8022EF30(4, 0.0f);
        NextStep();
        break;
    case 1:
        if (m_model->fn_8022EC48()) {
            SetState(STATE_FLY);
        }
        break;
    }
}

void BirdModelBase::Impl::CreateModel(const UnkModelDesc_804CD5E4 *desc) {
    if (m_model != 0) {
        DestroyModel();
    }
    m_model = new VehicleModel(m_owner, RESOURCE_VEHICLE, desc);
}

BirdModelBase::BirdModelBase(BirdBase *owner, const UnkModelDesc_804CD5E4 *desc)
    : m_impl(new Impl(owner, desc)) {}

BirdModelBase::~BirdModelBase() {}

void BirdModelBase::Update(float dt) {
    m_impl->Update(dt);
}

void BirdModelBase::ChangeState(State state) {
    m_impl->ChangeState(state);
}

void BirdModelBase::SetTransform(const Vector3 *position, const UnkRotation3 *rotation) {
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

void BirdModelBase::SetMaterialParam(const Unk801A35ACParameters *parameters) {
    m_impl->m_model->fn_8022EC24(parameters);
}

} // namespace BirdBase
} // namespace Vehicle
