#ifndef GAME_DIABLONCONTROLLER_H
#define GAME_DIABLONCONTROLLER_H

#include "Game/Task.h"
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
     * allocation of Impl (and its UnkDesireManager_80337510 state/slots) must succeed because
     * m_impl is dereferenced immediately to store this in diablon->m_controller until
     * ~Controller() clears it. */
    Controller(Task *parent, const boost::shared_ptr<Diablon> &diablon);
    /* Preconditions: m_impl and m_impl->m_diablon must be non-null. */
    virtual ~Controller();
    /* Preconditions: m_impl, m_impl->m_diablon, and m_impl->m_diablon->field_0x60 must be
     * non-null. Updates desires with *field_0x60 while lbl_8057D6A0.field_0xA8.field_0x20 is 0. */
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(Boss::Diablon::Controller, 0x30);

} // namespace Diablon
} // namespace Boss

#endif
