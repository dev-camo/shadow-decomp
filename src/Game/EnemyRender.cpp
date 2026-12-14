/* EnemyRender and EnemyRender::Impl (class names from RTTI in .rodata; file name inferred from
 * the class; USA (GUPE8P) .text 0x802CD21C..0x802CE0F4, 57 functions). Definitions are in reverse
 * address order (-inline deferred).
 *
 * NonMatching in all three regions (GUPE8P, GUPJ8P, GUPP8P):
 * - 56 of 57 functions match 100%; EnemyRender::Impl::fn_802CDF28 (USA 0x802CDF28) is 8/11
 *   instructions (the original saves r3 into r31 across Unk801A35AC::fn_801A3CE4 without reading
 *   r31 afterwards; the reason for the dead save is not recovered).
 * - The compiled object also carries linker-discarded weak template copies absent from the
 *   original object: boost::shared_ptr<EnemyRender> ctors/dtor, boost::detail::shared_count/
 *   sp_counted_base, boost::function1::clear/dtor, std::swap, std::bad_alloc/std::exception
 *   (and their vtables/RTTI), plus Fn8040Vector3 copy ctor. */
#include "Game/EnemyRender.h"

#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "layout_check.h"

class EnemyRender::Impl {
  public:
    Impl() : m_field34(0.0f), m_speedScale(1.0f) {}
    ~Impl() {
        m_motion.fn_801A4AF0();
        m_model.fn_801A3B58();
    }

    Unk801A4430 *fn_802CDE74();
    void fn_802CDE7C(const Fn8040Vector3 &offset);
    void fn_802CDEDC(float dt);
    void fn_802CDF28(int key, const Unk801A35ACDescriptor &parts, _stMtnPlayWork *control);

    /* Matching workaround: inferred inline functions (names inferred). Calling these through
     * boost::shared_ptr<Impl>::operator->() leaves operator->() out of line at -inline level=1
     * (USA 0x802CD448), matching all 12 call sites in EnemyRender. Revisit if the original Impl
     * method names or definitions are recovered. */
    _stMtnPlayWork *GetMotionControl() {
        return fn_802CDE74()->m_control;
    }

    Unk801A4430 *GetMotion() {
        return &m_motion;
    }

    Unk801A35AC *GetModel() {
        return &m_model;
    }

    float GetField34() const {
        return m_field34;
    }

    void SetField34(float value) {
        m_field34 = value;
    }

    void SetRotation(const UnkRotation3 &rotation) {
        m_motion.fn_801A4584(rotation);
    }

    void SetMatrix(const Fn8040Matrix34 &matrix) {
        m_motion.fn_801A4604(matrix);
    }

    void SetPose(const Fn8040Vector3 &position, const UnkRotation3 &rotation) {
        m_motion.fn_801A4640(position, rotation);
    }

    void SetModelPose(const Fn8040Vector3 &position, const UnkRotation3 &rotation) {
        m_model.fn_801A367C(position, rotation);
    }

    void DrawTransform(const Fn8040Matrix34 *transform) {
        m_model.fn_801A39E0(m_field34);
        m_model.fn_801A386C(transform);
    }

    void Draw() {
        m_model.fn_801A39E0(m_field34);
        m_model.fn_801A38E8();
    }

    void InitMotion(unsigned int resourceId, unsigned int firstMotionId) {
        if (resourceId != 0) {
            m_motion.fn_801A4B30(resourceId, firstMotionId, 1);
        }
    }

    /* 0x00 */ Unk801A35AC m_model;
    /* 0x08 */ Unk801A4430 m_motion;
    /* 0x34 */ float m_field34;
    /* 0x38 */ float m_speedScale;
};
CHECK_SIZEOF(EnemyRender::Impl, 0x3C);

/* Residual (NonMatching): 8/11 instructions. The original (USA 0x802CDF28) saves r3 into r31
 * across Unk801A35AC::fn_801A3CE4 without using r31 afterwards; the source construct that kept
 * this live across the call is not recovered. */
void EnemyRender::Impl::fn_802CDF28(int key, const Unk801A35ACDescriptor &parts,
                                    _stMtnPlayWork *control) {
    m_model.fn_801A3CE4(key, parts, control);
}

void EnemyRender::Impl::fn_802CDEDC(float dt) {
    (void)dt;
    m_motion.fn_801A4848(lbl_8057D6A0.field_0xC.field_0x18 * m_speedScale);
    m_motion.fn_801A4934();
}

void EnemyRender::Impl::fn_802CDE7C(const Fn8040Vector3 &offset) {
    Fn8040Vector3 pos;
    m_motion.fn_801A46C0(&pos);
    Fn8040Vector3 next = fn_8040CD74(&offset, &pos);
    m_motion.fn_801A45E0(&next);
}

Unk801A4430 *EnemyRender::Impl::fn_802CDE74() {
    return &m_motion;
}

EnemyRender::EnemyRender() : field_0x0(new Impl()) {}

/* Matching workaround: auto_inline keeps boost::checked_delete<EnemyRender> (USA 0x802CDAB0)
 * out-of-line under boost::checked_deleter<EnemyRender>::operator() (USA 0x802CDA8C); without it
 * checked_delete<EnemyRender> is expanded inline into operator(). */
