#ifndef GAME_BOSS_DIABLON_DIABLONCONTROLLER_H
#define GAME_BOSS_DIABLON_DIABLONCONTROLLER_H

#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Boss {
namespace Diablon {

class Diablon;

/* Boss::Diablon::Controller (class name from RTTI, with Task as its only base): the task that
 * updates the boss's desires. Its nested Impl class is defined in DiablonController.cpp. Method
 * and member names are inferred. */
class Controller : public Task {
  public:
    class Impl;

    /* Preconditions: diablon must be non-null; parent may be null (forwarded to Task::Task);
     * allocation of Impl (and its DesireManager state/slots) must succeed because
     * m_impl is dereferenced immediately to store this in diablon->m_controller until
     * ~Controller() clears it. */
    Controller(Task *parent, const boost::shared_ptr<Diablon> &diablon);
    /* Preconditions: m_impl and m_impl->m_diablon must be non-null. */
    virtual ~Controller();
    /* Preconditions: m_impl, m_impl->m_diablon, and m_impl->m_diablon->m_frameTime must be
     * non-null. Updates desires with the boss's frame time instead of dt unless play is stopped. */
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(Boss::Diablon::Controller, 0x30);

} // namespace Diablon
} // namespace Boss

#endif
