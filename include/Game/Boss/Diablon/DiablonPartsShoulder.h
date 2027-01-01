#ifndef GAME_BOSS_DIABLON_DIABLONPARTSSHOULDER_H
#define GAME_BOSS_DIABLON_DIABLONPARTSSHOULDER_H

#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Boss/Diablon/DiablonPartsModelBase.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* Boss::Diablon::Parts::Shoulder (class name from RTTI, with ModelBase as its only base): one of
 * the boss's two shoulders, which Body creates at its frames 3 and 4. The constructor starts
 * DIABLON_EFFECT_BEAMER at the model's frame 0. Update follows Diablon::FLAG_BARRIER_ACTIVE, which
 * Barrier sets while the barrier is enabled: when the bit is set it plays MOTION_OPEN, starts
 * DIABLON_EFFECT_BEAMACTIVE and DIABLON_EFFECT_BARRIER_SMALL at frame 0 and plays SE_ZE062_SHIELDON
 * (EnterBarrierOn); when it is clear again it plays MOTION_CLOSE, stops those effects and plays
 * SE_ZE063_SHIELDOFF (EnterBarrierOff). The constructor starts in STATE_BARRIER_OFF_START, so the
 * first update also runs EnterBarrierOff and plays that sound, and the destructor runs it once
 * more. Method, member and state names are inferred, as are the pointer, reference and const
 * spellings. The factory allocates 0x44 bytes. */
class Shoulder : public ModelBase {
  public:
    enum State {
        STATE_BARRIER_OFF_START = 0,
        STATE_BARRIER_OFF = 1,
        STATE_BARRIER_ON_START = 100,
        STATE_BARRIER_ON = 101
    };
    /* The rows of the motion table (names inferred from the motions' names in the file). */
    enum Motion { MOTION_CLOSE = 0, MOTION_OPEN = 1, MOTION_COUNT = 2 };

    /* Body passes a non-null matrix, so ModelBase's constructor also needs its 0x38-byte model
     * allocation to succeed: it keeps the allocation result at 0x24 even when it is null and then
     * gives the model the matrix through SetRootMatrix (USA 0x802DABD0), which writes to the model
     * without a check. */
    Shoulder(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Matrix34 *matrix);
    virtual ~Shoulder();
    virtual void Update(float dt);

    void EnterBarrierOff();
    void EnterBarrierOn();

    /* DIABLON_EFFECT_BEAMER, started by the constructor. */
    /* 0x28 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
    /* DIABLON_EFFECT_BEAMACTIVE and DIABLON_EFFECT_BARRIER_SMALL, started by EnterBarrierOn and
     * stopped by EnterBarrierOff. */
    /* 0x30 */ boost::weak_ptr< ::Effect::System::EffectElement> m_barrierEffect1;
    /* 0x38 */ boost::weak_ptr< ::Effect::System::EffectElement> m_barrierEffect2;
    /* 0x40 */ s32 m_state;
};
CHECK_SIZEOF_GC(Boss::Diablon::Parts::Shoulder, 0x44);
CHECK_SIZEOF_PS2(Boss::Diablon::Parts::Shoulder, 0x40);

/* Creates a Shoulder part beneath parent following matrix and returns it, or null when the
 * allocation of the Shoulder itself fails. With a non-null matrix (as Body passes) the inner model
 * allocation must succeed (see the constructor). The name, return type and pointer spellings are
 * inferred. */
PartsBase *CreateShoulder(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                          Matrix34 *matrix);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

#endif
