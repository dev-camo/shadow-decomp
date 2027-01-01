/* @unnamed@EnemyVacuumObject_cpp@::CEnemyVacuumObject (class name from RTTI, with VacuumObject as
 * its only direct base): an enemy's model while a VacuumCommand pulls it in, and the functions
 * that create it (described in EnemyVacuumObject.h). When it is released it is thrown out as
 * an EnemyVacuumBullet. File name from the class's RTTI name. It follows VacuumContainer's
 * Container closely. Method and member names are inferred. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Enemy/EnemyVacuumObject.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Enemy/EnemyVacuumBullet.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/System/BitSet.h"
#include "Game/Common/VacuumObject.h"
#include "Game/Math/Geometry.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

/* The rate per second at which the x angle of a pulled-in or thrown model turns (-18; name
 * inferred). GetEnemyVacuumTurnRateX returns it to EnemyVacuumBullet.cpp. */
static const float s_turnRateX = -18.0f;

namespace {

class CEnemyVacuumObject : public VacuumObject {
  public:
    /* The VacuumObject argument is KIND_ABSORB when absorbOnly is true, otherwise
     * SelectHoldableVacuumKind(command). */
    CEnemyVacuumObject(VacuumCommand *command, const boost::shared_ptr<EnemyRender> &model,
                       bool absorbOnly);
    virtual ~CEnemyVacuumObject();
    /* Passes the rotation to VacuumObject's version and keeps it in m_rotation. Requires rotation
     * non-null. */
    virtual void SetRotation(const Angle3 *rotation);
    /* Advances the base object by dt, then gives VacuumObject's SetRotation a rotation that depends
     * on t, the result of GetProgress(), as in VacuumContainer's Container: m_rotation when t <= 0,
     * the rotation that ForwardUpToRotationZXY makes from m_forward and m_up turned by the matrix
     * when t >= 1, and SlerpRotation's blend of the two otherwise. m_spinX and m_spinZ advance by
     * t * dt times s_turnRateX and g_vacuumSpinRate (each wrapped by NormalizeAngle) and are added
     * to the x and z angles. Then the model is placed (UpdateModelMatrix) and, when there is one,
     * its alpha is raised by 2 * dt towards 1 and it is updated with dt. */
    virtual void Update(float dt);
    /* Sets FLAG_SHOT in the flags returned by GetFlags() and throws the model out from the
     * position, with the rotation and velocity (CreateEnemyVacuumBullet). Requires velocity
     * non-null. */
    virtual void Shoot(const Vector3 *velocity);
    /* The matrix returned by GetDefaultTargetMatrix(), translated by (0, 0, 5); as in Container,
     * the matrix may be one that GetDefaultTargetMatrix() left unwritten. */
    virtual Matrix34 GetTargetMatrix();

    /* When there is a model, passes it the translation to the position turned by the rotation
     * angles about y, x and z, in that order. */
    void UpdateModelMatrix();

