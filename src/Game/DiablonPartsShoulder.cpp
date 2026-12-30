/* The Boss::Diablon::Parts::Shoulder part (behaviour in the class comment). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/DiablonPartsShoulder.h"
#include "Game/BossEffectId.h"
#include "Game/BossFile.h"
#include "Game/BossMotionId.h"
#include "Game/DiablonEffect.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* The shoulder's model. The motions are in the order of Shoulder::Motion; frame 0 has the id
 * 0x100E. */
static const ModelMotion s_motions[Shoulder::MOTION_COUNT] = {
    {DiablonMotion::GUNLASTBOSSPADR_CLOSE, 0},
    {DiablonMotion::GUNLASTBOSSPADR_OPEN, 0},
};
static const s32 s_frameIds[1] = {0x100E};
static const ModelDesc s_modelDesc = {
    DiablonFile::GUNLASTBOSSPADR_DFF,
    DiablonFile::GUNLASTBOSSPADR_BON,
    s_motions,
    Shoulder::MOTION_COUNT,
    s_frameIds,
    1,
};

/* diablon and its m_effect must be live. The effect request goes through Effect::RequestEffect,
 * which uses the scale of the diablon's m_frameTime as the time-scale source, so that scale must
 * exist; the effect keeps the matrix of frame 0 and that scale as its sources, so both must stay
 * valid while the effect uses them. */
Shoulder::Shoulder(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Matrix34 *matrix)
    : ModelBase(parent, "Shoulder", diablon, &s_modelDesc, matrix) {
    Matrix34 *frameMatrix = GetFrameMatrix(0);
    m_effect = diablon->m_effect->RequestEffect(frameMatrix, DIABLON_EFFECT_BEAMER);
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
        if (m_diablon->m_flags.Test(Diablon::FLAG_BARRIER_ACTIVE)) {
            m_state = STATE_BARRIER_ON_START;
        }
        break;
    case STATE_BARRIER_ON_START:
        EnterBarrierOn();
        m_state++;
        break;
    case STATE_BARRIER_ON:
        if (!m_diablon->m_flags.Test(Diablon::FLAG_BARRIER_ACTIVE)) {
            m_state = STATE_BARRIER_OFF_START;
        }
        break;
    }

    ModelBase::Update(dt);
}

/* Plays MOTION_OPEN unless it is the current one, starts effects 7 and 0xE at frame 0 and plays
 * SE_ZE062_SHIELDON at the diablon's position. m_diablon and its m_effect must be live, with the
 * same time-scale and matrix requirements as the constructor's request. */
void Shoulder::EnterBarrierOn() {
    if (GetMotion() != MOTION_OPEN) {
        PlayMotion(MOTION_OPEN, 0.0f);
    }
    Matrix34 *frameMatrix = GetFrameMatrix(0);
    m_barrierEffect1 = m_diablon->m_effect->RequestEffect(frameMatrix, DIABLON_EFFECT_BEAMACTIVE);
    m_barrierEffect2 =
        m_diablon->m_effect->RequestEffect(frameMatrix, DIABLON_EFFECT_BARRIER_SMALL);
    AudioManager::Instance()->Play(SE_ZE062_SHIELDON, &m_diablon->m_position, 0,
                                   SE_OPTION_POSITION);
}

/* Plays MOTION_CLOSE unless it is the current one, asks effects 7 and 0xE to stop
 * (EffectElement::RequestStop, which also clears their matrix, translation and rotation sources but
 * keeps their time-scale source, so the time-scale storage must stay valid while the stopping
 * effects use it) and forgets them, then plays SE_ZE063_SHIELDOFF at the diablon's position.
 * m_diablon must be live; the locked effect pointers are trusted to be non-null while the effects
 * have not expired. */
void Shoulder::EnterBarrierOff() {
    if (GetMotion() != MOTION_CLOSE) {
        PlayMotion(MOTION_CLOSE, 0.0f);
    }
    if (!m_barrierEffect1.expired()) {
        m_barrierEffect1.lock()->RequestStop();
        m_barrierEffect1.reset();
    }
    if (!m_barrierEffect2.expired()) {
        m_barrierEffect2.lock()->RequestStop();
        m_barrierEffect2.reset();
    }
    AudioManager::Instance()->Play(SE_ZE063_SHIELDOFF, &m_diablon->m_position, 0,
                                   SE_OPTION_POSITION);
}

PartsBase *CreateShoulder(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                          Matrix34 *matrix) {
    return new Shoulder(parent, diablon, matrix);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
