/* VacuumContainer::Container, the CONTAINER gadget's model while a character pulls it in (class
 * described in Game/VacuumContainer.h), and fn_80254384, which creates it. File name inferred from
 * the class's namespace. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/VacuumContainer.h"
#include "Game/AngleConversion.h"
#include "Game/GadgetModelInfo.h"
#include "Game/MinMax.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/ThrowContainer.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"

/* The scale of the model (name inferred), set at startup by this file's static initialiser. */
static const float s_scale = lbl_805F72B0 / 10.0f;
/* The last rotation about the y axis that ApplyRotation applies (name inferred). */
static const float s_yaw = DegreesToRadians(45.0f);

namespace VacuumContainer {

Container::Container(VacuumCommand *command, const boost::shared_ptr<GadgetModelInfo> &model,
                     int modelIndex, int select, int value, ScoreId scoreId)
    : VacuumObject(fn_80237E34(command), command), m_modelIndex(modelIndex), m_select(select),
      m_value(value), m_spin(0.0f), m_scoreId(scoreId) {
    m_model = model;
}

Container::~Container() {}

void Container::SetRotation(const UnkRotation3 *rotation) {
    VacuumObject::SetRotation(rotation);
    m_rotation = *rotation;
}

void Container::Update(float dt) {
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

void Container::Shoot(const Vector3 *velocity) {
    GetFlags()->Set(1);

    Matrix34 matrix;

    matrix = lbl_805E0720;
    ApplyRotation(&matrix);

    UnkRotation3 angles;

    GetRotZXY(&angles, &matrix);

    fn_8027B3E8(GetOwner(), m_model, m_modelIndex, m_select, m_value, GetPosition(), &angles,
                velocity, m_scoreId, lbl_805EFEE8, s_scale);
}

Matrix34 Container::GetTargetMatrix() {
    Matrix34 matrix = GetDefaultTargetMatrix();
    Vector3 offset(0.0f, 0.0f, 5.0f);

    matrix.Translate(offset);
    return matrix;
}

void Container::ChooseAxes() {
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

void Container::ApplyRotation(Matrix34 *matrix) {
    UnkRotation3 rotation = GetRotation();

    matrix->RotateY(rotation.y);
    matrix->RotateX(rotation.x);
    matrix->RotateZ(rotation.z);
    matrix->RotateX(m_spin);
    matrix->RotateY(s_yaw);
}

void Container::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Vector3 position = GetPosition();
        /* The original fetches the rotation here as well and leaves it unused (0x8025462C);
         * ApplyRotation fetches it again. */
        UnkRotation3 rotation = GetRotation();
        Matrix34 matrix(Matrix34::Translation(position));
        ApplyRotation(&matrix);
        matrix.Scale(s_scale, s_scale, s_scale);
        m_model->SetMatrix(&matrix);
    }
}

} // namespace VacuumContainer

void fn_80254384(VacuumCommand *command, const boost::shared_ptr<GadgetModelInfo> &model,
                 int modelIndex, int select, int value, const Vector3 *position,
                 const UnkRotation3 *rotation, ScoreId scoreId) {
    VacuumContainer::Container *container =
        new VacuumContainer::Container(command, model, modelIndex, select, value, scoreId);
    boost::shared_ptr<VacuumObject> object = boost::shared_ptr<VacuumObject>(container);

    object->SetPosition(position);
    object->SetRotation(rotation);
    object->SetEffect(0x252);
    container->ChooseAxes();
    new VacuumObjectTask(object);
}
