/* Vehicle::Effect, the damage effect task of a vehicle (USA (GUPE8P) 0x8034F1D0-0x8034F66C). File
 * named after the task's name "VehicleEffect". Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first); the state's functions come first and are emitted
 * after the task's. */
#include "Game/VehicleEffect.h"
#include "Game/BirdBase.h"
#include "Game/EffectElement.h"
#include "Game/EffectLauncher.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "boost/weak_ptr.hpp"

namespace Vehicle {

/* The effects of one vehicle kind: the damage effect for each of the three damage stages and the
 * effect PlayDestroyedEffect creates when the vehicle is destroyed (-1 for none; struct and table
 * names inferred). */
struct EffectIds {
    /* 0x0 */ int damage[3];
    /* 0xC */ int destroyed;
};

/* By vehicle kind (TVehicleBase::fn_801B6938). */
static const EffectIds s_effectIds[14] = {
    {{-1, -1, -1}, -1},         {{-1, 0x230, 0x237}, 0x72}, {{-1, 0x230, 0x237}, 0x72},
    {{-1, 0x230, 0x237}, 0x72}, {{-1, 0x2F3, 0x2F6}, 0x72}, {{-1, 0xD2, 0xD4}, 0x72},
    {{-1, 0xD2, 0xD4}, 0x72},   {{-1, 0x2EA, 0x2EC}, 0x72}, {{-1, 0x2E2, 0x2E5}, 0x78},
    {{-1, 0x2E2, 0x2E5}, 0x78}, {{-1, -1, -1}, -1},         {{-1, -1, -1}, -1},
    {{-1, -1, -1}, -1},         {{-1, -1, -1}, -1},
};

/* The implementation behind a Vehicle::Effect (0x1C bytes; class and member names inferred, no
 * RTTI). FLAG_HAS_MATRIX in m_flags is set once a matrix has been given (SetMatrix); the damage
 * effect follows that matrix. */
class Effect::Impl {
  public:
    /* Bit indices of m_flags (names inferred). */
    enum Flag { FLAG_HAS_MATRIX = 0 };

    explicit Impl(const boost::shared_ptr<TVehicleBase> &vehicle);
    ~Impl();

    void Update();
    /* Switches the damage effect when the vehicle's health ratio (fn_801B64F8 over fn_801B6564;
     * names inferred) crosses 0.55 or 0.3. */
    void UpdateEffect();

    /* 0x00 */ boost::shared_ptr<TVehicleBase> m_vehicle;
    /* 0x08 */ UnkBitFlagWord<unsigned long> m_flags;
    /* 0x0C */ int m_stage;
    /* The model matrix the damage effect follows (borrowed from the vehicle's model). */
    /* 0x10 */ const Matrix34 *m_matrix;
    /* 0x14 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
};

Effect::Impl::Impl(const boost::shared_ptr<TVehicleBase> &vehicle) : m_vehicle(vehicle) {
    m_stage = 0;
    m_matrix = 0;
}

Effect::Impl::~Impl() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
}

void Effect::Impl::Update() {
    UpdateEffect();
}

void Effect::Impl::UpdateEffect() {
    if (!m_flags.Test(FLAG_HAS_MATRIX)) {
        return;
    }

    TVehicleBase *vehicle = m_vehicle.get();
    float maxHealth = vehicle->fn_801B6564();
    float ratio = vehicle->fn_801B64F8() / maxHealth;
    int stage = 0;
    if (ratio < 0.55f) {
        stage = 1;
        if (ratio < 0.3f) {
            stage = 2;
        }
    }

    if (m_stage == stage) {
        return;
    }
    m_stage = stage;
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
        m_effect.reset();
    }

    int id = s_effectIds[m_vehicle->fn_801B6938()].damage[m_stage];
    if (id >= 0) {
        m_effect = LaunchEffectFollowingMatrix(EFFECT_LAUNCHER_COMMON, m_matrix, id,
                                               &m_vehicle->GetFrameTime()->scale);
    }
}

Effect::Effect(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle)
    : Task(parent), m_impl(new Impl(vehicle)) {
    m_name = "VehicleEffect";
    m_impl->m_vehicle->field_0x74 = this;
}

Effect::~Effect() {
    m_impl->m_vehicle->field_0x74 = 0;
}

void Effect::Update(float dt) {
    m_impl->Update();
}

void Effect::SetMatrix(const Matrix34 *matrix) {
    m_impl->m_matrix = matrix;
    m_impl->m_flags.Set(Impl::FLAG_HAS_MATRIX);
}

void Effect::PlayDestroyedEffect(const Matrix34 *matrix) {
    int id = s_effectIds[m_impl->m_vehicle->fn_801B6938()].destroyed;
    if (id >= 0) {
        LaunchEffectAtMatrix(EFFECT_LAUNCHER_COMMON, matrix, id,
                             &m_impl->m_vehicle->GetFrameTime()->scale);
    }
}

} // namespace Vehicle
