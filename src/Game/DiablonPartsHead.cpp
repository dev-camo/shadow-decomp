/* The Boss::Diablon::Parts::Head part (behaviour in the class comment). File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/DiablonPartsHead.h"
#include "Game/BossEffectId.h"
#include "Game/BossFile.h"
#include "Game/CharInfo.h"
#include "Game/DiablonEffect.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* The head's model: no motion player (boneResourceId is -1), motions or frames. */
static const ModelDesc s_modelDesc = {DiablonFile::GUNLASTBOSSEYE_DFF, -1, 0, 0, 0, 0};

/* diablon and its m_effect must be live. Both effect requests go through Effect::RequestEffect,
 * which uses the scale of the diablon's m_frameTime as the time-scale source, so that scale must
 * exist; the effects keep the matrix the model follows (Body's frame 0) and that scale as their
 * sources, so both must stay valid while the effects use them. */
Head::Head(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Matrix34 *matrix,
           Matrix34 *targetMatrix)
    : ModelBase(parent, "Head", diablon, &s_modelDesc, matrix), m_targetMatrix(targetMatrix) {
    Matrix34 *rootMatrix = GetRootMatrix();
    m_headEffect = diablon->m_effect->RequestEffect(rootMatrix, DIABLON_EFFECT_BEAMER_C);
    m_chargeEffectId = DIABLON_EFFECT_EFGUNLBEYE;
    m_chargeEffect = diablon->m_effect->RequestEffect(rootMatrix, m_chargeEffectId);
    m_target = Target::Create(boost::weak_ptr<CharInfo>(diablon),
                              Target::Status::Homing | Target::Status::Weapon |
                                  Target::Status::LookAt | Target::Status::GroupGun);
}

/* Deactivates both effects while they have not expired (their locked pointers are trusted to be
 * non-null then). */
Head::~Head() {
    if (!m_headEffect.expired()) {
        m_headEffect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
    if (!m_chargeEffect.expired()) {
        m_chargeEffect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
}

/* m_diablon and its m_effect must be live, m_target must not be null and m_targetMatrix must point
 * at a live matrix. A change of effect asks the old effect to stop (EffectElement::RequestStop,
 * which also clears its matrix, translation and rotation sources but keeps its time-scale source,
 * so the time-scale storage must stay valid while the stopping effect uses it) and then replaces
 * the handle with the new request, which has the same time-scale and matrix requirements as the
 * constructor's. */
void Head::Update(float dt) {
    ModelBase::Update(dt);

    s32 chargeEffectId = DIABLON_EFFECT_EFGUNLBEYE;
    if (m_diablon->m_chargeLevel >= 5) {
        chargeEffectId = DIABLON_EFFECT_EFGUNLBEYE_MAX;
    }
    if (m_chargeEffectId != chargeEffectId) {
        if (!m_chargeEffect.expired()) {
            m_chargeEffect.lock()->RequestStop();
        }
        m_chargeEffectId = chargeEffectId;
        m_chargeEffect = m_diablon->m_effect->RequestEffect(GetRootMatrix(), m_chargeEffectId);
    }

    Vector3 position = GetTranslation(m_targetMatrix);
    m_target->SetPosition(position);
}

PartsBase *CreateHead(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                      Matrix34 *matrix, Matrix34 *targetMatrix) {
    return new Head(parent, diablon, matrix, targetMatrix);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
