/* EnemyRender and EnemyRender::Impl (class names from RTTI in .rodata; file name inferred from
 * the class; USA (GUPE8P) .text 0x802CD21C..0x802CE0F4, 57 functions). Definitions are in reverse
 * address order (-inline deferred). */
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

    /* A member function of the original (USA 0x802CDE74, name inferred). fn_802CD588 expands it,
     * and fn_802CD420, which asks its result for the control at once, calls it. */
    Unk801A4430 *GetMotion();
    void fn_802CDE7C(const Vector3 &offset);
    void fn_802CDEDC(float dt);
    void fn_802CDF28(int key, const Unk801A35ACDescriptor &parts, _stMtnPlayWork *control);

    /* Matching workaround: inferred inline functions (names inferred). Calling these through
     * boost::shared_ptr<Impl>::operator->() leaves operator->() out of line at -inline level=1
     * (USA 0x802CD448), as in the original's calls from EnemyRender. Revisit if the original Impl
     * method names or definitions are recovered. */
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

    void SetMatrix(const Matrix34 &matrix) {
        m_motion.fn_801A4604(matrix);
    }

    void SetPose(const Vector3 &position, const UnkRotation3 &rotation) {
        m_motion.fn_801A4640(position, rotation);
    }

    void SetModelPose(const Vector3 &position, const UnkRotation3 &rotation) {
        m_model.fn_801A367C(position, rotation);
    }

    void DrawTransform(const Matrix34 *transform) {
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

/* Setting m_field34 to its own value changes nothing. The PS2 release (SLUS-21261) has the load and
 * the store (0x5B4B84); on the GameCube only the object pointer saved for them is left. */
void EnemyRender::Impl::fn_802CDF28(int key, const Unk801A35ACDescriptor &parts,
                                    _stMtnPlayWork *control) {
    m_model.fn_801A3CE4(key, parts, control);
    SetField34(m_field34);
}

void EnemyRender::Impl::fn_802CDEDC(float dt) {
    (void)dt;
    GetMotion()->fn_801A4848(lbl_8057D6A0.field_0xC.field_0x18 * m_speedScale);
    GetMotion()->fn_801A4934();
}

void EnemyRender::Impl::fn_802CDE7C(const Vector3 &offset) {
    Vector3 pos;
    GetMotion()->fn_801A46C0(&pos);
    Vector3 next = offset - pos;
    GetMotion()->fn_801A45E0(&next);
}

Unk801A4430 *EnemyRender::Impl::GetMotion() {
    return &m_motion;
}

EnemyRender::EnemyRender() : field_0x0(new Impl()) {}

EnemyRender::~EnemyRender() {}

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
    /* The original tests the motion against NULL here (USA 0x802CD8B8). */
    Unk801A4430 *motion = field_0x0->GetMotion();
    if (motion != NULL) {
        field_0x0->fn_802CDF28(key, parts, motion->GetControl());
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

void EnemyRender::fn_802CD7A4(const Matrix34 *transform) {
    field_0x0->DrawTransform(transform);
}

void EnemyRender::fn_802CD768(const Vector3 &position, const UnkRotation3 &rotation) {
    field_0x0->SetModelPose(position, rotation);
}

void EnemyRender::fn_802CD728(const Vector3 &position, const UnkRotation3 &rotation) {
    field_0x0->SetPose(position, rotation);
}

void EnemyRender::fn_802CD6F0(const Matrix34 &matrix) {
    field_0x0->SetMatrix(matrix);
}

void EnemyRender::fn_802CD6B8(const UnkRotation3 &rotation) {
    field_0x0->SetRotation(rotation);
}

void EnemyRender::fn_802CD68C(unsigned short motionId, float blendFrames) {
    field_0x0->GetMotion()->fn_801A4898(motionId, ST_MTN_BLEND_TYPE_TRANS, blendFrames);
}

void EnemyRender::fn_802CD668(const Vector3 &offset) {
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

Matrix34 *EnemyRender::fn_802CD560(int frameId) {
    return field_0x0->GetMotion()->fn_801A46E4(frameId);
}

Vector3 EnemyRender::fn_802CD508(int frameId) {
    Matrix34 *mat = fn_802CD560(frameId);
    if (mat != NULL) {
        return fn_8040FB08(mat);
    }
    return lbl_805E07A0;
}

Vector3 EnemyRender::fn_802CD4AC() {
    Vector3 v(lbl_805E07A0);
    field_0x0->GetMotion()->fn_801A469C(&v);
    return v;
}

Vector3 EnemyRender::fn_802CD450() {
    Vector3 v(lbl_805E07A0);
    field_0x0->GetMotion()->fn_801A46C0(&v);
    return v;
}

_stMtnPlayWork *EnemyRender::fn_802CD420() {
    return field_0x0->GetMotion()->GetControl();
}

void EnemyRender::fn_802CD270(const boost::function1<void, EnemyMotionEventArg &> &callback) {
    field_0x0->GetMotion()->m_callback = callback;
}

void EnemyRender::fn_802CD228() {
    field_0x0->GetMotion()->m_callback.Clear();
}

void EnemyRender::fn_802CD21C(float value) {
    field_0x0->m_speedScale = value;
}
