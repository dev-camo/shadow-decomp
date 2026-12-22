/* The Boss::Diablon::Parts::Charge part (behaviour in the class comment). File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/DiablonPartsCharge.h"
#include "Game/DiablonEffect.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/UnkSoundManager_80053164.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* The id of the level effect for each charge level (0 to 5); -1 shows none. The original keeps the
 * table in .data, so it is not const. */
static s32 s_levelEffectIds[6] = {-1, -1, -1, 0x21, 0x21, 0x54};

Charge::Charge(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Fn8040Matrix34 *matrix)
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
    m_sound.fn_801D455C();
}

/* m_diablon, its m_params and m_effect must be live, and the diablon's field_0xD0 must be in 0 to
 * 5 (fn_802D9664 keeps it there) because it indexes s_levelEffectIds. Both effect requests go
 * through Effect::fn_802DC998, which uses the float after the one that the diablon's field_0x60
 * points to as the time-scale source, so that float must exist. An effect it starts keeps
 * m_matrix (Body's node 7) and that time-scale storage as its sources, so both must stay valid
 * while the effect uses them; StopLevelEffect only marks the level effect as asked to stop and
 * does not detach those sources. */
void Charge::Update(float dt) {
    if (m_diablon->field_0x88.Test(1) && m_diablon->field_0xD0 < 5) {
        if (m_flags.Test(0)) {
            m_flags.Reset(0);
            UnkManager_80109D64 *manager = UnkManager_80109D64::Instance();
            fn_801FAF00(manager, m_diablon->m_params->field_0xB8, 0, 1, 0);
        }
        if (m_sound.field_0x0 == 0) {
            m_sound = fn_801D3DC8(0x7E2E, &m_diablon->m_position, this);
        }
        m_timer += dt;
        if (m_timer >= m_diablon->m_params->field_0x04) {
            m_timer -= m_diablon->m_params->field_0x04;
            fn_802D9664(m_diablon.get(), 1);
            m_riseEffect = m_diablon->m_effect->fn_802DC998(m_matrix, 0x1F);
            if (m_diablon->field_0xD0 >= 5) {
                UnkManager_80109D64 *manager = UnkManager_80109D64::Instance();
                fn_801FAF00(manager, m_diablon->m_params->field_0xBC, 0, 1, 0);
                fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7E2F,
                            &m_diablon->m_position, 0, 1);
            }
        }
    } else if (m_sound.field_0x0 != 0) {
        m_sound.fn_801D455C();
    }

    s32 level = m_diablon->field_0xD0;
    if (m_levelEffectId != s_levelEffectIds[level]) {
        StopLevelEffect();
        m_levelEffectId = s_levelEffectIds[level];
        if (m_levelEffectId >= 0) {
            m_levelEffect = m_diablon->m_effect->fn_802DC998(m_matrix, m_levelEffectId);
        }
    }
}

/* Kind 13 lowers the charge level by one; kind 14 lowers it by five, sets bit 0 of m_flags and
 * restarts the timer; kind 12 stops the level effect and clears bit 1 of the diablon's field_0x88
 * (charging). m_diablon must be live. */
void Charge::OnAction(const Action &action) {
    switch (action.m_type) {
    case 13:
        fn_802D9664(m_diablon.get(), -1);
        break;
    case 14:
        fn_802D9664(m_diablon.get(), -5);
        m_flags.Set(0);
        m_timer = 0.0f;
        break;
    case 12:
        StopLevelEffect();
        m_diablon->field_0x88.Clear(1);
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

} // namespace Parts
} // namespace Diablon
} // namespace Boss

extern "C" Boss::Diablon::Parts::PartsBase *
fn_802D7B64(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix) {
    return new Boss::Diablon::Parts::Charge(parent, diablon, matrix);
}
