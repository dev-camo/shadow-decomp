/* The Boss::Diablon::Parts::ChargeMeter part (behaviour in the class comment). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/DiablonPartsChargeMeter.h"
#include "Game/DiablonEffect.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* The effect ids of meter 0 and meter 1 for each charge level. */
static const s32 s_effectIds0[6] = {0x1D, 0x2B, 0x2C, 0x2D, 0x2E, 0x2F};
static const s32 s_effectIds1[6] = {0x1B, 0x26, 0x27, 0x28, 0x29, 0x2A};

/* The models of meter 0 and meter 1: no motion player (field_0x4 is -1), motions or frames. */
static const UnkDiablonModelDesc_80501B38 s_modelDesc0 = {5, -1, 0, 0, 0, 0};
static const UnkDiablonModelDesc_80501B38 s_modelDesc1 = {6, -1, 0, 0, 0, 0};

/* What the meter index selects (type and member names inferred). */
struct UnkChargeMeterDesc_80558B28 {
    /* 0x0 */ const UnkDiablonModelDesc_80501B38 *modelDesc;
    /* 0x4 */ const s32 *effectIds;
};
CHECK_SIZEOF(Boss::Diablon::Parts::UnkChargeMeterDesc_80558B28, 0x8);

/* Indexed by the meter index. The original keeps the table in .data, so it is not const. */
static UnkChargeMeterDesc_80558B28 s_meters[2] = {
    {&s_modelDesc0, s_effectIds0},
    {&s_modelDesc1, s_effectIds1},
};

ChargeMeter::ChargeMeter(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, int index,
                         Fn8040Matrix34 *matrix)
    : ModelBase(parent, "ChargeMeter", diablon, s_meters[index].modelDesc, matrix) {
    m_level = -1;
    m_effectIds = s_meters[index].effectIds;
}

/* Deactivates the effect while it has not expired (its locked pointer is trusted to be non-null
 * then). */
ChargeMeter::~ChargeMeter() {
    if (!m_effect.expired()) {
        m_effect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
}

/* m_diablon and its m_effect must be live, and the diablon's field_0xD0 must be in 0 to 5
 * (fn_802D9664 keeps it there) because it indexes m_effectIds. The request goes through
 * Effect::fn_802DC998, which uses the float after the one that the diablon's field_0x60 points to
 * as the time-scale source, so that float must exist. The effect keeps the matrix the model
 * follows (Body's node 1 or 2) and that time-scale storage as its sources, so both must stay valid
 * while the effect uses them; a level change only marks the old effect as asked to stop and does
 * not detach them. */
void ChargeMeter::Update(float dt) {
    ModelBase::Update(dt);
    s32 level = m_diablon->field_0xD0;
    if (m_level != level) {
        m_level = level;
        if (!m_effect.expired()) {
            m_effect.lock()->SetFlags(::Effect::System::ELEMENT_STOP_REQUESTED);
            m_effect.reset();
        }
        Fn8040Matrix34 *matrix = fn_802DA7E8();
        m_effect = m_diablon->m_effect->fn_802DC998(matrix, m_effectIds[m_level]);
    }
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss

extern "C" Boss::Diablon::Parts::PartsBase *
fn_802D80A0(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix) {
    return new Boss::Diablon::Parts::ChargeMeter(parent, diablon, 0, matrix);
}

extern "C" Boss::Diablon::Parts::PartsBase *
fn_802D8044(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix) {
    return new Boss::Diablon::Parts::ChargeMeter(parent, diablon, 1, matrix);
}
