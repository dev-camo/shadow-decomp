/* EnemyRender and EnemyRender::Impl (class names from RTTI in .rodata; file name inferred from
 * the class; USA (GUPE8P) .text 0x802CD21C..0x802CE0F4, 57 functions). Definitions are in reverse
 * address order (-inline deferred). */
#include "Game/EnemyRender.h"

#include "Game/GameState.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "layout_check.h"

class EnemyRender::Impl {
  public:
    Impl() : m_alpha(0.0f), m_speedScale(1.0f) {}
    ~Impl() {
        m_motion.fn_801A4AF0();
        m_model.fn_801A3B58();
    }

    /* A member function of the original (USA 0x802CDE74, name inferred). GetMotion expands it,
     * and GetPlayWork, which asks its result for the control at once, calls it. */
    Unk801A4430 *GetMotion();
    void SetPosition(const Vector3 &position);
    void UpdateMotion(float dt);
    void InitModel(int key, const Unk801A35ACDescriptor &parts, _stMtnPlayWork *control);

    /* Matching workaround: inferred inline functions (names inferred). Calling these through
     * boost::shared_ptr<Impl>::operator->() leaves operator->() out of line at -inline level=1
     * (USA 0x802CD448), as in the original's calls from EnemyRender. Revisit if the original Impl
     * method names or definitions are recovered. */
    Unk801A35AC *GetModel() {
        return &m_model;
    }

    float GetAlpha() const {
        return m_alpha;
    }

