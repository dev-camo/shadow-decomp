/* ThrowContainer::Container (class name from RTTI, with ThrowObject as its only direct base):
 * the CONTAINER gadget's container after it is thrown, and the two functions that create it
 * (described in ThrowContainer.h). File name inferred from the class's namespace. Method
 * and member names are inferred. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Gadget/Common/ThrowContainer.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/ThrowObject.h"
#include "Game/Gadget/Common/ContainerSpawn.h"
#include "Game/Common/ScoreData.h"
#include "layout_check.h"

using Container::Select;

/* The radius of the container's swept sphere, and the range of a container that
 * CreateThrowVacuumContainer creates (names inferred from what the code does with them). */
static const float s_radius = MetersToUnits(0.5f);
static const float s_vacuumedRange = MetersToUnits(60.0f);
/* The acceleration of a container that CreateThrowVacuumContainer creates. */
static const Vector3 s_noAcceleration(0.0f, 0.0f, 0.0f);

namespace ThrowContainer {

class Container : public ThrowObject {
  public:
    /* The parameters are those of CreateThrowContainer, which passes them on unchanged. Applies
     * the y, x and z angles, in that order, to m_rotation, which starts as the identity. */
    Container(const boost::weak_ptr<CharInfo> &owner,
              const boost::shared_ptr<GadgetModelInfo> &model, int modelIndex, Select select,
              int value, float spin, float scale, const Vector3 *position, const Angle3 *angles,
              const Vector3 *velocity, const Vector3 &acceleration, float range, ScoreId scoreId);
    virtual ~Container();
    /* ThrowObject's update; then turns m_rotation about its x axis by m_spin * dt, places the model
     * (UpdateModel) and, when there is a model, passes dt to its Update. */
    virtual void Update(float dt);
    /* When the owner still exists, passes it and m_scoreId to AddScore. */
    virtual void OnRangeOver();
    /* Passes the model and m_modelIndex to SpawnContainerDebris and m_select and m_value to
     * SpawnContainerContents, both with the position and the angles of m_rotation; then does what
     * OnRangeOver does. */
    virtual void OnHit();

    /* When there is a model, passes it the product of the translation to the position and
     * m_rotation, with its three rotation columns scaled by m_scale. */
    void UpdateModel();

  private:
    /* 0x30 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x38 */ int m_modelIndex;
    /* 0x3C */ Select m_select;
    /* 0x40 */ int m_value;
    /* 0x44 */ Matrix34 m_rotation;
    /* 0x74 */ float m_spin;
    /* 0x78 */ float m_scale;
    /* 0x7C */ ScoreId m_scoreId;
};
CHECK_SIZEOF_GC(Container, 0x80);
CHECK_SIZEOF_PS2(Container, 0xA0);

Container::Container(const boost::weak_ptr<CharInfo> &owner,
                     const boost::shared_ptr<GadgetModelInfo> &model, int modelIndex, Select select,
                     int value, float spin, float scale, const Vector3 *position,
                     const Angle3 *angles, const Vector3 *velocity, const Vector3 &acceleration,
                     float range, ScoreId scoreId)
    : ThrowObject(owner, *position, *velocity, acceleration, s_radius, range),
      m_rotation(g_identityMatrix) {
    m_model = model;
    m_modelIndex = modelIndex;
    m_select = select;
    m_value = value;

    m_rotation.RotateY(angles->y);
    m_rotation.RotateX(angles->x);
    m_rotation.RotateZ(angles->z);

    m_spin = spin;
    m_scale = scale;
    m_scoreId = scoreId;
}

Container::~Container() {}

void Container::Update(float dt) {
    ThrowObject::Update(dt);

    Matrix34 turn = g_identityMatrix;

    turn.RotateX(m_spin * dt);

    m_rotation = m_rotation * turn;

    UpdateModel();

    if (m_model) {
        m_model->Update(dt);
    }
}

void Container::OnRangeOver() {
    if (boost::shared_ptr<CharInfo> owner = GetOwner().lock()) {
        AddScore(owner, m_scoreId);
    }
}

void Container::OnHit() {
    Vector3 position = GetPosition();
    Angle3 angles;

    GetRotZXY(&angles, &m_rotation);

    SpawnContainerDebris(m_model, m_modelIndex, &position, &angles);
    SpawnContainerContents(m_select, m_value, &position, &angles);

    if (boost::shared_ptr<CharInfo> owner = GetOwner().lock()) {
        AddScore(owner, m_scoreId);
    }
}

void Container::UpdateModel() {
    if (m_model) {
        Vector3 position = GetPosition();
        Matrix34 matrix(Matrix34::Translation(position));

        matrix = matrix * m_rotation;
        matrix.Scale(m_scale, m_scale, m_scale);

        m_model->SetMatrix(&matrix);
    }
}

} // namespace ThrowContainer

void CreateThrowVacuumContainer(const boost::weak_ptr<CharInfo> &owner,
                                const boost::shared_ptr<GadgetModelInfo> &model, int modelIndex,
                                Select select, int value, float spin, float scale,
                                const Vector3 &position, const Angle3 *angles,
                                const Vector3 *velocity, ScoreId scoreId) {
    ThrowContainer::Container *container = new ThrowContainer::Container(
        owner, model, modelIndex, select, value, spin, scale, &position, angles, velocity,
        s_noAcceleration, s_vacuumedRange, scoreId);

    container->StartEffect(COMMON_EFFECT_ENE_BULLET_B);
}

void CreateThrowContainer(const boost::weak_ptr<CharInfo> &owner,
                          const boost::shared_ptr<GadgetModelInfo> &model, int modelIndex,
                          Select select, int value, float spin, float scale,
                          const Vector3 *position, const Angle3 *angles, const Vector3 *velocity,
                          const Vector3 &acceleration, float range, ScoreId scoreId) {
    new ThrowContainer::Container(owner, model, modelIndex, select, value, spin, scale, position,
                                  angles, velocity, acceleration, range, scoreId);
}
