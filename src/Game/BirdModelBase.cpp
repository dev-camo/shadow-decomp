/* Vehicle::BirdBase::BirdModelBase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/BirdBase.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkModel_8022F058.h"
#include "Game/UnkResourceKey.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Vehicle {
namespace BirdBase {

struct BirdModelBase::Impl {
    /* 0x00 */ State m_state;                /* name inferred */
    /* 0x04 */ s32 m_substate;               /* name inferred */
    /* 0x08 */ UnkModel_8022F058 *m_model;   /* name inferred */
    /* 0x0C */ UnkBitFlags_80014E04 m_flags; /* name inferred */
    /* 0x10 */ BirdBase *m_owner;            /* borrowed, name inferred */

    Impl(BirdBase *owner, const UnkModelDesc_804CD5E4 *desc);
    ~Impl();

    void fn_802C9510(float dt);
    void fn_802C9500(State state);
    void fn_802C94A4();
    void fn_802C9440(float dt);
    void fn_802C93EC(float dt);
    void fn_802C9308(float dt);
    void fn_802C92B4(float dt);
    void fn_802C9230(float dt);
    void fn_802C91BC(const UnkModelDesc_804CD5E4 *desc);

    /* SetState stores a state and restarts its steps, NextStep goes on to the next step.
     * Matching workaround: both are inferred inline members (names inferred). The original calls
     * fn_802C9500 (USA (GUPE8P) 0x802C9054) and the state functions fn_802C93EC, fn_802C92B4 and
     * fn_802C9230 (0x802C9478, 0x802C9488 and 0x802C9490), although the compiler expands functions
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

    void EnableFlag0() {
        if (!m_flags.Test(0)) {
            m_model->fn_8022EC90();
            m_flags.Set(0);
        }
    }

    void DisableFlag0() {
        if (m_flags.Test(0)) {
            m_model->fn_8022EC6C();
            m_flags.Reset(0);
        }
    }

    void SetFlag1() {
        m_flags.Set(1);
    }

    float GetFloat() {
        return m_model->fn_8022EEC4();
    }

    Matrix34 *GetMatrix(int index) {
        return m_model->fn_8022EEE8(index);
    }

    void SetTransform(const Vector3 *position, const UnkRotation3 *rotation) {
        m_model->fn_8022EF78(position, rotation);
    }
};
CHECK_SIZEOF(Vehicle::BirdBase::BirdModelBase::Impl, 0x14);

BirdModelBase::Impl::Impl(BirdBase *owner, const UnkModelDesc_804CD5E4 *desc)
    : m_model(0), m_flags(), m_owner(owner) {
    m_flags.Clear();
    fn_802C91BC(desc);
    SetState(STATE_IDLE);
}

/* Matching workaround: #pragma auto_inline on keeps boost::checked_delete<BirdModelBase::Impl> out
 * of line in scoped_ptr::~scoped_ptr under -inline noauto. Revisit when this file leaves
 * cflags_game_noauto. */
#pragma auto_inline on
BirdModelBase::Impl::~Impl() {
    DestroyModel();
}
#pragma auto_inline reset

void BirdModelBase::Impl::fn_802C9510(float dt) {
    if (m_flags.Test(1)) {
        if (m_flags.Test(0)) {
            DisableFlag0();
        } else {
            EnableFlag0();
        }
    }
    fn_802C9440(dt);
    m_model->fn_8022EF54(dt);
}

void BirdModelBase::Impl::fn_802C9500(State state) {
    SetState(state);
}

void BirdModelBase::Impl::fn_802C94A4() {
    m_flags.Reset(1);
    DisableFlag0();
}

void BirdModelBase::Impl::fn_802C9440(float dt) {
    switch (m_state) {
    case STATE_IDLE:
        fn_802C93EC(dt);
        break;
    case STATE_FLY:
        fn_802C9308(dt);
        break;
    case STATE_CLIMB:
        fn_802C92B4(dt);
        break;
    case STATE_DAMAGE:
        fn_802C9230(dt);
        break;
    }
}

void BirdModelBase::Impl::fn_802C93EC(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->fn_8022EF30(0, 0.0f);
        NextStep();
        break;
    }
}

void BirdModelBase::Impl::fn_802C9308(float dt) {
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

void BirdModelBase::Impl::fn_802C92B4(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->fn_8022EF30(2, 30.0f);
        NextStep();
        break;
    }
}

void BirdModelBase::Impl::fn_802C9230(float dt) {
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

void BirdModelBase::Impl::fn_802C91BC(const UnkModelDesc_804CD5E4 *desc) {
    if (m_model != 0) {
        DestroyModel();
    }
    m_model = new UnkModel_8022F058(m_owner, RESOURCE_VEHICLE, desc);
}

BirdModelBase::BirdModelBase(BirdBase *owner, const UnkModelDesc_804CD5E4 *desc)
    : m_impl(new Impl(owner, desc)) {}

BirdModelBase::~BirdModelBase() {}

void BirdModelBase::fn_802C9068(float dt) {
    m_impl->fn_802C9510(dt);
}

void BirdModelBase::fn_802C9044(State state) {
    m_impl->fn_802C9500(state);
}

void BirdModelBase::fn_802C9000(const Vector3 *position, const UnkRotation3 *rotation) {
    m_impl->SetTransform(position, rotation);
}

Matrix34 *BirdModelBase::fn_802C8FC4(int index) {
    return m_impl->GetMatrix(index);
}

float BirdModelBase::fn_802C8F98() {
    return m_impl->GetFloat();
}

void BirdModelBase::fn_802C8F60() {
    m_impl->SetFlag1();
}

void BirdModelBase::fn_802C8F3C() {
    m_impl->fn_802C94A4();
}

void BirdModelBase::fn_802C8F14(const Unk801A35ACParameters *parameters) {
    m_impl->m_model->fn_8022EC24(parameters);
}

} // namespace BirdBase
} // namespace Vehicle