    void SetAlpha(float alpha) {
        m_alpha = alpha;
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

    void UpdateModel(const Matrix34 *transform) {
        m_model.fn_801A39E0(m_alpha);
        m_model.fn_801A386C(transform);
    }

    void UpdateModel() {
        m_model.fn_801A39E0(m_alpha);
        m_model.fn_801A38E8();
    }

    void InitMotion(unsigned int boneId, unsigned int firstMotionId) {
        if (boneId != 0) {
            m_motion.fn_801A4B30(boneId, firstMotionId, 1);
        }
    }

    /* 0x00 */ Unk801A35AC m_model;
    /* 0x08 */ Unk801A4430 m_motion;
    /* 0x34 */ float m_alpha;
    /* 0x38 */ float m_speedScale;
};
CHECK_SIZEOF(EnemyRender::Impl, 0x3C);

/* Setting m_alpha to its own value changes nothing. The PS2 release (SLUS-21261) has the load and
 * the store (0x5B4B84); on the GameCube only the object pointer saved for them is left. */
void EnemyRender::Impl::InitModel(int key, const Unk801A35ACDescriptor &parts,
                                  _stMtnPlayWork *control) {
    m_model.fn_801A3CE4(key, parts, control);
    SetAlpha(m_alpha);
}

void EnemyRender::Impl::UpdateMotion(float dt) {
    (void)dt;
    GetMotion()->fn_801A4848(g_gameState.frameTime.characterTimeScale * m_speedScale);
    GetMotion()->fn_801A4934();
}

void EnemyRender::Impl::SetPosition(const Vector3 &position) {
    Vector3 pos;
    GetMotion()->fn_801A46C0(&pos);
    Vector3 delta = position - pos;
    GetMotion()->fn_801A45E0(&delta);
}

Unk801A4430 *EnemyRender::Impl::GetMotion() {
    return &m_motion;
}

EnemyRender::EnemyRender() : m_impl(new Impl()) {}

EnemyRender::~EnemyRender() {}

boost::shared_ptr<EnemyRender> EnemyRender::Create(int key, const Unk801A35ACDescriptor &parts,
                                                   unsigned int boneId,
                                                   unsigned int firstMotionId) {
    boost::shared_ptr<EnemyRender> render = boost::shared_ptr<EnemyRender>(new EnemyRender());
    if (render.get() != NULL) {
        render->Init(key, parts, boneId, firstMotionId);
        return render;
    }
    return boost::shared_ptr<EnemyRender>();
}

boost::shared_ptr<EnemyRender> EnemyRender::Create(int key, const Unk801A35ACDescriptor &parts) {
    boost::shared_ptr<EnemyRender> render = boost::shared_ptr<EnemyRender>(new EnemyRender());
    if (render.get() != NULL) {
        render->Init(key, parts);
        return render;
    }
    return boost::shared_ptr<EnemyRender>();
}

void EnemyRender::Init(int key, const Unk801A35ACDescriptor &parts, unsigned int boneId,
                       unsigned int firstMotionId) {
    m_impl->InitMotion(boneId, firstMotionId);
    /* The original tests the motion against NULL here (USA 0x802CD8B8). */
    Unk801A4430 *motion = m_impl->GetMotion();
    if (motion != NULL) {
        m_impl->InitModel(key, parts, motion->GetControl());
    }
}

void EnemyRender::Init(int key, const Unk801A35ACDescriptor &parts) {
    m_impl->InitModel(key, parts, NULL);
}

void EnemyRender::UpdateMotion(float dt) {
    m_impl->UpdateMotion(dt);
}

void EnemyRender::UpdateModel() {
    m_impl->UpdateModel();
}

void EnemyRender::UpdateModel(const Matrix34 *transform) {
    m_impl->UpdateModel(transform);
}

void EnemyRender::SetModelPose(const Vector3 &position, const UnkRotation3 &rotation) {
    m_impl->SetModelPose(position, rotation);
}

void EnemyRender::SetPose(const Vector3 &position, const UnkRotation3 &rotation) {
    m_impl->SetPose(position, rotation);
}

void EnemyRender::SetMatrix(const Matrix34 &matrix) {
    m_impl->SetMatrix(matrix);
}

void EnemyRender::SetRotation(const UnkRotation3 &rotation) {
    m_impl->SetRotation(rotation);
}

void EnemyRender::PlayMotion(unsigned short motionId, float blendFrames) {
    m_impl->GetMotion()->fn_801A4898(motionId, ST_MTN_BLEND_TYPE_TRANS, blendFrames);
}

void EnemyRender::SetPosition(const Vector3 &position) {
    m_impl->SetPosition(position);
}

void EnemyRender::SetAlpha(float alpha) {
    m_impl->SetAlpha(alpha);
}

float EnemyRender::GetAlpha() {
    return m_impl->GetAlpha();
}

void EnemyRender::Show() const {
    m_impl->m_model.fn_801A3AFC();
}

void EnemyRender::Hide() const {
    m_impl->m_model.fn_801A3AA0();
}

Unk801A35AC *EnemyRender::GetModel() {
    return m_impl->GetModel();
}

Unk801A4430 *EnemyRender::GetMotion() {
    return m_impl->GetMotion();
}

Matrix34 *EnemyRender::GetNodeMatrix(int nodeId) {
    return m_impl->GetMotion()->fn_801A46E4(nodeId);
}

Vector3 EnemyRender::GetNodePosition(int nodeId) {
    Matrix34 *mat = GetNodeMatrix(nodeId);
    if (mat != NULL) {
        return fn_8040FB08(mat);
    }
    return lbl_805E07A0;
}

Vector3 EnemyRender::GetMovement() {
    Vector3 v(lbl_805E07A0);
    m_impl->GetMotion()->fn_801A469C(&v);
    return v;
}

Vector3 EnemyRender::GetPosition() {
    Vector3 v(lbl_805E07A0);
    m_impl->GetMotion()->fn_801A46C0(&v);
    return v;
}

_stMtnPlayWork *EnemyRender::GetPlayWork() {
    return m_impl->GetMotion()->GetControl();
}

void EnemyRender::SetMotionEventCallback(
    const boost::function1<void, EnemyMotionEventArg &> &callback) {
    m_impl->GetMotion()->m_callback = callback;
}

void EnemyRender::ClearMotionEventCallback() {
    m_impl->GetMotion()->m_callback.Clear();
}

void EnemyRender::SetSpeedScale(float value) {
    m_impl->m_speedScale = value;
}
