/* VacuumBomb::Bomb, the bomb/mine/healing-unit model while a character pulls it in (class name
 * from RTTI at USA 0x80510B90, with VacuumObject as its base), and CreateVacuumBomb, which creates
 * it. File name inferred from the class's namespace. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/Common/VacuumBomb.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Math/MinMax.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Gadget/Common/ThrowContainer.h"
#include "Game/Gadget/Common/ThrowVacuumBomb.h"
#include "Game/System/BitSet.h"
#include "Game/Common/VacuumObject.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"
#include <cmath>

/* The scale of the model (name inferred), set at startup by this file's static initializer. */
static const float s_scale = g_vacuumTargetSize / 10.0f;

namespace VacuumBomb {

/* VacuumBomb::Bomb (class name from RTTI, with VacuumObject as its only base): the 0x3C-byte
 * vacuumed bomb/mine/healing-unit object (mirrors VacuumContainer::Container). Member names and
 * non-virtual method names are inferred from the code. */
class Bomb : public VacuumObject {
  public:
    Bomb(VacuumCommand *command, const boost::shared_ptr<GadgetModelInfo> &model, int kind);
    virtual ~Bomb();
    /* Passes rotation on to VacuumObject's implementation and keeps a copy in m_rotation. Requires
     * rotation non-null. */
    virtual void SetRotation(const Angle3 *rotation);
    /* Advances the base object by dt, turns the model from m_rotation toward the axis frame built
     * from m_forward and m_up, advances m_spin, updates the model matrix, and ticks m_model when
     * non-null. */
    virtual void Update(float dt);
    /* Sets FLAG_SHOT of the flags returned by GetFlags and hands owner, m_model, m_kind,
     * g_vacuumSpinRate, s_scale, position, current rotation angles and velocity (required non-null
     * initial velocity vector) to CreateThrowVacuumBomb. */
    virtual void Shoot(const Vector3 *velocity);
    /* Returns VacuumObject's matrix (GetDefaultTargetMatrix) translated by (0, 0, 5) in its local
     * frame. */
    virtual Matrix34 GetTargetMatrix();

    /* Places m_model (when non-null) at GetPosition(), rotated by ApplyRotation and scaled by
     * s_scale (name inferred). */
    void UpdateModelMatrix();
    /* Applies the object's rotation (y, x, z) followed by m_spin about x (name inferred). */
    void ApplyRotation(Matrix34 *matrix);
    /* Selects the dominant axis for m_forward and orthogonal m_up from the offset to
     * GetMatrix() (name inferred). */
    void ChooseAxes();