  private:
    /* 0x08 */ Vector3 m_forward;
    /* 0x14 */ Vector3 m_up;
    /* The rotation that SetRotation was last given; the constructor zeroes it. */
    /* 0x20 */ Angle3 m_rotation;
    /* 0x2C */ float m_spinX;
    /* 0x30 */ float m_spinZ;
    /* 0x34 */ boost::shared_ptr<EnemyRender> m_model;
};
CHECK_SIZEOF_GC(CEnemyVacuumObject, 0x3C);
CHECK_SIZEOF_PS2(CEnemyVacuumObject, 0x50);

/* Creates a CEnemyVacuumObject, gives it position, rotation and COMMON_EFFECT_ENE_BULLET_A and
 * starts a VacuumObjectTask for it (behaviour from its body; name inferred). */
void StartEnemyVacuumObject(VacuumCommand *command, const boost::shared_ptr<EnemyRender> &model,
                            const Vector3 *position, const Angle3 *rotation, bool absorbOnly) {
    boost::shared_ptr<VacuumObject> object =
        boost::shared_ptr<VacuumObject>(new CEnemyVacuumObject(command, model, absorbOnly));

    object->SetPosition(position);
    object->SetRotation(rotation);
    object->SetEffect(COMMON_EFFECT_ENE_BULLET_A);
    new VacuumObjectTask(object);
}

CEnemyVacuumObject::CEnemyVacuumObject(VacuumCommand *command,
                                       const boost::shared_ptr<EnemyRender> &model, bool absorbOnly)
    : VacuumObject(absorbOnly ? KIND_ABSORB : SelectHoldableVacuumKind(command), command),
      m_forward(0.0f, 0.0f, -1.0f), m_up(0.0f, -1.0f, 0.0f) {
    m_model = model;
    m_spinX = 0.0f;
    m_spinZ = 0.0f;
}

CEnemyVacuumObject::~CEnemyVacuumObject() {}

void CEnemyVacuumObject::SetRotation(const Angle3 *rotation) {
    VacuumObject::SetRotation(rotation);
    m_rotation = *rotation;
}

void CEnemyVacuumObject::Update(float dt) {
    VacuumObject::Update(dt);

    float progress = GetProgress();
    Matrix34 *matrix = GetMatrix();
    Angle3 targetRotation = ForwardUpToRotationZXY(matrix->TransformDirection(m_forward),
                                                   matrix->TransformDirection(m_up));
    Angle3 rotation;

    /* As in Container, the first test is not chained to the second, so the rotation it stores is
     * always replaced. */
    if (progress <= 0.0f) {
        rotation = m_rotation;
    }
    if (progress >= 1.0f) {
        rotation = targetRotation;
    } else {
        rotation = SlerpRotation(&m_rotation, &targetRotation, ROTATE_ORDER_ZXY, progress);
    }

    float turn = progress * dt;

    m_spinX = NormalizeAngle(m_spinX + s_turnRateX * turn);
    m_spinZ = NormalizeAngle(m_spinZ + g_vacuumSpinRate * turn);
    rotation.x += m_spinX;
    rotation.z += m_spinZ;
    VacuumObject::SetRotation(&rotation);

    UpdateModelMatrix();
    if (m_model) {
        float alpha = m_model->GetAlpha();
        if (alpha < 1.0f) {
            alpha += 2.0f * dt;
            if (alpha > 1.0f) {
                alpha = 1.0f;
            }
            m_model->SetAlpha(alpha);
        }
        m_model->UpdateMotion(dt);
        m_model->UpdateModel();
    }
}

void CEnemyVacuumObject::Shoot(const Vector3 *velocity) {
    GetFlags()->Set(FLAG_SHOT);

    Vector3 position = GetPosition();
    Angle3 rotation = GetRotation();

    CreateEnemyVacuumBullet(GetOwner(), m_model, position, *velocity, &rotation);
}

Matrix34 CEnemyVacuumObject::GetTargetMatrix() {
    Matrix34 matrix = GetDefaultTargetMatrix();
    Vector3 offset(0.0f, 0.0f, 5.0f);

    matrix.Translate(offset);
    return matrix;
}

void CEnemyVacuumObject::UpdateModelMatrix() {
    if (m_model) {
        Vector3 position = GetPosition();
        Angle3 rotation = GetRotation();
        Matrix34 matrix(Matrix34::Translation(position));

        matrix.RotateY(rotation.y);
        matrix.RotateX(rotation.x);
        matrix.RotateZ(rotation.z);
        m_model->SetMatrix(matrix);
    }
}

} // namespace

void CreateEnemyVacuumObject(VacuumCommand *command, const boost::shared_ptr<EnemyRender> &model,
                             const Vector3 *position, const Angle3 *rotation, bool absorbOnly) {
    StartEnemyVacuumObject(command, model, position, rotation, absorbOnly);
}

float GetEnemyVacuumTurnRateX() {
    return s_turnRateX;
}
