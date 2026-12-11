#ifndef GAME_DIABLONPARTSHEAD_H
#define GAME_DIABLONPARTSHEAD_H

#include "Game/Diablon.h"
#include "Game/DiablonPartsModelBase.h"
#include "Game/EffectElement.h"
#include "Game/Target.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* Boss::Diablon::Parts::Head (class name from RTTI, with ModelBase as its only base): the boss's
 * head, which Body creates at its node 0 with its node 6 as the target matrix. The constructor
 * starts effect 0xC and effect 0x1E at the matrix its model follows and creates a Target (with
 * fn_801E7128 and 0x12C00) for the diablon. Update selects effect 0x30 while the charge level
 * (the diablon's field_0xD0) is 5 and effect 0x1E below that; when the selection differs from
 * m_chargeEffectId, the id of the last request, it stops the second effect, caches the new id
 * and requests that effect in its place. Update also moves the Target to the translation of the
 * target matrix. Method and member names are inferred, as are the pointer, reference and const
 * spellings. The factory allocates 0x48 bytes. */
class Head : public ModelBase {
  public:
    /* Body passes a non-null matrix, so ModelBase's constructor also needs its 0x38-byte model
     * allocation to succeed: it keeps the allocation result at 0x24 even when it is null and then
     * gives the model the matrix through fn_802DA7DC (USA 0x802DABD0), which writes to the model
     * without a check. */
    Head(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Fn8040Matrix34 *matrix,
         Fn8040Matrix34 *targetMatrix);
    virtual ~Head();
    virtual void Update(float dt);

    /* Effect 0xC, started by the constructor. */
    /* 0x28 */ boost::weak_ptr< ::Effect::System::EffectElement> m_headEffect;
    /* The weak handle that the last request for m_chargeEffectId returned (possibly empty or
     * expired). */
    /* 0x30 */ boost::weak_ptr< ::Effect::System::EffectElement> m_chargeEffect;
    /* The id of the last request for m_chargeEffect: 0x1E, or 0x30 while the charge level is 5.
     * Update caches it before the request, so when the request returns an empty handle or the
     * effect later expires, later updates with the same selection request nothing. */
    /* 0x38 */ s32 m_chargeEffectId;
    /* The matrix whose translation Update gives m_target (Body's node 6). */
    /* 0x3C */ Fn8040Matrix34 *m_targetMatrix;
    /* 0x40 */ boost::shared_ptr<Target> m_target;
};
CHECK_SIZEOF(Boss::Diablon::Parts::Head, 0x48);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

extern "C" {
/* Creates the Head part beneath parent following matrix, with targetMatrix as its target matrix,
 * and returns it, or null when the allocation of the Head itself fails. With a non-null matrix
 * (as Body passes) the inner model allocation must succeed (see the constructor). The return type
 * and pointer spellings are inferred. */
Boss::Diablon::Parts::PartsBase *
fn_802D82F0(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix,
            Fn8040Matrix34 *targetMatrix);
}

#endif
