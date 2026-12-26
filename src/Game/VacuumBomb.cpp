/* VacuumBomb::Bomb, the bomb/mine/healing-unit model while a character pulls it in (class name
 * from RTTI at USA 0x80510B90, with VacuumObject as its base), and fn_8033F0F8, which creates it.
 * File name inferred from the class's namespace. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/fn_8033F0F8.h"
#include "Game/CharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/MinMax.h"
#include "Game/PlayerCommands.h"
#include "Game/ThrowContainer.h"
#include "Game/ThrowVacuumBomb.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/VacuumObject.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The scale of the model (name inferred), set at startup by this file's static initializer. */
static const float s_scale = lbl_805F72B0 / 10.0f;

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
    virtual void SetRotation(const UnkRotation3 *rotation);
    /* Advances the base object by dt, turns the model from m_rotation toward the axis frame built
     * from m_forward and m_up, advances m_spin, updates the model matrix, and ticks m_model when
     * non-null. */
    virtual void Update(float dt);
    /* Sets bit 1 of the flags returned by GetFlags and hands owner, m_model, m_kind, position,
     * current rotation angles, velocity (required non-null initial velocity vector), lbl_805EFEE8,
     * and s_scale to fn_8033ED10. */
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
    /* 0x20 */ UnkRotation3 m_rotation;
    /* 0x2C */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x34 */ s32 m_kind;
    /* 0x38 */ float m_spin;
};
CHECK_SIZEOF(Bomb, 0x3C);

Bomb::Bomb(VacuumCommand *command, const boost::shared_ptr<GadgetModelInfo> &model, int kind)
    : VacuumObject(fn_80237E34(command), command), m_kind(kind), m_spin(0.0f) {
    m_model = model;
}

Bomb::~Bomb() {}

void Bomb::SetRotation(const UnkRotation3 *rotation) {
    VacuumObject::SetRotation(rotation);
    m_rotation = *rotation;
}

void Bomb::Update(float dt) {
    VacuumObject::Update(dt);

    float progress = GetProgress();
    Matrix34 *matrix = GetMatrix();
    UnkRotation3 targetRotation = ForwardUpToRotationZXY(matrix->TransformDirection(m_forward),
                                                         matrix->TransformDirection(m_up));
    UnkRotation3 rotation;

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
    m_spin += dt * (lbl_805EFEE8 * speed);
    m_spin = NormalizeAnglePositive(m_spin);

    UpdateModelMatrix();
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
}

void Bomb::Shoot(const Vector3 *velocity) {
    GetFlags()->Set(1);

    Matrix34 matrix;

    matrix = lbl_805E0720;
    ApplyRotation(&matrix);

    UnkRotation3 angles;

    GetRotZXY(&angles, &matrix);

    fn_8033ED10(GetOwner(), m_model, m_kind, GetPosition(), &angles, velocity, lbl_805EFEE8,
                s_scale);
}

Matrix34 Bomb::GetTargetMatrix() {
    Matrix34 matrix = GetDefaultTargetMatrix();
    Vector3 offset(0.0f, 0.0f, 5.0f);

    matrix.Translate(offset);
    return matrix;
}

void Bomb::ChooseAxes() {
    Matrix34 *matrix = GetMatrix();

    m_forward = GetPosition() - fn_8040FB08(matrix);
    m_forward = RotateY(m_forward, -m_rotation.y);
    m_forward = RotateX(m_forward, -m_rotation.x);
    m_forward = RotateZ(m_forward, -m_rotation.z);

    float x = fn_8000A980(m_forward.x);
    float y = fn_8000A980(m_forward.y);
    float z = fn_8000A980(m_forward.z);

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
    UnkRotation3 rotation = GetRotation();

    matrix->RotateY(rotation.y);
    matrix->RotateX(rotation.x);
    matrix->RotateZ(rotation.z);
    matrix->RotateX(m_spin);
}

void Bomb::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Vector3 position = GetPosition();
        /* The original fetches the rotation here as well and leaves it unused (0x8033F388);
         * ApplyRotation fetches it again. */
        UnkRotation3 rotation = GetRotation();
        Matrix34 matrix(Matrix34::Translation(position));
        ApplyRotation(&matrix);
        matrix.Scale(s_scale, s_scale, s_scale);
        m_model->SetMatrix(&matrix);
    }
}

} // namespace VacuumBomb

void fn_8033F0F8(CharCommand *command, const boost::shared_ptr<GadgetModelInfo> &model, int arg2,
                 const Vector3 *position, const UnkRotation3 *rotation) {
    VacuumBomb::Bomb *bomb =
        new VacuumBomb::Bomb(static_cast<VacuumCommand *>(command), model, arg2);
    boost::shared_ptr<VacuumObject> object = boost::shared_ptr<VacuumObject>(bomb);

    object->SetPosition(position);
    object->SetRotation(rotation);
    object->SetEffect(0x252);
    bomb->ChooseAxes();
    new VacuumObjectTask(object);
}
