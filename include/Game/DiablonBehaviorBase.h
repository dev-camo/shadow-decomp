#ifndef GAME_DIABLONBEHAVIORBASE_H
#define GAME_DIABLONBEHAVIORBASE_H

#include "Game/Diablon.h"
#include "Game/DiablonExecuter.h"
#include "Game/DiablonPartsBase.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {
namespace Behavior {

/* Boss::Diablon::Behavior::InitializeArgs (class name from RTTI, with no bases): carries the
 * next behavior id passed to Executer::ChangeBehavior (member name inferred). */
class InitializeArgs {
  public:
    explicit InitializeArgs(s32 behaviorId) : m_behaviorId(behaviorId) {}
    virtual ~InitializeArgs() {}

    /* 0x4 */ s32 m_behaviorId;
};
CHECK_SIZEOF(Boss::Diablon::Behavior::InitializeArgs, 0x8);

/* Boss::Diablon::Behavior::InitializeArgsEvent (class name from RTTI, with InitializeArgs as its
 * only base): carries the event id passed to Behavior::Event via Executer::ChangeBehavior (member
 * name inferred). */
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
     * the next behaviour's id, then Initialize on the next one with the previous behaviour's id and
     * the transition's arguments; either id is 7 when there is no behaviour (parameter names
     * inferred). */
    virtual void Initialize(s32 previousId, const InitializeArgs &args) = 0;
    virtual void Exit(s32 nextId) = 0;
    virtual void Update(float dt) = 0;

    /* Returns m_id (name inferred). Matching workaround: an inline accessor.
     * Executer::GetBehaviorId calls the out-of-line copies of scoped_ptr's and shared_ptr's
     * operator-> (USA (GUPE8P) 0x802D9ED0 twice, 0x802D9EC8 once) and discards the behaviour
     * pointer without loading m_id; a discarded direct m_id read expands both operators and drops
     * the calls (measured), while a discarded call of this accessor keeps them. The executer's
     * ChangeBehavior reads the ids through it as well and matches either way. No out-of-line copy
     * of the accessor exists, so its name and form are inferred. Revisit when another use of the
     * accessor or the original header is found. */
    s32 GetId() const {
        return m_id;
    }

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

/* The entry that each behaviour file defines for the Executer's behaviour table (USA (GUPE8P)
 * 0x80558CA8, indexed by behaviour id; placeholder name after the first entry, Idle's). The
 * Executer impl's lookup (0x802DA5D8) passes its own return slot straight to create, so create
 * returns the shared pointer type that the impl keeps at 0x38. The impl's constructor (0x802DA530)
 * and destructor (0x802DA3B8) call the two hooks with the impl as their only argument; every
 * behaviour's hooks are empty, so that parameter is inferred from the calls. */
struct UnkDiablonBehaviorDesc_80501798 {
    boost::shared_ptr<Boss::Diablon::Behavior::BehaviorBase> (*create)(
        const boost::shared_ptr<Boss::Diablon::Diablon> &diablon);
    void (*fn1)(Boss::Diablon::Executer::Impl *impl);
    void (*fn2)(Boss::Diablon::Executer::Impl *impl);
};

/* The entries for behaviours 1 to 6: Idle, Move, Bomb, Beam, Wipe and Event. */
extern const UnkDiablonBehaviorDesc_80501798 lbl_80501798;
extern const UnkDiablonBehaviorDesc_80501798 lbl_8050CCF0;
extern const UnkDiablonBehaviorDesc_80501798 lbl_80507140;
extern const UnkDiablonBehaviorDesc_80501798 lbl_80507018;
extern const UnkDiablonBehaviorDesc_80501798 lbl_80507268;
extern const UnkDiablonBehaviorDesc_80501798 lbl_805015B4;

#endif
