#ifndef GAME_DIABLONPARTSSHOULDER_H
#define GAME_DIABLONPARTSSHOULDER_H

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

/* Boss::Diablon::Parts::Shoulder (class name from RTTI, with ModelBase as its only base): one of
 * the boss's two shoulders, which Body creates at its nodes 3 and 4. The constructor starts effect
 * 5 at the model's node 0. Update follows bit 2 of the diablon's field_0x88, which Barrier sets
 * while the barrier is enabled: when the bit is set it plays motion 1, starts effects 7 and 0xE at
 * node 0 and plays sound 0x7E3E (EnterBarrierOn); when it is clear again it plays motion 0, stops
 * those effects and plays sound 0x7E3F (EnterBarrierOff). The constructor starts in
 * STATE_BARRIER_OFF_START, so the first update also runs EnterBarrierOff and plays that sound, and
 * the destructor runs it once more. Method, member and state names are inferred, as are the
 * pointer, reference and const spellings. The factory allocates 0x44 bytes. */
class Shoulder : public ModelBase {
  public:
    enum State {
        STATE_BARRIER_OFF_START = 0,
        STATE_BARRIER_OFF = 1,
        STATE_BARRIER_ON_START = 100,
        STATE_BARRIER_ON = 101
    };

    /* Body passes a non-null matrix, so ModelBase's constructor also needs its 0x38-byte model
     * allocation to succeed: it keeps the allocation result at 0x24 even when it is null and then
     * gives the model the matrix through fn_802DA7DC (USA 0x802DABD0), which writes to the model
     * without a check. */
    Shoulder(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Fn8040Matrix34 *matrix);
    virtual ~Shoulder();
    virtual void Update(float dt);

    void EnterBarrierOff();
    void EnterBarrierOn();

    /* Effect 5, started by the constructor. */
    /* 0x28 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
    /* Effects 7 and 0xE, started by EnterBarrierOn and stopped by EnterBarrierOff. */
    /* 0x30 */ boost::weak_ptr< ::Effect::System::EffectElement> m_barrierEffect1;
    /* 0x38 */ boost::weak_ptr< ::Effect::System::EffectElement> m_barrierEffect2;
    /* 0x40 */ s32 m_state;
};
CHECK_SIZEOF(Boss::Diablon::Parts::Shoulder, 0x44);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

extern "C" {
/* Creates a Shoulder part beneath parent following matrix and returns it, or null when the
 * allocation of the Shoulder itself fails. With a non-null matrix (as Body passes) the inner model
 * allocation must succeed (see the constructor). The return type and pointer spellings are
 * inferred. */
Boss::Diablon::Parts::PartsBase *
fn_802D86B4(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix);
}

#endif
