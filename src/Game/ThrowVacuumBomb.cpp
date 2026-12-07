/* ThrowVacuumBomb::Bomb (class name from RTTI at USA 0x80510B68, with ThrowObject as its only
 * direct base): the bomb/mine/healing-unit object after it is thrown from a VacuumBomb::Bomb, and
 * fn_8033ED10, which creates it. File name inferred from the class's namespace. Method and member
 * names are inferred. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/ThrowVacuumBomb.h"
#include "Game/Bomb.h"
#include "Game/CharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/HealingUnit.h"
#include "Game/ThrowObject.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "layout_check.h"

/* The radius of the bomb's swept sphere (5), and the range of a bomb that fn_8033ED10 creates
 * (600); names inferred from what the code does with them.
 * Matching workaround: the original sets these two floats with the file's start-up function in
 * .ctors (constant initializers would be emitted as initialized .sdata data instead).
 * UnkStartupFloat_800E2570 stands in for the original initializer expressions, which are unknown,
 * and gives those stores (same pattern as ThrowContainer.cpp). Revisit when the original
 * initializers are found. */
static const float s_radius = UnkStartupFloat_800E2570(5.0f).value;
static const float s_vacuumedRange = UnkStartupFloat_800E2570(600.0f).value;
/* The acceleration of a bomb that fn_8033ED10 creates. */
static const Fn8040Vector3 s_noAcceleration(0.0f, 0.0f, 0.0f);

namespace ThrowVacuumBomb {

class Bomb : public ThrowObject {
  public:
    /* Applies the y, x and z angles, in that order, to m_rotation, which starts as the identity.
     * Requires angles and velocity non-null. */
    Bomb(const boost::weak_ptr<CharInfo> &owner, const boost::shared_ptr<GadgetModelInfo> &model,
         int kind, const Fn8040Vector3 &position, const UnkRotation3 *angles,
         const Fn8040Vector3 *velocity, const Fn8040Vector3 &acceleration, float spin, float scale,
         float range);
    virtual ~Bomb();
    /* ThrowObject's update (its sweep computes 1.0f / dt on a hit, so dt must be nonzero on that
     * path); then turns m_rotation about its x axis by m_spin * dt, places the model (UpdateModel)
     * and, when there is a model, passes dt to its fn_80162FB0. */
    virtual void Update(float dt);
    /* No-op when range expires. */
    virtual void OnRangeOver();
    /* Spawns a BombBlast (fn_800ED9E8) when m_kind == 0 or a HealingBlast (fn_80107060 with
     * type 0) when m_kind == 1 at GetPosition(); does nothing for other m_kind values. */
    virtual void OnHit();

    /* When there is a model, passes it the product of the translation to GetPosition() and
     * m_rotation, with its three rotation columns scaled by m_scale. */
    void UpdateModel();

  private:
    /* 0x30 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x38 */ int m_kind;
    /* 0x3C */ Fn8040Matrix34 m_rotation;
    /* 0x6C */ float m_spin;
    /* 0x70 */ float m_scale;
};
CHECK_SIZEOF(Bomb, 0x78);

Bomb::Bomb(const boost::weak_ptr<CharInfo> &owner, const boost::shared_ptr<GadgetModelInfo> &model,
           int kind, const Fn8040Vector3 &position, const UnkRotation3 *angles,
           const Fn8040Vector3 *velocity, const Fn8040Vector3 &acceleration, float spin,
           float scale, float range)
    : ThrowObject(owner, position, *velocity, acceleration, s_radius, range),
      m_rotation(lbl_805E0720) {
    m_model = model;
    m_kind = kind;

    fn_8040B848(&m_rotation, angles->y);
    fn_8040B884(&m_rotation, angles->x);
    fn_8040B80C(&m_rotation, angles->z);

    m_spin = spin;
    m_scale = scale;
}

Bomb::~Bomb() {}

void Bomb::Update(float dt) {
    ThrowObject::Update(dt);

    Fn8040Matrix34 turn = lbl_805E0720;

    fn_8040B884(&turn, m_spin * dt);

    m_rotation = fn_8001E044(&m_rotation, &turn);

    UpdateModel();

    if (m_model.get() != 0) {
        m_model->fn_80162FB0(dt);
    }
}

void Bomb::OnRangeOver() {}

void Bomb::OnHit() {
    Fn8040Vector3 position = GetPosition();

    switch (m_kind) {
    case 0:
        fn_800ED9E8(&position);
        break;
    case 1:
        fn_80107060(GetOwner(), &position, 0);
        break;
    }
}

void Bomb::UpdateModel() {
    if (m_model.get() != 0) {
        Fn8040Vector3 position = GetPosition();
        Fn8040Matrix34 matrix = fn_8040B034(position);

        matrix = fn_8001E044(&matrix, &m_rotation);
        fn_8040B720(&matrix, m_scale, m_scale, m_scale);
        m_model->fn_801633DC(&matrix);
    }
}

} // namespace ThrowVacuumBomb

void fn_8033ED10(const boost::weak_ptr<CharInfo> &owner,
                 const boost::shared_ptr<GadgetModelInfo> &model, int kind,
                 const Fn8040Vector3 &position, const UnkRotation3 *angles,
                 const Fn8040Vector3 *velocity, float spin, float scale) {
    ThrowVacuumBomb::Bomb *bomb =
        new ThrowVacuumBomb::Bomb(owner, model, kind, position, angles, velocity, s_noAcceleration,
                                  spin, scale, s_vacuumedRange);
    bomb->StartEffect(0x254);
}
