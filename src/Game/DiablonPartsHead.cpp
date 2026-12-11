/* The Boss::Diablon::Parts::Head part (behaviour in the class comment). File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/DiablonPartsHead.h"
#include "Game/CharInfo.h"
#include "Game/DiablonEffect.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* The head's model: no motion player (field_0x4 is -1), motions or frames. */
static const UnkDiablonModelDesc_80501B38 s_modelDesc = {3, -1, 0, 0, 0, 0};

/* diablon and its m_effect must be live. Both effect requests go through Effect::fn_802DC998,
 * which uses the float after the one that the diablon's field_0x60 points to as the time-scale
 * source, so that float must exist; the effects keep the matrix the model follows (Body's node 0)
 * and that time-scale storage as their sources, so both must stay valid while the effects use
 * them. */
Head::Head(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Fn8040Matrix34 *matrix,
           Fn8040Matrix34 *targetMatrix)
    : ModelBase(parent, "Head", diablon, &s_modelDesc, matrix), m_targetMatrix(targetMatrix) {
    Fn8040Matrix34 *rootMatrix = fn_802DA7E8();
    m_headEffect = diablon->m_effect->fn_802DC998(rootMatrix, 0xC);
    m_chargeEffectId = 0x1E;
    m_chargeEffect = diablon->m_effect->fn_802DC998(rootMatrix, m_chargeEffectId);
    m_target = fn_801E7128(boost::weak_ptr<CharInfo>(diablon), 0x12C00);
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

    s32 chargeEffectId = 0x1E;
    if (m_diablon->field_0xD0 >= 5) {
        chargeEffectId = 0x30;
    }
    if (m_chargeEffectId != chargeEffectId) {
        if (!m_chargeEffect.expired()) {
            m_chargeEffect.lock()->RequestStop();
        }
        m_chargeEffectId = chargeEffectId;
        m_chargeEffect = m_diablon->m_effect->fn_802DC998(fn_802DA7E8(), m_chargeEffectId);
    }

    Fn8040Vector3 position = fn_8040FB08(m_targetMatrix);
    fn_800CCE38(m_target.get(), position);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss

extern "C" Boss::Diablon::Parts::PartsBase *
fn_802D82F0(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix,
            Fn8040Matrix34 *targetMatrix) {
    return new Boss::Diablon::Parts::Head(parent, diablon, matrix, targetMatrix);
}