    /* 0x08 */ Vector3 m_forward;
    /* 0x14 */ Vector3 m_up;
    /* 0x20 */ Angle3 m_rotation;
    /* 0x2C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x34 */ s32 m_kind;
    /* 0x38 */ float m_spin;
};
CHECK_SIZEOF_GC(Bomb, 0x3C);
CHECK_SIZEOF_PS2(Bomb, 0x50);

Bomb::Bomb(VacuumCommand *command, const boost::shared_ptr<GadgetModelInfo> &model, int kind)
    : VacuumObject(SelectHoldableVacuumKind(command), command), m_kind(kind), m_spin(0.0f) {
    m_model = model;
}

Bomb::~Bomb() {}

void Bomb::SetRotation(const Angle3 *rotation) {
    VacuumObject::SetRotation(rotation);
    m_rotation = *rotation;
}

void Bomb::Update(float dt) {
    VacuumObject::Update(dt);

    float progress = GetProgress();
    Matrix34 *matrix = GetMatrix();
    Angle3 targetRotation = ForwardUpToRotationZXY(matrix->TransformDirection(m_forward),
                                                   matrix->TransformDirection(m_up));
    Angle3 rotation;

    /* As in the original, the first test is not chained to the second, so the rotation it
     * stores is always replaced. */
    if (progress <= 0.0f) {
        rotation = m_rotation;
    }
    if (progress >= 1.0f) {
        rotation = targetRotation;
    } else {
        rotation = SlerpRotation(&m_rotation, &targetRotation, ROTATE_ORDER_ZXY, progress);
    }
    SetRotation(&rotation);

    float speed = GetProgress();

    speed = Clamp(speed, 0.0f, 1.0f);
    m_spin += dt * (g_vacuumSpinRate * speed);
    m_spin = NormalizeAnglePositive(m_spin);

    UpdateModelMatrix();
    if (m_model) {
        m_model->Update(dt);
    }
}

void Bomb::Shoot(const Vector3 *velocity) {
    GetFlags()->Set(FLAG_SHOT);

    Matrix34 matrix;

    matrix = g_identityMatrix;
    ApplyRotation(&matrix);

    Angle3 angles;

    GetRotZXY(&angles, &matrix);

    CreateThrowVacuumBomb(GetOwner(), m_model, m_kind, g_vacuumSpinRate, s_scale, GetPosition(),
                          &angles, velocity);
}

Matrix34 Bomb::GetTargetMatrix() {
    Matrix34 matrix = GetDefaultTargetMatrix();
    Vector3 offset(0.0f, 0.0f, 5.0f);

    matrix.Translate(offset);
    return matrix;
}

void Bomb::ChooseAxes() {
    Matrix34 *matrix = GetMatrix();

    m_forward = GetPosition() - GetTranslation(matrix);
    m_forward = RotateY(m_forward, -m_rotation.y);
    m_forward = RotateX(m_forward, -m_rotation.x);
    m_forward = RotateZ(m_forward, -m_rotation.z);

    float x = std::fabs(m_forward.x);
    float y = std::fabs(m_forward.y);
    float z = std::fabs(m_forward.z);

    if (x > y) {
        if (z > x) {
            m_forward = Vector3(0.0f, 0.0f, m_forward.z >= 0.0f ? 1.0f : -1.0f);
        } else {
            m_forward = Vector3(m_forward.x >= 0.0f ? 1.0f : -1.0f, 0.0f, 0.0f);
        }
    } else if (z > y) {
        m_forward = Vector3(0.0f, 0.0f, m_forward.z >= 0.0f ? 1.0f : -1.0f);
    } else {
        m_forward = Vector3(0.0f, m_forward.y >= 0.0f ? 1.0f : -1.0f, 0.0f);
    }

    m_up.x = m_forward.y;
    m_up.y = m_forward.z;
    m_up.z = m_forward.x;
}

void Bomb::ApplyRotation(Matrix34 *matrix) {
    Angle3 rotation = GetRotation();

    matrix->RotateY(rotation.y);
    matrix->RotateX(rotation.x);
    matrix->RotateZ(rotation.z);
    matrix->RotateX(m_spin);
}

void Bomb::UpdateModelMatrix() {
    if (m_model) {
        Vector3 position = GetPosition();
        /* The original fetches the rotation here as well and leaves it unused (0x8033F388);
         * ApplyRotation fetches it again. */
        Angle3 rotation = GetRotation();
        Matrix34 matrix(Matrix34::Translation(position));
        ApplyRotation(&matrix);
        matrix.Scale(s_scale, s_scale, s_scale);
        m_model->SetMatrix(&matrix);
    }
}

} // namespace VacuumBomb

void CreateVacuumBomb(CharCommand *command, const boost::shared_ptr<GadgetModelInfo> &model,
                      int kind, const Vector3 *position, const Angle3 *rotation) {
    VacuumBomb::Bomb *bomb =
        new VacuumBomb::Bomb(static_cast<VacuumCommand *>(command), model, kind);
    boost::shared_ptr<VacuumObject> object = boost::shared_ptr<VacuumObject>(bomb);

    object->SetPosition(position);
    object->SetRotation(rotation);
    object->SetEffect(COMMON_EFFECT_ENE_BULLET_A);
    bomb->ChooseAxes();
    new VacuumObjectTask(object);
}
