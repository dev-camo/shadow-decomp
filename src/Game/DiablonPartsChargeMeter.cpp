/* The Boss::Diablon::Parts::ChargeMeter part (behaviour in the class comment). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/DiablonPartsChargeMeter.h"
#include "Game/BossEffectId.h"
#include "Game/BossFile.h"
#include "Game/DiablonEffect.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* The effect ids of the left and the right meter for each charge level. */
static const s32 s_leftEffectIds[6] = {
    DIABLON_EFFECT_EFGUNLBPANEL_L000, DIABLON_EFFECT_EFGUNLBPANEL_L020,
    DIABLON_EFFECT_EFGUNLBPANEL_L040, DIABLON_EFFECT_EFGUNLBPANEL_L060,
    DIABLON_EFFECT_EFGUNLBPANEL_L080, DIABLON_EFFECT_EFGUNLBPANEL_L100};
static const s32 s_rightEffectIds[6] = {
    DIABLON_EFFECT_EFGUNLBPANEL_R000, DIABLON_EFFECT_EFGUNLBPANEL_R020,
    DIABLON_EFFECT_EFGUNLBPANEL_R040, DIABLON_EFFECT_EFGUNLBPANEL_R060,
    DIABLON_EFFECT_EFGUNLBPANEL_R080, DIABLON_EFFECT_EFGUNLBPANEL_R100};

/* The models of the left and the right meter, GUNLASTBOSSPL.DFF and GUNLASTBOSSPR.DFF: no motion
 * player (boneResourceId is -1), motions or frames. */
static const ModelDesc s_leftModelDesc = {DiablonFile::GUNLASTBOSSPL_DFF, -1, 0, 0, 0, 0};
static const ModelDesc s_rightModelDesc = {DiablonFile::GUNLASTBOSSPR_DFF, -1, 0, 0, 0, 0};

/* What the meter index selects (type and member names inferred). */
struct ChargeMeterDesc {
    /* 0x0 */ const ModelDesc *modelDesc;
    /* 0x4 */ const s32 *effectIds;
};
CHECK_SIZEOF(Boss::Diablon::Parts::ChargeMeterDesc, 0x8);

/* Indexed by the meter index. The original keeps the table in .data, so it is not const. */
static ChargeMeterDesc s_meters[2] = {
    {&s_leftModelDesc, s_leftEffectIds},
    {&s_rightModelDesc, s_rightEffectIds},
};

ChargeMeter::ChargeMeter(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, int index,
                         Matrix34 *matrix)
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

/* m_diablon and its m_effect must be live, and the diablon's m_chargeLevel must be in 0 to 5
 * (Diablon::AddChargeLevel keeps it there) because it indexes m_effectIds. The request goes through
 * Effect::RequestEffect, which uses the scale of the diablon's m_frameTime as the time-scale
 * source, so that scale must exist. The effect keeps the matrix the model follows (Body's frame 1
 * or 2) and that scale as its sources, so both must stay valid while the effect uses them; a level
 * change only marks the old effect as asked to stop and does not detach them. */
void ChargeMeter::Update(float dt) {
    ModelBase::Update(dt);
    s32 level = m_diablon->m_chargeLevel;
    if (m_level != level) {
        m_level = level;
        if (!m_effect.expired()) {
            m_effect.lock()->SetFlags(::Effect::System::ELEMENT_STOP_REQUESTED);
            m_effect.reset();
        }
        Matrix34 *matrix = GetRootMatrix();
        m_effect = m_diablon->m_effect->RequestEffect(matrix, m_effectIds[m_level]);
    }
}

PartsBase *CreateLeftChargeMeter(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                                 Matrix34 *matrix) {
    return new ChargeMeter(parent, diablon, 0, matrix);
}

PartsBase *CreateRightChargeMeter(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                                  Matrix34 *matrix) {
    return new ChargeMeter(parent, diablon, 1, matrix);
}

} // namespace Parts
} // namespace Diablon
} // namespace Boss
