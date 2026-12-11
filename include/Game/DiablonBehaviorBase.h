#ifndef GAME_DIABLONBEHAVIORBASE_H
#define GAME_DIABLONBEHAVIORBASE_H

#include "Game/Diablon.h"
#include "Game/DiablonPartsBase.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {
namespace Behavior {

/* Boss::Diablon::Behavior::InitializeArgs (class name from RTTI, with no bases): carries the
 * next behavior id passed to fn_802D9ED8 (member name inferred). */
class InitializeArgs {
  public:
    explicit InitializeArgs(s32 behaviorId) : m_behaviorId(behaviorId) {}
    virtual ~InitializeArgs() {}

    /* 0x4 */ s32 m_behaviorId;
};
CHECK_SIZEOF(Boss::Diablon::Behavior::InitializeArgs, 0x8);

/* Boss::Diablon::Behavior::InitializeArgsEvent (class name from RTTI, with InitializeArgs as its
 * only base): carries the event id passed to Behavior::Event via fn_802D9ED8 (member name
 * inferred). */
class InitializeArgsEvent : public InitializeArgs {
  public:
    explicit InitializeArgsEvent(s32 eventId) : InitializeArgs(6), m_eventId(eventId) {}
    virtual ~InitializeArgsEvent() {}

    /* 0x8 */ s32 m_eventId;
};
CHECK_SIZEOF(Boss::Diablon::Behavior::InitializeArgsEvent, 0xC);

/* Boss::Diablon::Behavior::BehaviorBase (class name from RTTI, with no bases): abstract base for
 * Diablon behaviors. Constructor 0x802D36E4 stores m_diablon, m_name, and m_id; destructor
 * 0x802D3638 releases m_diablon. Method and member names are inferred. */
class BehaviorBase {
  public:
    BehaviorBase(const boost::shared_ptr<Diablon> &diablon, const char *name, s32 id);
    virtual ~BehaviorBase();
    /* The behaviour transition (USA (GUPE8P) 0x802DA29C) calls Exit on the current behaviour with
     * the next behaviour's id, then Enter on the next one with the previous behaviour's id and the
     * transition's arguments; either id is 7 when there is no behaviour (parameter names
     * inferred). */
    virtual void Enter(s32 previousId, const InitializeArgs &args) = 0;
    virtual void Exit(s32 nextId) = 0;
    virtual void Update(float dt) = 0;

    /* 0x04 */ boost::shared_ptr<Diablon> m_diablon;
    /* 0x0C */ const char *m_name;
    /* 0x10 */ s32 m_id;

  private:
    BehaviorBase(const BehaviorBase &);
    BehaviorBase &operator=(const BehaviorBase &);
};
CHECK_SIZEOF(Boss::Diablon::Behavior::BehaviorBase, 0x14);

} // namespace Behavior
} // namespace Diablon
} // namespace Boss

extern "C" {
/* Broadcasts action to Diablon's parts tree through ctrl (behaviour from 0x802D9E4C). */
void fn_802D9E4C(Boss::Diablon::UnkDiablonCtrl_802D9E4C *ctrl,
                 const Boss::Diablon::Parts::Action &action);
/* Inspects Diablon's active behavior slot through ctrl and returns an s32 behavior id
 * (behaviour from 0x802D9E78; requires non-null ctrl). */
s32 fn_802D9E78(Boss::Diablon::UnkDiablonCtrl_802D9E4C *ctrl);
/* Requests a Diablon behavior transition through ctrl (behaviour from 0x802D9ED8). */
void fn_802D9ED8(Boss::Diablon::UnkDiablonCtrl_802D9E4C *ctrl,
                 const Boss::Diablon::Behavior::InitializeArgs &args);
}

#endif
