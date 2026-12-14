/* The Boss::Diablon::Parts::Shoulder part (behaviour in the class comment). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/DiablonPartsShoulder.h"
#include "Game/DiablonEffect.h"
#include "Game/UnkSoundManager_80053164.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* The shoulder's model: motion 0 is entry 0x10 and motion 1 entry 0x11 of the model's motions,
 * and node 0 is frame 0x100E. */
static const UnkDiablonModelMotion_80501A2C s_motions[2] = {
    {0x10, 0},
    {0x11, 0},
};
static const s32 s_frameIds[1] = {0x100E};
static const UnkDiablonModelDesc_80501B38 s_modelDesc = {
    4, 0xB, s_motions, 2, s_frameIds, 1,
};

/* diablon and its m_effect must be live. The effect request goes through Effect::fn_802DC998,
 * which uses the float after the one that the diablon's field_0x60 points to as the time-scale
 * source, so that float must exist; the effect keeps the matrix of node 0 and that time-scale
 * storage as its sources, so both must stay valid while the effect uses them. */
Shoulder::Shoulder(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                   Fn8040Matrix34 *matrix)
    : ModelBase(parent, "Shoulder", diablon, &s_modelDesc, matrix) {
    Fn8040Matrix34 *nodeMatrix = fn_802DA7B8(0);
    m_effect = diablon->m_effect->fn_802DC998(nodeMatrix, 5);
    m_state = STATE_BARRIER_OFF_START;
}

/* Deactivates the three effects while they have not expired (their locked pointers are trusted to
 * be non-null then), then runs EnterBarrierOff, so m_diablon must still be live. */
Shoulder::~Shoulder() {
    if (!m_effect.expired()) {
        m_effect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
    if (!m_barrierEffect1.expired()) {
        m_barrierEffect1.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
    if (!m_barrierEffect2.expired()) {
        m_barrierEffect2.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
    EnterBarrierOff();
}

/* Steps the state machine (each start state runs its Enter method once and moves on), then
 * updates the model. m_diablon must be live. */
void Shoulder::Update(float dt) {
    switch (m_state) {
    case STATE_BARRIER_OFF_START:
        EnterBarrierOff();
        m_state++;
        break;
    case STATE_BARRIER_OFF:
        if (m_diablon->field_0x88.Test(2)) {
            m_state = STATE_BARRIER_ON_START;
        }
        break;
    case STATE_BARRIER_ON_START:
        EnterBarrierOn();
        m_state++;
        break;
    case STATE_BARRIER_ON:
        if (!m_diablon->field_0x88.Test(2)) {
            m_state = STATE_BARRIER_OFF_START;
        }
        break;
    }

    ModelBase::Update(dt);
}

/* Plays motion 1 unless it is the current one, starts effects 7 and 0xE at node 0 and plays sound
 * 0x7E3E at the diablon's position. m_diablon and its m_effect must be live, with the same
 * time-scale and matrix requirements as the constructor's request. */
void Shoulder::EnterBarrierOn() {
    if (fn_802DA800() != 1) {
        fn_802DA880(1, 0.0f);
    }
    Fn8040Matrix34 *nodeMatrix = fn_802DA7B8(0);
    m_barrierEffect1 = m_diablon->m_effect->fn_802DC998(nodeMatrix, 7);
    m_barrierEffect2 = m_diablon->m_effect->fn_802DC998(nodeMatrix, 0xE);
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7E3E, &m_diablon->m_position, 0,
                1);
}

/* Plays motion 0 unless it is the current one, asks effects 7 and 0xE to stop
 * (EffectElement::RequestStop, which also clears their matrix, translation and rotation sources
 * but keeps their time-scale source, so the time-scale storage must stay valid while the stopping
 * effects use it) and forgets them, then plays sound 0x7E3F at the diablon's position. m_diablon
 * must be live; the locked effect pointers are trusted to be non-null while the effects have not
 * expired. */
void Shoulder::EnterBarrierOff() {
    if (fn_802DA800() != 0) {
        fn_802DA880(0, 0.0f);
    }
    if (!m_barrierEffect1.expired()) {
        m_barrierEffect1.lock()->RequestStop();
        m_barrierEffect1.reset();
    }
    if (!m_barrierEffect2.expired()) {
        m_barrierEffect2.lock()->RequestStop();
        m_barrierEffect2.reset();
    }
    fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7E3F, &m_diablon->m_position, 0,
                1);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss

extern "C" Boss::Diablon::Parts::PartsBase *
fn_802D86B4(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix) {
    return new Boss::Diablon::Parts::Shoulder(parent, diablon, matrix);
}
