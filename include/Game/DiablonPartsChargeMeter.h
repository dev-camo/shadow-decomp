#ifndef GAME_DIABLONPARTSCHARGEMETER_H
#define GAME_DIABLONPARTSCHARGEMETER_H

#include "Game/Diablon.h"
#include "Game/DiablonPartsModelBase.h"
#include "Game/EffectElement.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* Boss::Diablon::Parts::ChargeMeter (class name from RTTI, with ModelBase as its only base): one
 * of the two meters that show the boss's charge level (the diablon's field_0xD0, kept in 0 to 5 by
 * fn_802D9664). Body creates meter 0 at its node 1 (fn_802D80A0) and meter 1 at its node 2
 * (fn_802D8044); the meter's index selects its model description and its list of six effect ids,
 * one per level. Whenever the level differs from m_level, the level of its last request, Update
 * caches the level, stops its effect and requests the id for that level at the matrix its model
 * follows. Method and member names are inferred, as are the pointer, reference and const
 * spellings. The factories allocate 0x38 bytes. */
class ChargeMeter : public ModelBase {
  public:
    /* index must be 0 or 1: it indexes the meter table without a check. Body passes a non-null
     * matrix, so ModelBase's constructor also needs its 0x38-byte model allocation to succeed: it
     * keeps the allocation result at 0x24 even when it is null and then gives the model the matrix
     * through fn_802DA7DC (USA 0x802DABD0), which writes to the model without a check. */
    ChargeMeter(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, int index,
                Fn8040Matrix34 *matrix);
    virtual ~ChargeMeter();
    virtual void Update(float dt);

    /* The meter's effect id for each charge level (0 to 5). */
    /* 0x28 */ const s32 *m_effectIds;
    /* The charge level of the last effect request, -1 until the first update. Update caches it
     * before the request, so when the request returns an empty handle or the effect later
     * expires, later updates at the same level request nothing and the meter shows no effect. */
    /* 0x2C */ s32 m_level;
    /* The weak handle that the request for m_level returned (possibly empty or expired). */
    /* 0x30 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
};
CHECK_SIZEOF(Boss::Diablon::Parts::ChargeMeter, 0x38);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

extern "C" {
/* Create ChargeMeter 0 (fn_802D80A0) or 1 (fn_802D8044) beneath parent following matrix and
 * return it, or null when the allocation of the ChargeMeter itself fails. With a non-null matrix
 * (as Body passes) the inner model allocation must succeed (see the constructor). The return type
 * and pointer spellings are inferred. */
Boss::Diablon::Parts::PartsBase *
fn_802D8044(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix);
Boss::Diablon::Parts::PartsBase *
fn_802D80A0(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix);
}

#endif
