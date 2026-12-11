#ifndef GAME_DIABLONPARTSCHARGE_H
#define GAME_DIABLONPARTSCHARGE_H

#include "Game/Diablon.h"
#include "Game/DiablonPartsBase.h"
#include "Game/EffectElement.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {
namespace Parts {

/* Boss::Diablon::Parts::Charge (class name from RTTI, with PartsBase as its only base): the part
 * that charges the boss's charge level (the diablon's field_0xD0, kept in 0 to 5 by fn_802D9664)
 * at the matrix that Body gives it. While bit 1 of the diablon's field_0x88 is set and the level
 * is below 5, Update plays a charging sound and adds dt to m_timer. Once m_timer reaches
 * m_params->field_0x04 it subtracts that interval once, raises the level by one and starts effect
 * 0x1F at the matrix, so the level rises at most once per update and any excess time carries over
 * even when dt spans several intervals. When the level reaches 5 it also sends message
 * m_params->field_0xBC and plays sound 0x7E2F. Whenever the id that s_levelEffectIds selects for
 * the level changes, Update stops the current level effect, caches the new id and, unless that id
 * is -1 (levels 0 to 2), requests a new level effect at the matrix (see m_levelEffectId).
 * Method and member names are inferred, as are the pointer, reference and const spellings. The
 * factory allocates 0x60 bytes. */
class Charge : public PartsBase {
  public:
    Charge(PartsBase *parent, const boost::shared_ptr<Diablon> &diablon, Fn8040Matrix34 *matrix);
    virtual ~Charge();
    virtual void Update(float dt);
    virtual void OnAction(const Action &action);

    void StopLevelEffect();

    /* The matrix that the effects follow (Body's node 7). */
    /* 0x24 */ Fn8040Matrix34 *m_matrix;
    /* The time charged towards the next level, in seconds. */
    /* 0x28 */ float m_timer;
    /* The level effect id that Update last selected from s_levelEffectIds (-1 at first). It is
     * cached apart from m_levelEffect: a kind 12 action stops and forgets the effect but keeps the
     * id, and an empty effect request keeps it too, so Update requests an effect again only when
     * the selected id changes to one that is not -1 (for example, not after a kind 12 action at
     * level 3 while the level stays at 3 or 4, whose ids are both 0x21). */
    /* 0x2C */ s32 m_levelEffectId;
    /* The effect started each time the level rises. */
    /* 0x30 */ boost::weak_ptr< ::Effect::System::EffectElement> m_riseEffect;
    /* The effect that shows the current level. */
    /* 0x38 */ boost::weak_ptr< ::Effect::System::EffectElement> m_levelEffect;
    /* The charging sound, played while charging. */
    /* 0x40 */ UnkSoundHandle_801D3DC8 m_sound;
    /* Bit 0 is set by kind 14 actions: the next charging update sends m_params->field_0xB8. */
    /* 0x5C */ UnkBitFlags_80014E04 m_flags;
};
CHECK_SIZEOF(Boss::Diablon::Parts::Charge, 0x60);

} // namespace Parts
} // namespace Diablon
} // namespace Boss

extern "C" {
/* Creates the Charge part beneath parent following matrix and returns it (null when the
 * allocation fails). The return type and pointer spellings are inferred. */
Boss::Diablon::Parts::PartsBase *
fn_802D7B64(Boss::Diablon::Parts::PartsBase *parent,
            const boost::shared_ptr<Boss::Diablon::Diablon> &diablon, Fn8040Matrix34 *matrix);
}

#endif
