/* @unnamed@EnemyVacuumBullet_cpp@::TEnemyVacuumBullet (class name from RTTI, with ThrowObject as
 * its only direct base): a vacuumed enemy's model after it is thrown back out, and
 * CreateEnemyVacuumBullet, which creates it. File name from the class's RTTI name. Function,
 * method and member names are inferred. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Enemy/EnemyVacuumBullet.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Enemy/EnemyVacuumObject.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/ThrowObject.h"
#include "Game/Enemy/EnemyRender.h"
#include "Game/Common/VacuumObject.h"
#include "layout_check.h"

/* The radius of the bullet's swept sphere and its range (names inferred from what ThrowObject does
 * with them). */
static const float s_radius = MetersToUnits(0.3f);
static const float s_range = MetersToUnits(50.0f);

namespace {

class TEnemyVacuumBullet : public ThrowObject {
  public:
    /* Requires angles non-null (read without a test); model is kept and used by every update
     * unchecked. */
    TEnemyVacuumBullet(const boost::weak_ptr<CharInfo> &owner,
                       const boost::shared_ptr<EnemyRender> &model, const Vector3 &position,
                       const Vector3 &velocity, const Angle3 *angles);
    virtual ~TEnemyVacuumBullet();
    /* ThrowObject's update; then, while the model's alpha is below 1, raises it by
     * 2 * dt, capped at 1. Adds dt * GetEnemyVacuumTurnRateX() to m_rotation.x and
     * dt * g_vacuumSpinRate to m_rotation.z, each wrapped by NormalizeAngle, and places and
     * updates the model. The model is not tested for null. */
    virtual void Update(float dt);
    /* Starts COMMON_EFFECT_ENE_BULLET_C at the position. */
    virtual void OnHit();

  private:
    /* 0x30 */ boost::shared_ptr<EnemyRender> m_model;
    /* 0x38 */ Angle3 m_rotation;
};
CHECK_SIZEOF(TEnemyVacuumBullet, 0x48);

} // namespace

TEnemyVacuumBullet::TEnemyVacuumBullet(const boost::weak_ptr<CharInfo> &owner,
                                       const boost::shared_ptr<EnemyRender> &model,
                                       const Vector3 &position, const Vector3 &velocity,
                                       const Angle3 *angles)
    : ThrowObject(owner, position, velocity, Vector3(0.0f, 0.0f, 0.0f), s_radius, s_range),
      m_model(model) {
    m_name = "EnemyVacuumBullet";
    m_rotation = *angles;
    StartEffect(COMMON_EFFECT_ENE_BULLET_B);
}

TEnemyVacuumBullet::~TEnemyVacuumBullet() {}

void TEnemyVacuumBullet::Update(float dt) {
    ThrowObject::Update(dt);

    float alpha = m_model->GetAlpha();
    if (alpha < 1.0f) {
        alpha += 2.0f * dt;
        if (alpha > 1.0f) {
            alpha = 1.0f;
        }
        m_model->SetAlpha(alpha);
    }

    m_rotation.x = NormalizeAngle(m_rotation.x + dt * GetEnemyVacuumTurnRateX());
    m_rotation.z = NormalizeAngle(m_rotation.z + dt * g_vacuumSpinRate);

    m_model->SetPose(GetPosition(), m_rotation);
    m_model->UpdateMotion(dt);
    m_model->UpdateModel();
}

void TEnemyVacuumBullet::OnHit() {
    LaunchEffectAtDirection(EFFECT_LAUNCHER_COMMON, GetPosition(), &g_zeroVector,
                            COMMON_EFFECT_ENE_BULLET_C, 0);
}

void CreateEnemyVacuumBullet(const boost::weak_ptr<CharInfo> &owner,
                             const boost::shared_ptr<EnemyRender> &model, const Vector3 &position,
                             const Vector3 &velocity, const Angle3 *angles) {
    new TEnemyVacuumBullet(owner, model, position, velocity, angles);
}
