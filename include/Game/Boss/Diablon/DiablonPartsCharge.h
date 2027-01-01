#ifndef GAME_BOSS_DIABLON_DIABLONPARTSCHARGE_H
#define GAME_BOSS_DIABLON_DIABLONPARTSCHARGE_H

#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Boss/Diablon/DiablonPartsBase.h"
#include "Game/Effect/EffectElement.h"
#include "Game/System/BitSet.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* Boss::Diablon::Parts::Charge (class name from RTTI, with PartsBase as its only base): the part
 * that charges the boss's charge level (the diablon's m_chargeLevel, kept in 0 to 5 by
 * Diablon::AddChargeLevel) at the matrix that Body gives it. While Diablon::FLAG_CHARGING is set
 * and the level is below 5, Update plays a charging sound and adds dt to m_timer. Once m_timer
 * reaches m_params->chargeInterval it subtracts that interval once, raises the level by one and
 * starts DIABLON_EFFECT_CHARGING at the matrix, so the level rises at most once per update and any
 * excess time carries over even when dt spans several intervals. When the level reaches 5 it also
 * sends message m_params->chargeFullMessageId and plays SE_ZE047_CHARGED. Whenever the id that
 * s_levelEffectIds selects for the level changes, Update stops the current level effect, caches the
 * new id and, unless that id is -1 (levels 0 to 2), requests a new level effect at the matrix (see
 * m_levelEffectId). Method and member names are inferred, as are the pointer, reference and const
 * spellings. The factory allocates 0x60 bytes. */
class Charge : public PartsBase {
  public:
    /* Bit indices in m_flags (name inferred from Update and OnAction). */
    enum Flag { FLAG_SEND_CHARGE_START_MESSAGE = 0 };

    Charge(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Matrix34 *matrix);
    virtual ~Charge();
    virtual void Update(float dt);
    virtual void OnAction(const Action &action);

    void StopLevelEffect();

    /* The matrix that the effects follow (Body's frame 7). */
    /* 0x24 */ Matrix34 *m_matrix;
    /* The time charged towards the next level, in seconds. */
    /* 0x28 */ float m_timer;
    /* The level effect id that Update last selected from s_levelEffectIds (-1 at first). It is
     * cached apart from m_levelEffect: TYPE_DEFEAT_START stops and forgets the effect but keeps the
     * id, and an empty effect request keeps it too, so Update requests an effect again only when
     * the selected id changes to one that is not -1 (for example, not after TYPE_DEFEAT_START at
     * level 3 while the level stays at 3 or 4, whose ids are both DIABLON_EFFECT_CHARGED_HALF). */
    /* 0x2C */ s32 m_levelEffectId;
    /* The effect started each time the level rises. */
    /* 0x30 */ boost::weak_ptr< ::Effect::System::EffectElement> m_riseEffect;
    /* The effect that shows the current level. */
    /* 0x38 */ boost::weak_ptr< ::Effect::System::EffectElement> m_levelEffect;
    /* The charging sound, played while charging. */
    /* 0x40 */ AudioLoopHandle m_sound;
    /* FLAG_SEND_CHARGE_START_MESSAGE is set by TYPE_CONSUME_BOMB_CHARGE actions: the next charging
     * update sends m_params->chargeStartMessageId. */
    /* 0x5C */ BitSet32 m_flags;
};
CHECK_SIZEOF_GC(Boss::Diablon::Parts::Charge, 0x60);
CHECK_SIZEOF_PS2(Boss::Diablon::Parts::Charge, 0x80);

/* Creates the Charge part beneath parent following matrix and returns it (null when the
 * allocation fails). The name, return type and pointer spellings are inferred. */
PartsBase *CreateCharge(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon,
                        Matrix34 *matrix);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

#endif
