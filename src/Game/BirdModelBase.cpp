/* Vehicle::BirdBase::BirdModelBase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/BirdBase.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* Opaque 0x4-byte inner vehicle model wrapper (placeholder name; constructor 0x8022F058,
 * destructor 0x8022EF9C). Its methods forward through a 0x6C-byte inner object at 0x0. */
class UnkModel_8022F058 {
  public:
    UnkModel_8022F058(Vehicle::TVehicleBase *owner, int arg1, const void *desc);
    ~UnkModel_8022F058();

    void fn_8022EC24(int arg0);
    bool fn_8022EC48();
    void fn_8022EC6C();
    void fn_8022EC90();
    float fn_8022EEC4();
    Fn8040Matrix34 *fn_8022EEE8(int index);
    void fn_8022EF30(int anim, float blend);
    void fn_8022EF54(float dt);
    void fn_8022EF78(const Fn8040Vector3 *position, const UnkRotation3 *rotation);

    /* 0x0 */ void *field_0x0;
};
CHECK_SIZEOF(UnkModel_8022F058, 0x4);

namespace Vehicle {
namespace BirdBase {

struct BirdModelBase::Impl {
    /* 0x00 */ s32 m_state;                  /* name inferred */
    /* 0x04 */ s32 m_substate;               /* name inferred */
    /* 0x08 */ UnkModel_8022F058 *m_model;   /* name inferred */
    /* 0x0C */ UnkBitFlags_80014E04 m_flags; /* name inferred */
    /* 0x10 */ BirdBase *m_owner;            /* borrowed, name inferred */

    Impl(BirdBase *owner, const UnkBirdModelDesc_804CD5E4 *desc);
    ~Impl();

    void fn_802C9510(float dt);
    void fn_802C9500(int state);
    void fn_802C94A4();
    void fn_802C9440(float dt);
    void fn_802C93EC(float dt);
    void fn_802C9308(float dt);
    void fn_802C92B4(float dt);
    void fn_802C9230(float dt);
    void fn_802C91BC(const UnkBirdModelDesc_804CD5E4 *desc);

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

    Fn8040Matrix34 *GetMatrix(int index) {
        return m_model->fn_8022EEE8(index);
    }

    void SetTransform(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
        m_model->fn_8022EF78(position, rotation);
    }
};
CHECK_SIZEOF(Vehicle::BirdBase::BirdModelBase::Impl, 0x14);

BirdModelBase::Impl::Impl(BirdBase *owner, const UnkBirdModelDesc_804CD5E4 *desc)
    : m_model(0), m_flags(), m_owner(owner) {
    m_flags.Clear();
    fn_802C91BC(desc);
    m_state = 0;
    m_substate = 0;
}

/* Matching workaround: #pragma auto_inline on keeps boost::checked_delete<BirdModelBase::Impl>
 * out of line in scoped_ptr::~scoped_ptr under -inline noauto (same pattern as AirWingCamera.cpp,
 * PlayerShadowMotionHand.cpp and PlayerShadowTarget.cpp). Revisit if a cleaner inline trigger is
 * found. */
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

void BirdModelBase::Impl::fn_802C9500(int state) {
    m_state = state;
    m_substate = 0;
}

void BirdModelBase::Impl::fn_802C94A4() {
    m_flags.Reset(1);
    DisableFlag0();
}

void BirdModelBase::Impl::fn_802C9440(float dt) {
    switch (m_state) {
    case 0:
        fn_802C93EC(dt);
        break;
    case 1:
        fn_802C9308(dt);
        break;
    case 2:
        fn_802C92B4(dt);
        break;
    case 3:
        fn_802C9230(dt);
        break;
    }
}

void BirdModelBase::Impl::fn_802C93EC(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->fn_8022EF30(0, 0.0f);
        m_substate++;
        break;
    }
}

void BirdModelBase::Impl::fn_802C9308(float dt) {
    (void)dt;
    Fn8040Vector3 up(0.0f, 1.0f, 0.0f);
    float dot = fn_8040CF90(fn_8040CEE8(m_owner->field_0x18), up);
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
        m_substate++;
        break;
    }
}

void BirdModelBase::Impl::fn_802C9230(float dt) {
    (void)dt;
    switch (m_substate) {
    case 0:
        m_model->fn_8022EF30(4, 0.0f);
        m_substate++;
        break;
    case 1:
        if (m_model->fn_8022EC48()) {
            m_state = 1;
            m_substate = 0;
        }
        break;
    }
}

void BirdModelBase::Impl::fn_802C91BC(const UnkBirdModelDesc_804CD5E4 *desc) {
    if (m_model != 0) {
        DestroyModel();
    }
    m_model = new UnkModel_8022F058(m_owner, 3, desc);
}

BirdModelBase::BirdModelBase(BirdBase *owner, const UnkBirdModelDesc_804CD5E4 *desc)
    : m_impl(new Impl(owner, desc)) {}

BirdModelBase::~BirdModelBase() {}

void BirdModelBase::fn_802C9068(float dt) {
    m_impl->fn_802C9510(dt);
}

void BirdModelBase::fn_802C9044(int state) {
    m_impl->fn_802C9500(state);
}

void BirdModelBase::fn_802C9000(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    m_impl->SetTransform(position, rotation);
}

Fn8040Matrix34 *BirdModelBase::fn_802C8FC4(int index) {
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

void BirdModelBase::fn_802C8F14(int arg0) {
    m_impl->m_model->fn_8022EC24(arg0);
}

} // namespace BirdBase
} // namespace Vehicle