#pragma auto_inline on
EnemyRender::~EnemyRender() {}
#pragma auto_inline reset

extern "C" boost::shared_ptr<EnemyRender> fn_802CDB08(int key, const Unk801A35ACDescriptor &parts,
                                                      unsigned int resourceId,
                                                      unsigned int firstMotionId) {
    boost::shared_ptr<EnemyRender> render = boost::shared_ptr<EnemyRender>(new EnemyRender());
    if (render.get() != NULL) {
        render->fn_802CD870(key, parts, resourceId, firstMotionId);
        return render;
    }
    return boost::shared_ptr<EnemyRender>();
}

extern "C" boost::shared_ptr<EnemyRender> fn_802CD8E4(int key, const Unk801A35ACDescriptor &parts) {
    boost::shared_ptr<EnemyRender> render = boost::shared_ptr<EnemyRender>(new EnemyRender());
    if (render.get() != NULL) {
        render->fn_802CD848(key, parts);
        return render;
    }
    return boost::shared_ptr<EnemyRender>();
}

void EnemyRender::fn_802CD870(int key, const Unk801A35ACDescriptor &parts, unsigned int resourceId,
                              unsigned int firstMotionId) {
    field_0x0->InitMotion(resourceId, firstMotionId);
    /* The original tests &field_0x0->m_motion against NULL here (USA 0x802CD8B8). */
    Unk801A4430 *motion = &field_0x0->m_motion;
    if (motion != NULL) {
        field_0x0->fn_802CDF28(key, parts, motion->m_control);
    }
}

void EnemyRender::fn_802CD848(int key, const Unk801A35ACDescriptor &parts) {
    field_0x0->fn_802CDF28(key, parts, NULL);
}

void EnemyRender::fn_802CD824(float dt) {
    field_0x0->fn_802CDEDC(dt);
}

void EnemyRender::fn_802CD7E8() {
    field_0x0->Draw();
}

void EnemyRender::fn_802CD7A4(const Fn8040Matrix34 *transform) {
    field_0x0->DrawTransform(transform);
}

void EnemyRender::fn_802CD768(const Fn8040Vector3 &position, const UnkRotation3 &rotation) {
    field_0x0->SetModelPose(position, rotation);
}

void EnemyRender::fn_802CD728(const Fn8040Vector3 &position, const UnkRotation3 &rotation) {
    field_0x0->SetPose(position, rotation);
}

void EnemyRender::fn_802CD6F0(const Fn8040Matrix34 &matrix) {
    field_0x0->SetMatrix(matrix);
}

void EnemyRender::fn_802CD6B8(const UnkRotation3 &rotation) {
    field_0x0->SetRotation(rotation);
}

void EnemyRender::fn_802CD68C(unsigned short motionId, float blendFrames) {
    field_0x0->m_motion.fn_801A4898(motionId, 0, blendFrames);
}

void EnemyRender::fn_802CD668(const Fn8040Vector3 &offset) {
    field_0x0->fn_802CDE7C(offset);
}

void EnemyRender::fn_802CD638(float arg0) {
    field_0x0->SetField34(arg0);
}

float EnemyRender::fn_802CD614() {
    return field_0x0->GetField34();
}

void EnemyRender::fn_802CD5F0() const {
    field_0x0->m_model.fn_801A3AFC();
}

void EnemyRender::fn_802CD5CC() const {
    field_0x0->m_model.fn_801A3AA0();
}

Unk801A35AC *EnemyRender::fn_802CD5AC() {
    return field_0x0->GetModel();
}

Unk801A4430 *EnemyRender::fn_802CD588() {
    return field_0x0->GetMotion();
}

Fn8040Matrix34 *EnemyRender::fn_802CD560(int frameId) {
    return field_0x0->m_motion.fn_801A46E4(frameId);
}

Fn8040Vector3 EnemyRender::fn_802CD508(int frameId) {
    Fn8040Matrix34 *mat = fn_802CD560(frameId);
    if (mat != NULL) {
        return fn_8040FB08(mat);
    }
    return lbl_805E07A0;
}

Fn8040Vector3 EnemyRender::fn_802CD4AC() {
    Fn8040Vector3 v(lbl_805E07A0);
    field_0x0->m_motion.fn_801A469C(&v);
    return v;
}

Fn8040Vector3 EnemyRender::fn_802CD450() {
    Fn8040Vector3 v(lbl_805E07A0);
    field_0x0->m_motion.fn_801A46C0(&v);
    return v;
}

_stMtnPlayWork *EnemyRender::fn_802CD420() {
    return field_0x0->GetMotionControl();
}

void EnemyRender::fn_802CD270(const boost::function1<void, EnemyMotionEventArg &> &callback) {
    field_0x0->m_motion.m_callback = callback;
}

void EnemyRender::fn_802CD228() {
    field_0x0->m_motion.m_callback.Clear();
}

void EnemyRender::fn_802CD21C(float value) {
    field_0x0->m_speedScale = value;
}
