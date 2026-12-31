#ifndef GAME_GADGET_CIRCUS_SHOOTINGGAMEMANAGERTASK_H
#define GAME_GADGET_CIRCUS_SHOOTINGGAMEMANAGERTASK_H

#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/Motion/MotionRange.h"
#include "boost/weak_ptr.hpp"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace ShootingGame {

/* The number of entries of the shooting game table: the entry index is the gadgets' "Id"
 * parameter, which the table methods accept from 0 to 255. */
static const int kGameEntryCount = 256;

/* One entry of the shooting game table (name inferred; the binary does not name it): the game that
 * the gadgets with the same "Id" share. The constructor is emitted out of line after the table's
 * constructor, as an inline function is. */
struct GameEntry {
    /* The values of m_state (names inferred from the table's methods that set them; an enumeration
     * in the original as well: the PS2 release (SLUS-21261) stores it as one byte, 0x414014). The
     * balloon generator starts its balloons once its entry is started and stops at
     * STATE_FINISHED. */
    enum State { STATE_IDLE = 0, STATE_STARTED = 1, STATE_RESET = 2, STATE_FINISHED = 3 };

    /* Flag bits (names inferred). GameTable's Start and Reset clear both. */
    enum Flag {
        FLAG_FINISHED = 0,        /* Finish has run; it then awards nothing any more */
        FLAG_HIT_MOTION_ENDED = 1 /* a panel that is created now starts with "act" */
    };

    GameEntry()
        : m_startFrame(0.0f), m_endFrame(0.0f), m_speed(0.0f), m_currentFrame(0.0f), m_count(0),
          m_state(STATE_IDLE) {}

    /* The score gadget (SHOOTING_PANEL) stores a motion range here with SetRange; the names follow
     * MotionRange's members. */
    /* 0x00 */ float m_startFrame;
    /* 0x04 */ float m_endFrame;
    /* 0x08 */ float m_speed;
    /* 0x0C */ float m_currentFrame;
    /* The balance of the popped balloons: AddCount adds 1, 2 or -2 per balloon depending on its
     * kind, and Finish turns it into a number of rings (name inferred). */
    /* 0x10 */ s32 m_count;
    /* 0x14 */ State m_state;
    /* 0x18 */ BitSet32 m_flags; /* Flag bits */
};
CHECK_SIZEOF(GameEntry, 0x1C);

/* The table of the shooting game entries (name inferred; the binary does not name it). The manager
 * task allocates it when the PARK_BALLOON gadget type loads. Every method ignores an id outside 0
 * to 255 (names inferred). */
class GameTable {
  public:
    GameTable();
    /* Declared, and empty: ManagerTask::Release's delete of the table keeps a second null test,
     * which this compiler emits for a class with a destructor and folds away without one. */
    ~GameTable() {}

    /* Fills the entries with zero bytes, as the constructor and the manager task's Update both do.
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * The constructor (USA (GUPE8P) 0x8013D818) stays a call in Init (0x8013D450), which the
     * compiler does only to a function that contains a call that could be expanded as well. Revisit
     * when a release with a copy turns up. */
    void Clear() {
        memset(m_entries, 0, sizeof(m_entries));
    }

    /* True when the entry of id is in state (name inferred). */
    bool IsState(int id, GameEntry::State state) const {
        if (id >= 0 && id < kGameEntryCount) {
            return m_entries[id].m_state == state;
        }

        return false;
    }

    /* Adds delta to the entry's count and plays SE_Z4060_RINGMINUS when delta is not positive (name
     * inferred). */
    void AddCount(int id, int delta);
    /* Returns the entry's count, or 0 (name inferred). */
    s32 GetCount(int id) const;
    /* Clears the count and the flags, enters STATE_STARTED and plays SE_Z4054_FANFARE1 (name
     * inferred). */
    void Start(int id);
    /* Enters STATE_FINISHED. Unless FLAG_FINISHED is set, sets it and, when player still exists,
     * sends player the command for a number of rings that depends on the count, which can be
     * negative, and shows that number unless it is 0 (Gong::CSD::GongCSD; name inferred). */
    void Finish(int id, boost::weak_ptr<CharInfo> player);
    /* Clears the count and the flags and enters STATE_RESET (name inferred). */
    void Reset(int id);
    /* Sets FLAG_HIT_MOTION_ENDED (name inferred). */
    void SetHitMotionEnded(int id);
    /* Tests FLAG_HIT_MOTION_ENDED (name inferred). */
    bool HasHitMotionEnded(int id) const;
    /* Copies range into the entry (name inferred). */
    void SetRange(int id, MotionRange *range);
    /* Returns the entry's current frame, or 0 (name inferred). */
    float GetCurrentFrame(int id) const;

    /* 0x0000 */ GameEntry m_entries[kGameEntryCount];
};
CHECK_SIZEOF(GameTable, 0x1C00);

/* ShootingGame::ManagerTask (class name from RTTI): a task under the System root that clears the
 * shooting game table each frame under the condition described at Update. The PARK_BALLOON gadget
 * type's load and unload hooks call Init and Release; the table and the task live in the two static
 * members. Method names marked "(name inferred)" are not original. */
class ManagerTask : public Task {
  public:
    ManagerTask(Task *parent) : Task(parent) {
        m_name = s_name;
    }
    virtual ~ManagerTask();
    /* Clears the table unless the running stage action is StageAction::Play or its current stage
     * action's second virtual function returns false (behaviour inferred). */
    virtual void Update(float dt);

    /* Creates the task under the System root (name inferred). */
    static ManagerTask *Create();
    /* Allocates the table and creates the task (name inferred). */
    static void Init();
    /* Marks the task finished and deletes the table (name inferred). */
    static void Release();

    static const char *s_name;
    static GameTable *s_table;
    static ManagerTask *s_instance;
};
CHECK_SIZEOF(ShootingGame::ManagerTask, 0x28);

} // namespace ShootingGame

#endif
