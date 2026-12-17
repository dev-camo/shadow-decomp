/* @unnamed@EnemyVacuumBullet_cpp@::TEnemyVacuumBullet (class name from RTTI, with ThrowObject as
 * its only direct base): a vacuumed enemy's model after it is thrown back out, and fn_8028CD0C,
 * which creates it. File name from the class's RTTI name. Method and member names are inferred.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/EnemyVacuumBullet.h"
#include "Game/EffectElement.h"
#include "Game/EnemyVacuumObject.h"
#include "Game/ThrowObject.h"
#include "Game/Unk802CD448.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/VacuumObject.h"
#include "layout_check.h"

/* The radius of the bullet's swept sphere (3) and its range (500); names inferred from what
 * ThrowObject does with them.
 * Matching workaround: as in ThrowVacuumBomb.cpp, the original sets these two floats with the
 * file's start-up function in .ctors; UnkStartupFloat_800E2570 stands in for the unknown original
 * initializer expressions. Revisit when they are found. */
static const float s_radius = UnkStartupFloat_800E2570(3.0f).value;
static const float s_range = UnkStartupFloat_800E2570(500.0f).value;

namespace {

class TEnemyVacuumBullet : public ThrowObject {
  public:
    /* Requires angles non-null (read without a test); model is kept and used by every update
     * unchecked. */
    TEnemyVacuumBullet(const boost::weak_ptr<CharInfo> &owner,
                       const boost::shared_ptr<Unk802CD448> &model, const Fn8040Vector3 &position,
                       const Fn8040Vector3 &velocity, const UnkRotation3 *angles);
    virtual ~TEnemyVacuumBullet();
    /* ThrowObject's update; then, while the model's fn_802CD614 value is below 1, raises it by
     * 2 * dt, capped at 1. Adds dt * fn_8028CFBC() to m_rotation.x and dt * lbl_805EFEE8 to
     * m_rotation.z, each wrapped by fn_8040E99C, and places and updates the model. The model is
     * not tested for null. */
    virtual void Update(float dt);
    /* Starts effect 0x2D4 at the position. */
    virtual void OnHit();

  private:
    /* 0x30 */ boost::shared_ptr<Unk802CD448> m_model;
    /* 0x38 */ UnkRotation3 m_rotation;
};
CHECK_SIZEOF(TEnemyVacuumBullet, 0x48);

} // namespace

TEnemyVacuumBullet::TEnemyVacuumBullet(const boost::weak_ptr<CharInfo> &owner,
                                       const boost::shared_ptr<Unk802CD448> &model,
                                       const Fn8040Vector3 &position, const Fn8040Vector3 &velocity,
                                       const UnkRotation3 *angles)
    : ThrowObject(owner, position, velocity, Fn8040Vector3(0.0f, 0.0f, 0.0f), s_radius, s_range),
      m_model(model), m_rotation(0.0f, 0.0f, 0.0f) {
    m_name = "EnemyVacuumBullet";
    m_rotation = *angles;
    StartEffect(0x254);
}

TEnemyVacuumBullet::~TEnemyVacuumBullet() {}

void TEnemyVacuumBullet::Update(float dt) {
    ThrowObject::Update(dt);

    float blend = m_model->fn_802CD614();
    if (blend < 1.0f) {
        blend += 2.0f * dt;
        if (blend > 1.0f) {
            blend = 1.0f;
        }
        m_model->fn_802CD638(blend);
    }

    m_rotation.x = fn_8040E99C(m_rotation.x + dt * fn_8028CFBC());
    m_rotation.z = fn_8040E99C(m_rotation.z + dt * lbl_805EFEE8);

    m_model->fn_802CD728(GetPosition(), m_rotation);
    m_model->fn_802CD824(dt);
    m_model->fn_802CD7E8();
}

void TEnemyVacuumBullet::OnHit() {
    fn_801D2AFC(0, GetPosition(), &lbl_805E07A0, 0x2D4, 0);
}

void fn_8028CD0C(const boost::weak_ptr<CharInfo> &owner,
                 const boost::shared_ptr<Unk802CD448> &model, const Fn8040Vector3 &position,
                 const Fn8040Vector3 &velocity, const UnkRotation3 *angles) {
    new TEnemyVacuumBullet(owner, model, position, velocity, angles);
}
