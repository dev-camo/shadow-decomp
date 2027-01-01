/* ThrowVacuumBomb::Bomb (class name from RTTI at USA 0x80510B68, with ThrowObject as its only
 * direct base): the bomb/mine/healing-unit object after it is thrown from a VacuumBomb::Bomb, and
 * CreateThrowVacuumBomb, which creates it. File name inferred from the class's namespace. Method
 * and member names are inferred. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Gadget/Common/ThrowVacuumBomb.h"
#include "Game/Gadget/Common/Bomb.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/Common/HealingUnit.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/ThrowObject.h"
#include "layout_check.h"

using HealingUnit::HealingBlast;

/* The radius of the bomb's swept sphere, and the range of a bomb that CreateThrowVacuumBomb
 * creates (names inferred from what the code does with them). */
static const float s_radius = MetersToUnits(0.5f);
static const float s_vacuumedRange = MetersToUnits(60.0f);
/* The acceleration of a bomb that CreateThrowVacuumBomb creates. */
static const Vector3 s_noAcceleration(0.0f, 0.0f, 0.0f);

namespace ThrowVacuumBomb {

class Bomb : public ThrowObject {
  public:
    /* Applies the y, x and z angles, in that order, to m_rotation, which starts as the identity.
     * Requires angles and velocity non-null. */
    Bomb(const boost::weak_ptr<CharInfo> &owner, const boost::shared_ptr<GadgetModelInfo> &model,
         int kind, float spin, float scale, const Vector3 &position, const Angle3 *angles,
         const Vector3 *velocity, const Vector3 &acceleration, float range);
    virtual ~Bomb();
    /* ThrowObject's update (its sweep computes 1.0f / dt on a hit, so dt must be nonzero on that
     * path); then turns m_rotation about its x axis by m_spin * dt, places the model (UpdateModel)
     * and, when there is a model, passes dt to its Update. */
    virtual void Update(float dt);
    /* No-op when range expires. */
    virtual void OnRangeOver();
    /* Creates a BombBlast when m_kind == 0 or a HealingBlast of TYPE_LEVEL1 when m_kind == 1 at
     * GetPosition(); does nothing for other m_kind values. */
    virtual void OnHit();

    /* When there is a model, passes it the product of the translation to GetPosition() and
     * m_rotation, with its three rotation columns scaled by m_scale. */
    void UpdateModel();

  private:
    /* 0x30 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x38 */ int m_kind;
    /* 0x3C */ Matrix34 m_rotation;
    /* 0x6C */ float m_spin;
    /* 0x70 */ float m_scale;
};
CHECK_SIZEOF_GC(Bomb, 0x78);
CHECK_SIZEOF_PS2(Bomb, 0x90);

Bomb::Bomb(const boost::weak_ptr<CharInfo> &owner, const boost::shared_ptr<GadgetModelInfo> &model,
           int kind, float spin, float scale, const Vector3 &position, const Angle3 *angles,
           const Vector3 *velocity, const Vector3 &acceleration, float range)
    : ThrowObject(owner, position, *velocity, acceleration, s_radius, range),
      m_rotation(g_identityMatrix) {
    m_model = model;
    m_kind = kind;

    m_rotation.RotateY(angles->y);
    m_rotation.RotateX(angles->x);
    m_rotation.RotateZ(angles->z);

    m_spin = spin;
    m_scale = scale;
}

Bomb::~Bomb() {}

void Bomb::Update(float dt) {
    ThrowObject::Update(dt);

    Matrix34 turn = g_identityMatrix;

    turn.RotateX(m_spin * dt);

    m_rotation = m_rotation * turn;

    UpdateModel();

    if (m_model) {
        m_model->Update(dt);
    }
}

void Bomb::OnRangeOver() {}

void Bomb::OnHit() {
    Vector3 position = GetPosition();

    switch (m_kind) {
    case 0:
        ::Bomb::BombBlast::Create(&position);
        break;
    case 1:
        HealingBlast::Create(GetOwner(), &position, HealingBlast::TYPE_LEVEL1);
        break;
    }
}

void Bomb::UpdateModel() {
    if (m_model) {
        Vector3 position = GetPosition();
        Matrix34 matrix = Matrix34::Translation(position);

        matrix = matrix * m_rotation;
        matrix.Scale(m_scale, m_scale, m_scale);
        m_model->SetMatrix(&matrix);
    }
}

} // namespace ThrowVacuumBomb

void CreateThrowVacuumBomb(const boost::weak_ptr<CharInfo> &owner,
                           const boost::shared_ptr<GadgetModelInfo> &model, int kind, float spin,
                           float scale, const Vector3 &position, const Angle3 *angles,
                           const Vector3 *velocity) {
    ThrowVacuumBomb::Bomb *bomb =
        new ThrowVacuumBomb::Bomb(owner, model, kind, spin, scale, position, angles, velocity,
                                  s_noAcceleration, s_vacuumedRange);
    bomb->StartEffect(COMMON_EFFECT_ENE_BULLET_B);
}
