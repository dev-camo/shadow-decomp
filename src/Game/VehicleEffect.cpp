/* Vehicle::Effect, the damage effect task of a vehicle (USA (GUPE8P) 0x8034F1D0-0x8034F66C). File
 * named after the task's name "VehicleEffect". Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first); the state's functions come first and are emitted
 * after the task's. */
#include "Game/VehicleEffect.h"
#include "Game/BirdBase.h"
#include "Game/EffectElement.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "boost/weak_ptr.hpp"

namespace Vehicle {

/* The effects of one vehicle type: the damage effect for each of the three damage stages and the
 * effect fn_8034F1D0 creates when the vehicle is destroyed (-1 for none). */
struct UnkEffectIds_80511B20 {
    /* 0x0 */ int damage[3];
    /* 0xC */ int destroyed;
};

/* By vehicle type (TVehicleBase::fn_801B6938). */
static const UnkEffectIds_80511B20 lbl_80511B20[14] = {
    {{-1, -1, -1}, -1},         {{-1, 0x230, 0x237}, 0x72}, {{-1, 0x230, 0x237}, 0x72},
    {{-1, 0x230, 0x237}, 0x72}, {{-1, 0x2F3, 0x2F6}, 0x72}, {{-1, 0xD2, 0xD4}, 0x72},
    {{-1, 0xD2, 0xD4}, 0x72},   {{-1, 0x2EA, 0x2EC}, 0x72}, {{-1, 0x2E2, 0x2E5}, 0x78},
    {{-1, 0x2E2, 0x2E5}, 0x78}, {{-1, -1, -1}, -1},         {{-1, -1, -1}, -1},
    {{-1, -1, -1}, -1},         {{-1, -1, -1}, -1},
};

/* The state behind a Vehicle::Effect (0x1C bytes; placeholder name after its constructor, the
 * class has no RTTI). Bit 0 of m_flags is set once a matrix has been given (fn_8034F250); the
 * damage effect follows that matrix. */
class UnkEffectState_8034F620 {
  public:
    explicit UnkEffectState_8034F620(const boost::shared_ptr<TVehicleBase> &vehicle);
    ~UnkEffectState_8034F620();

    void Update();
    /* Switches the damage effect when the vehicle's health ratio (fn_801B64F8 over fn_801B6564;
     * names inferred) crosses 0.55 or 0.3. */
    void UpdateEffect();

    /* 0x00 */ boost::shared_ptr<TVehicleBase> m_vehicle;
    /* 0x08 */ UnkBitFlagWord<unsigned long> m_flags;
    /* 0x0C */ int m_stage;
    /* The model matrix the damage effect follows (borrowed from the vehicle's model). */
    /* 0x10 */ const Fn8040Matrix34 *m_matrix;
    /* 0x14 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
};

UnkEffectState_8034F620::UnkEffectState_8034F620(const boost::shared_ptr<TVehicleBase> &vehicle)
    : m_vehicle(vehicle) {
    m_stage = 0;
    m_matrix = 0;
}

/* Matching workaround: #pragma auto_inline on/reset around the state's destructor keeps
 * boost::checked_delete<UnkEffectState_8034F620> out of line (USA (GUPE8P) 0x8034F36C), as in
 * Game/AdvRealSynopsis.cpp. Without it scoped_ptr's destructor (0x8034F320) takes the call in place
 * and the file loses checked_delete. Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
UnkEffectState_8034F620::~UnkEffectState_8034F620() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
}
#pragma auto_inline reset

void UnkEffectState_8034F620::Update() {
    UpdateEffect();
}

void UnkEffectState_8034F620::UpdateEffect() {
    if (!m_flags.Test(0)) {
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

    int id = lbl_80511B20[m_vehicle->fn_801B6938()].damage[m_stage];
    if (id >= 0) {
        m_effect = fn_801D2C28(0, m_matrix, id, m_vehicle->field_0x60 + 1);
    }
}

Effect::Effect(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle)
    : Task(parent), m_state(new UnkEffectState_8034F620(vehicle)) {
    m_name = "VehicleEffect";
    m_state->m_vehicle->field_0x74 = this;
}

Effect::~Effect() {
    m_state->m_vehicle->field_0x74 = 0;
}

void Effect::Update(float dt) {
    m_state->Update();
}

} // namespace Vehicle

void fn_8034F250(void *arg0, Fn8040Matrix34 *matrix) {
    Vehicle::Effect *effect = static_cast<Vehicle::Effect *>(arg0);
    effect->m_state->m_matrix = matrix;
    effect->m_state->m_flags.Set(0);
}

namespace Vehicle {

void Effect::fn_8034F1D0(const Fn8040Matrix34 *matrix) {
    int id = lbl_80511B20[m_state->m_vehicle->fn_801B6938()].destroyed;
    if (id >= 0) {
        fn_801D2B74(0, matrix, id, m_state->m_vehicle->field_0x60 + 1);
    }
}

} // namespace Vehicle
