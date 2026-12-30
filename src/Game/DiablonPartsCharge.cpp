/* The Boss::Diablon::Parts::Charge part (behaviour in the class comment). File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/DiablonPartsCharge.h"
#include "Game/BossEffectId.h"
#include "Game/DiablonEffect.h"
#include "Game/MessageManager.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* The id of the level effect for each charge level (0 to 5); -1 shows none. The original keeps the
 * table in .data, so it is not const. */
static s32 s_levelEffectIds[6] = {
    -1, -1, -1, DIABLON_EFFECT_CHARGED_HALF, DIABLON_EFFECT_CHARGED_HALF, DIABLON_EFFECT_CHARGED};

Charge::Charge(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Matrix34 *matrix)
    : PartsBase(parent, "Charge", diablon) {
    m_matrix = matrix;
    m_timer = 0.0f;
    m_levelEffectId = -1;
    m_flags.Clear();
}

/* Deactivates both effects while they have not expired (their locked pointers are trusted to be
 * non-null then) and stops the charging sound. */
Charge::~Charge() {
    if (!m_riseEffect.expired()) {
        m_riseEffect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
    if (!m_levelEffect.expired()) {
        m_levelEffect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
    m_sound.Stop();
}

/* m_diablon, its m_params and m_effect must be live, and the diablon's m_chargeLevel must be in 0
 * to 5 (Diablon::AddChargeLevel keeps it there) because it indexes s_levelEffectIds. Both effect
 * requests go through Effect::RequestEffect, which uses the scale of the diablon's m_frameTime as
 * the time-scale source, so that scale must exist. An effect it starts keeps m_matrix (Body's frame
 * 7) and that scale as its sources, so both must stay valid while the effect uses them;
 * StopLevelEffect only marks the level effect as asked to stop and does not detach those
 * sources. */
void Charge::Update(float dt) {
    if (m_diablon->m_flags.Test(Diablon::FLAG_CHARGING) && m_diablon->m_chargeLevel < 5) {
        if (m_flags.Test(FLAG_SEND_CHARGE_START_MESSAGE)) {
            m_flags.Reset(FLAG_SEND_CHARGE_START_MESSAGE);
            MessageManager *manager = MessageManager::Instance();
            manager->EntryMessage(m_diablon->m_params->chargeStartMessageId, 0, 1, 0);
        }
        if (m_sound.m_owner == 0) {
            m_sound = PlayLoopFollowing(SE_ZE046_CHARGING_LP, &m_diablon->m_position, this);
        }
        m_timer += dt;
        if (m_timer >= m_diablon->m_params->chargeInterval) {
            m_timer -= m_diablon->m_params->chargeInterval;
            m_diablon->AddChargeLevel(1);
            m_riseEffect = m_diablon->m_effect->RequestEffect(m_matrix, DIABLON_EFFECT_CHARGING);
            if (m_diablon->m_chargeLevel >= 5) {
                MessageManager *manager = MessageManager::Instance();
                manager->EntryMessage(m_diablon->m_params->chargeFullMessageId, 0, 1, 0);
                AudioManager::Instance()->Play(SE_ZE047_CHARGED, &m_diablon->m_position, 0,
                                               SE_OPTION_POSITION);
            }
        }
    } else if (m_sound.m_owner != 0) {
        m_sound.Stop();
    }

    s32 level = m_diablon->m_chargeLevel;
    if (m_levelEffectId != s_levelEffectIds[level]) {
        StopLevelEffect();
        m_levelEffectId = s_levelEffectIds[level];
        if (m_levelEffectId >= 0) {
            m_levelEffect = m_diablon->m_effect->RequestEffect(m_matrix, m_levelEffectId);
        }
    }
}

/* TYPE_CONSUME_BEAM_CHARGE lowers the charge level by one; TYPE_CONSUME_BOMB_CHARGE lowers it by
 * five, sets FLAG_SEND_CHARGE_START_MESSAGE in m_flags and restarts the timer; TYPE_DEFEAT_START
 * stops the level effect and clears Diablon::FLAG_CHARGING. m_diablon must be live. */
void Charge::OnAction(const Action &action) {
    switch (action.m_type) {
    case Action::TYPE_CONSUME_BEAM_CHARGE:
        m_diablon->AddChargeLevel(-1);
        break;
    case Action::TYPE_CONSUME_BOMB_CHARGE:
        m_diablon->AddChargeLevel(-5);
        m_flags.Set(FLAG_SEND_CHARGE_START_MESSAGE);
        m_timer = 0.0f;
        break;
    case Action::TYPE_DEFEAT_START:
        StopLevelEffect();
        m_diablon->m_flags.Reset(Diablon::FLAG_CHARGING);
        break;
    }
}

/* Marks the level effect as asked to stop (without clearing its matrix, translation and rotation
 * sources, which EffectElement::RequestStop also does) and forgets it; its locked pointer is
 * trusted to be non-null while it has not expired. */
void Charge::StopLevelEffect() {
    if (!m_levelEffect.expired()) {
        m_levelEffect.lock()->SetFlags(::Effect::System::ELEMENT_STOP_REQUESTED);
        m_levelEffect.reset();
    }
}

PartsBase *CreateCharge(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                        Matrix34 *matrix) {
    return new Charge(parent, diablon, matrix);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
