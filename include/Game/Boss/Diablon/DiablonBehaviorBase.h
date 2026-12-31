#ifndef GAME_BOSS_DIABLON_DIABLONBEHAVIORBASE_H
#define GAME_BOSS_DIABLON_DIABLONBEHAVIORBASE_H

#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/Boss/Diablon/DiablonPartsBase.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Diablon {

namespace Behavior {

/* Behaviour ids indexing s_behaviorDescs in DiablonExecuter.cpp (names inferred from the
 * Boss::Diablon::Behavior::* RTTI class names, in the form of Player::Behavior::Type). Type::None
 * has no descriptor (used as EventDesc::m_nextBehavior when no behaviour follows); Type::Max is
 * the table size and also stands for no behaviour (passed to Exit / Initialize and returned by
 * Executer::GetBehaviorId). The behaviour id fields stay s32 rather than enum types: the PS2
 * release (SLUS-21261) keeps them in words (sw at 0x5E1E14, lw at 0x5ADC7C, 0x5ADC9C and
 * 0x5BB974), whereas enums that fit in a byte take one byte there. */
namespace Type {
enum Id { None = 0, Idle = 1, Move = 2, Bomb = 3, Beam = 4, Wipe = 5, Event = 6, Max = 7 };
} // namespace Type

/* Scripted event ids passed through InitializeArgsEvent (names inferred from
 * Behavior::Event::StartEvent / EndEvent and Diablon::FLAG_TO_UNDER). An enum type: one byte in
 * the PS2 release (SLUS-21261: sb at 0x5E1C7C, lbu at 0x5BB950), four bytes on GameCube. */
enum EventId { EVENT_INTRO = 0, EVENT_TO_UNDER = 1, EVENT_DEFEAT = 2 };

/* Boss::Diablon::Behavior::InitializeArgs (class name from RTTI, with no bases): carries the
 * next behavior id (a Behavior::Type::Id) passed to Executer::ChangeBehavior (member name
 * inferred). */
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
    explicit InitializeArgsEvent(EventId eventId)
        : InitializeArgs(Type::Event), m_eventId(eventId) {}
    virtual ~InitializeArgsEvent() {}

    /* 0x8 */ EventId m_eventId;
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
     * the transition's arguments; either id is Type::Max when there is no behaviour
     * (parameter names inferred). */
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

/* The entry that each behaviour file defines for the Executer's behaviour table (USA (GUPE8P)
 * 0x80558CA8, indexed by behaviour id; type and member names inferred). The Executer impl's
 * lookup (0x802DA5D8) passes its own return slot straight to create, so create returns the shared
 * pointer type that the impl keeps at 0x38. The impl's constructor (0x802DA530) and destructor
 * (0x802DA3B8) call the two hooks with the impl as their only argument; every behaviour's hooks
 * are empty, so that parameter is inferred from the calls. */
struct BehaviorDesc {
    boost::shared_ptr<BehaviorBase> (*create)(const boost::shared_ptr<Diablon> &diablon);
    void (*onExecuterCreate)(Executer::Impl *impl);
    void (*onExecuterDestroy)(Executer::Impl *impl);
};

/* The entries for Type::Idle to Type::Event (names inferred). */
extern const BehaviorDesc g_idleBehaviorDesc;
extern const BehaviorDesc g_moveBehaviorDesc;
extern const BehaviorDesc g_bombBehaviorDesc;
extern const BehaviorDesc g_beamBehaviorDesc;
extern const BehaviorDesc g_wipeBehaviorDesc;
extern const BehaviorDesc g_eventBehaviorDesc;

} // namespace Behavior
} // namespace Diablon
} // namespace Boss

#endif
