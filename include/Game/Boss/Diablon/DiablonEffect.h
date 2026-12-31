#ifndef GAME_BOSS_DIABLON_DIABLONEFFECT_H
#define GAME_BOSS_DIABLON_DIABLONEFFECT_H

#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Effect/EffectElement.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Effect {
namespace PJS {
class Launcher;
} // namespace PJS
} // namespace Effect

namespace Boss {
namespace Diablon {

/* Boss::Diablon::Effect (class name from RTTI, with Task as its only base): a task that holds the
 * launcher through which RequestEffect requests effects (0x38 bytes, the size that 0x802D9ACC
 * allocates). Its constructor (0x802DCA60) keeps the diablon and stores itself in the diablon's
 * m_effect, its destructor (0x802DC9D8) clears that pointer, and its Update (0x802DC9D4) does
 * nothing. */
class Effect : public Task {
  public:
    Effect(Task *parent, const boost::shared_ptr<Diablon> &diablon);
    virtual ~Effect();
    virtual void Update(float dt);

    /* Asks the launcher (m_launcher) for the effect id, with the scale of the diablon's
     * CharInfo::m_frameTime as its time-scale source: the id-only overload through
     * Launcher::Launch, the matrix overload at matrix through Launcher::LaunchFollowingMatrix
     * (behaviour from their bodies; names and the pointer spelling of matrix inferred). The weak
     * pointer may be empty. */
    boost::weak_ptr< ::Effect::System::EffectElement> RequestEffect(int id);
    boost::weak_ptr< ::Effect::System::EffectElement> RequestEffect(const Matrix34 *matrix, int id);

    /* 0x28 */ boost::shared_ptr< ::Effect::PJS::Launcher> m_launcher; /* EFFECT_LAUNCHER_DIABLON */
    /* 0x30 */ boost::shared_ptr<Diablon> m_diablon;
};
CHECK_SIZEOF(Boss::Diablon::Effect, 0x38);

} // namespace Diablon
} // namespace Boss

#endif
