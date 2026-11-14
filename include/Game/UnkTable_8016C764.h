#ifndef GAME_UNKTABLE_8016C764_H
#define GAME_UNKTABLE_8016C764_H

#include "Game/Mission.h"
#include "boost/shared_ptr.hpp"
#include <map>
#include "layout_check.h"

/* A mission id's entry in UnkTable_8016C764 (placeholder name). fn_8016B384 selects the class of
 * the mission it creates by field_0x0 (0 Mission, 1 GoalMission, 2 CountMission, 3 EnemyMission,
 * 4 TimerMission, 5 TimerGoalMission, 6 TimerCountMission, 7 RingMission) and passes words of the
 * entry to that class's constructor: 0x8 and 0xC for a CountMission or TimerCountMission, 0x4 and
 * 0x8 for an EnemyMission, 0x8 for the others except Mission and GoalMission. */
struct UnkRecord_8016C508 {
    /* Stores 1 at 0x8 and 0 at 0xC (the parameter names are placeholders). Inferred: the original
     * has no out-of-line copy; fn_8016C508 stores the four words in place. */
    UnkRecord_8016C508(int arg0, int arg1)
        : field_0x0(arg0), field_0x4(arg1), field_0x8(1), field_0xC(0) {}

    /* 0x0 */ int field_0x0;
    /* 0x4 */ int field_0x4;
    /* 0x8 */ int field_0x8;
    /* 0xC */ int field_0xC;
};
CHECK_SIZEOF(UnkRecord_8016C508, 0x10);

/* The mission table that the mission manager keeps at 0x30 (placeholder name; it has no type
 * record): an entry for each mission id. */
class UnkTable_8016C764 {
  public:
    /* Adds the 41 entries of mission ids 0 to 40. */
    UnkTable_8016C764();
    ~UnkTable_8016C764();
    /* Adds the entry {arg1, arg2, 1, 0} for id unless id has one (the parameter names are
     * placeholders). */
    void fn_8016C508(int id, int arg1, int arg2);
    /* Returns id's entry, or null when it has none. */
    const UnkRecord_8016C508 *fn_8016C3D8(int id) const;
    /* Replaces id's entry with record when id has one. */
    void fn_8016C2AC(int id, const UnkRecord_8016C508 &record);

  private:
    /* 0x0 */ std::map<int, UnkRecord_8016C508> field_0x0;

    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered. */
    UnkTable_8016C764(const UnkTable_8016C764 &);
    UnkTable_8016C764 &operator=(const UnkTable_8016C764 &);
};
CHECK_SIZEOF(UnkTable_8016C764, 0x10);

/* Creates the mission for id's entry in table, passing id and index to its constructor; the
 * result holds null when table has no entry for id, when the entry's field_0x0 is outside 0 to 7
 * or when allocating the mission object fails. If allocating the shared_ptr's count fails, the
 * count's constructor deletes the mission and passes std::bad_alloc to boost::throw_exception. */
boost::shared_ptr<Mission::Mission> fn_8016B384(const UnkTable_8016C764 *table, int id, int index);

#endif
