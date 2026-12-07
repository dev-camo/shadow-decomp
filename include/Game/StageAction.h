#ifndef GAME_STAGEACTION_H
#define GAME_STAGEACTION_H

#include <dolphin/types.h>
#include "layout_check.h"

struct FlashbackEntry;
class UnkSaveTask_802E3DBC;

namespace StageAction {

/* StageAction::IAction (class name from RTTI): the only base of the StageAction classes. Its vtable
 * (USA (GUPE8P) 0x80543CDC) has two slots and no destructor. The first, 0x8017458C, does nothing;
 * every action class replaces it. The second, 0x8013D37C, returns false; ContinueAction and
 * RestartAction each replace it with a function that returns whether their word at 0x4 is 2. The
 * meaning of both is unknown. The destructor is implicit and therefore not virtual: the concrete
 * destructors (for example InitAction's, 0x80205D10) store only their own vtable, as this compiler
 * emits for a base without a declared destructor, while a declared protected ~IAction() {} adds a
 * store of IAction's vtable (measured). The boost deleters in Game/StageAction.cpp destroy actions
 * through their concrete classes. */
class IAction {
  public:
    virtual void fn_8017458C() {}
    virtual bool fn_8013D37C() {
        return false;
    }
};

/* The action classes (class names from RTTI) that the manager's fn_80174590 creates. Their
 * constructors, destructors and overrides are defined elsewhere; the destructors are not virtual
 * (the boost deleters call them directly). Every action's vtable replaces IAction's first function
 * with its own (USA addresses in the comments); ContinueAction and RestartAction also
 * replace the second. Sizes are the ones fn_80174590 allocates; the members are not recovered
 * here. As safeguards for these partial views, copying and assignment are private and undefined;
 * the original copy behaviour is not established. */
class InitAction : public IAction {
  public:
    InitAction();
    ~InitAction();

    virtual void fn_8017458C(); /* 0x80205C70 */

  private:
    InitAction(const InitAction &);
    InitAction &operator=(const InitAction &);
};
CHECK_SIZEOF(InitAction, 0x4);

class PlayAction : public IAction {
  public:
    /* Indexes lbl_804C4A18[0x3B] unchecked with lbl_8057D6A0.field_0xA8.field_0x4 (must be in
     * 0..0x3A) to check bit 1 of the stage record's flags. On Japan and PAL builds, when bit 1 is
     * set, also calls fn_8016F0B4 on fn_80079808()->field_0x70C for indices 0 and 1. */
    PlayAction();
    /* On Japan and PAL builds (#if !defined(VERSION_GUPE8P)), repeats the unchecked
     * lbl_804C4A18[0x3B] lookup on lbl_8057D6A0.field_0xA8.field_0x4 to call fn_8016F094 for
     * indices 0 and 1 when bit 1 is set; field_0xA8.field_0x4 must remain in 0..0x3A and still
     * identify the stage record whose flags governed setup. */
    ~PlayAction();

    virtual void fn_8017458C(); /* 0x80205DDC */

  private:
    PlayAction(const PlayAction &);
    PlayAction &operator=(const PlayAction &);
};
CHECK_SIZEOF(PlayAction, 0x4);

class EventAction : public IAction {
  public:
    /* Freezes players/pause/sound/message managers (requires live sound manager from
     * fn_80053164()), caches sound mode (fn_801723E0()->field_0x0 == 0) in file-local state
     * (requires non-overlapping EventAction lifetimes), calls fn_8016F0B4 for indices 0 and 1 on
     * fn_80079808()->field_0x70C, and saves/clears lbl_8057D6A0.field_0x148. */
    EventAction();
    /* Calls fn_8016F094 for indices 0 and 1 on fn_80079808()->field_0x70C, restores sound via
     * fn_801D4DF0(fn_80053164(), cachedMode) (requires live sound manager), restores
     * lbl_8057D6A0.field_0x1C = 1.0f and field_0x148 = m_savedFlag, and unfreezes players and the
     * message manager. */
    ~EventAction();

    virtual void fn_8017458C(); /* 0x80204B20 */

    /* 0x4 */ u8 m_savedFlag; /* name inferred; saved lbl_8057D6A0.field_0x148 */
    /* 0x5 */ u8 field_0x5[0x8 - 0x5];

  private:
    EventAction(const EventAction &);
    EventAction &operator=(const EventAction &);
};
CHECK_SIZEOF(EventAction, 0x8);

class PauseAction : public IAction {
  public:
    /* Sets the flag on lbl_8057D6A0.field_0xA8 via fn_80203970 and pauses sound in mode 1 via
     * fn_801D4FBC(fn_80053164(), 1) (requires live sound manager). */
    PauseAction();
    /* Resumes sound via fn_801D4EA0(fn_80053164()) (requires live sound manager). */
    ~PauseAction();

    virtual void fn_8017458C(); /* 0x80209024 */

  private:
    PauseAction(const PauseAction &);
    PauseAction &operator=(const PauseAction &);
};
CHECK_SIZEOF(PauseAction, 0x4);

class GoalAction : public IAction {
  public:
    /* Freezes players, sets lbl_8057D6A0.field_0xA8 flag, locks stage action requests, stops
     * sound (requires live sound manager), runs fn_802050A0(), saves/clears field_0xD1, sets
     * field_0xA8.field_0xD, and calls fn_801D3928(). */
    GoalAction();
    /* Unfreezes players, restores field_0xD1, calls fn_80047310(fn_8003A840()), sets
     * fn_8003A840()->field_0x1810 = 1, clears field_0xA8.field_0xD, resumes message manager, and
     * stops all sounds via fn_801D4C5C(fn_80053164()) (requires live sound manager). */
    ~GoalAction();

    /* Drives the 11-state goal sequence (0..10): white fade-out, goal event playback, result
     * screen, optional post-stage event, save-data update (fn_80204D00), and next action request
     * (10 or 16). Requires live sound manager, live lbl_8051CE88[0], and a matching stage record
     * from fn_80176C3C(fn_800B74B4(), -1). */
    virtual void fn_8017458C(); /* 0x8020523C */

    /* Starts white fade-out (scale 3.0f), initializes m_state = 0 and m_timer = 60, selects
     * m_missionType (0..2) from completed missions (or save-data field_0x68 when
     * lbl_8057D6A0.field_0xA8.field_0x9 is set), and stores m_missionType in
     * lbl_8057D6A0.field_0xA8.field_0x1C. */
    void fn_802050A0(); /* 0x802050A0 */
    /* Commits stage completion, route progression, rank/score/time records, secret keys, and
     * A-rank count to fn_800BB74C(). Preconditions: when field_0xCC == 1 and stage record bit
     * 0x10 is clear, incoming signed data->field_0x0 must be in 0..0x16 (writes field_0x4[index]
     * and field_0x4[index + 1] unchecked); on the stage-record path (field_0x125 == 0),
     * lbl_8057D6A0.field_0xA8.field_0x4 must be in 0..0x3A (indexes 59 rows unchecked),
     * m_missionType must be in 0..2 when field_0xA8.field_0x9 == 0, and lbl_8057D6A0.field_0x94
     * must be finite with a truncated value fitting in s32 for UnkGameTime_801E45A4(float); paths
     * reading fn_80178B5C(fn_80079808(), 0)->field_0x20 require a non-null entry 0. */
    void fn_80204D00(); /* 0x80204D00 */

    /* 0x04 */ s32 m_timer;         /* name inferred; countdown/elapsed ticks */
    /* 0x08 */ s32 m_prevTimer;     /* name inferred; m_timer from previous update */
    /* 0x0C */ s32 m_waitFrames;    /* name inferred; frames waited in state 2 */
    /* 0x10 */ s32 m_missionType;   /* name inferred; 0=dark, 1=normal, 2=hero */
    /* 0x14 */ u8 m_savedField0xD1; /* name inferred; saved lbl_8057D6A0.field_0xD1 */
    /* 0x15 */ u8 field_0x15[0x18 - 0x15];
    /* 0x18 */ s32 m_voiceId; /* name inferred; clear voice ID or -1 */
    /* 0x1C */ s32 m_state;   /* name inferred; 0..10 */

  private:
    GoalAction(const GoalAction &);
    GoalAction &operator=(const GoalAction &);
};
CHECK_SIZEOF(GoalAction, 0x20);

class RestartAction : public IAction {
  public:
    /* Locks stage action requests, starts fade-out (fn_80173878(1.0f, 1, 1)), sets
     * lbl_8057D6A0.field_0xA8 flag and field_0x1C = 0.0f, calls fn_80058B38(fn_800522A8()), and
     * initializes m_state/m_timer = 0. */
    RestartAction();
    /* Unlocks stage action requests, restores lbl_8057D6A0.field_0x1C = 1.0f, and resets timer
     * via fn_80336FE4(&lbl_8057D6A0.field_0x88). */
    ~RestartAction();

    /* State 0: once fn_80044E10() == 1, clears messages/owners/effects and enters state 1
     * (m_timer = 2).
     * State 1: after countdown, resets stage entry via fn_80178C54(fn_80079808(), 0), respawns
     * players (0..1) with useOffset = false, and enters state 2 (m_timer = 2).
     * State 2: after countdown, spawns TStageInitalizeTask(layer 3, 2), requests action 2, resets
     * owners/missions/switches/enemies/renderer/players, invokes stage record callback field_0x14
     * if non-null, restores lbl_8057D6A0.field_0x30/0x1C/0x24 = 1.0f, and calls fn_80336FE4. */
    virtual void fn_8017458C(); /* 0x80205F28 */
    /* Returns true when m_state == 2. */
    virtual bool fn_8013D37C(); /* 0x80205F14 */

    /* 0x4 */ s32 m_state; /* name inferred; 0=fade, 1=reset, 2=init */
    /* 0x8 */ s32 m_timer; /* name inferred; countdown ticks */

  private:
    RestartAction(const RestartAction &);
    RestartAction &operator=(const RestartAction &);
};
CHECK_SIZEOF(RestartAction, 0xC);

class ContinueAction : public IAction {
  public:
    /* Locks stage action requests, starts fade-out (fn_80173878(1.0f, 0, 1)), sets
     * lbl_8057D6A0.field_0xA8 flag and field_0x1C = 0.0f, and initializes m_state/m_timer = 0. */
    ContinueAction();
    /* Unlocks stage action requests and restores lbl_8057D6A0.field_0x1C = 1.0f. */
    ~ContinueAction();

    /* State 0: once fn_80044E10() == 1, clears messages/effects/owners/switch counter and enters
     * state 1 (m_timer = 2).
     * State 1: after countdown, if fn_80178B5C(fn_80079808(), 0)->field_0x20 == 0 (requires entry 0
     * non-null) requests action 11; otherwise resets stage state (including fn_8006D6A8()->fn_8016DF7C()
     * on USA), respawns players (0..1), and enters state 2 (m_timer = 2).
     * State 2: after countdown, spawns TStageInitalizeTask(layer 3, 2), requests action 2, resets
     * enemies (and calls fn_8006D6A8()->fn_8016DF7C() on Japan/PAL)/renderer, calls stage record
     * callback field_0x10 if non-null, and sets lbl_8057D6A0.field_0x30 = field_0x24 = 1.0f. */
    virtual void fn_8017458C(); /* 0x802043AC */
    /* Returns true when m_state == 2. */
    virtual bool fn_8013D37C(); /* 0x80204398 */

    /* 0x4 */ s32 m_state; /* name inferred; 0=fade, 1=reset, 2=init */
    /* 0x8 */ s32 m_timer; /* name inferred; countdown ticks */

  private:
    ContinueAction(const ContinueAction &);
    ContinueAction &operator=(const ContinueAction &);
};
CHECK_SIZEOF(ContinueAction, 0xC);

class DeadAction : public IAction {
  public:
    DeadAction();
    ~DeadAction();

    /* Indexes lbl_804C4A18[0x3B] unchecked with lbl_8057D6A0.field_0xA8.field_0x4 (must be in
     * 0..0x3A) and requests action 14 when bit 2 of field_0x8 is set; otherwise counts down
     * m_timer from 30, starts a black fade (fn_80204874 + fn_80173878), and requests action 8
     * once fn_80044E10() returns 1. */
    virtual void fn_8017458C(); /* 0x80204794 */

    /* 0x4 */ s32 m_state; /* name inferred; 0 = countdown, 1 = waiting for fade */
    /* 0x8 */ s32 m_timer; /* name inferred; initialized to 30 */

  private:
    DeadAction(const DeadAction &);
    DeadAction &operator=(const DeadAction &);
};
CHECK_SIZEOF(DeadAction, 0xC);

class SaveAction : public IAction {
  public:
    /* Stops sound via fn_801D522C(fn_80053164()) (requires live sound manager), locks stage action
     * requests, starts fade-out (fn_80173878(1.0f, 0, 1)), and initializes m_state = 0 and
     * m_started = false. */
    SaveAction();
    ~SaveAction();

    /* Waits for fn_80044E10() == 1, loads "Save" message data via fn_8017792C, spawns
     * UnkSaveTask_802E3DBC under fn_80046178()->m_levels[16] (requires fn_80046178() non-null), and
     * sets m_started = true. Once started with m_state == 0, polls fn_802B8DF0(m_saveTask)
     * (requires task allocation to succeed and the task tree to keep the borrowed m_saveTask and
     * its inner object at offset 0x28 alive until this action marks m_saveTask finished via
     * m_flags |= 1). In m_state != 0, polls fn_802E5810 on UnkManager_80117514 (requires its inner
     * object to be live) before requesting action 16. */
    virtual void fn_8017458C(); /* 0x802E5C60 */

    /* 0x4 */ UnkSaveTask_802E3DBC *m_saveTask; /* name inferred; borrowed task pointer */
    /* 0x8 */ s32 m_state;                      /* name inferred; 0=saving, 1=finishing */
    /* 0xC */ bool m_started;                   /* name inferred */

  private:
    SaveAction(const SaveAction &);
    SaveAction &operator=(const SaveAction &);
};
CHECK_SIZEOF(SaveAction, 0x10);

class TryAgainAction : public IAction {
  public:
    /* Locks stage action requests, sets lbl_8057D6A0.field_0xA8 flag and field_0x1C = 0.0f,
     * pauses the message manager (fn_801FAAB4), sets fn_80074470()->field_0x10 = 2, and calls
     * fn_800A8CF4 on players. */
    TryAgainAction();
    /* Restores lbl_8057D6A0.field_0x1C = 1.0f, resumes the message manager (fn_801FAAA4), unlocks
     * stage action requests, and signals the try-again UI task to close via fn_802E3B3C(). */
    ~TryAgainAction();

    /* When lbl_8057D6A0.field_0x125 is non-zero, clears fn_800BB74C()->field_0x0.field_0x30.field_0x6C,
     * requests action 10, and sets field_0x10 = 2. Otherwise indexes lbl_804C4A18[0x3B] unchecked
     * with lbl_8057D6A0.field_0xA8.field_0x4 (must be in 0..0x3A) and drives the try-again menu
     * (requires live sound manager from fn_80053164() for menu sounds). State 0 enters state 1
     * whenever fn_802E3B64() returns true, including when allocating the UI task fails and leaves
     * lbl_805F06F4 null (fn_802E3B0C/fn_802E3B20/fn_802E3AEC/fn_802E3B3C all tolerate null). */
    virtual void fn_8017458C(); /* 0x802E5E0C */

    /* 0x4 */ s32 m_state;      /* name inferred; 0=init, 1=menu, 2=closing, 3=done, 4=fallback */
    /* 0x8 */ bool m_selection; /* name inferred; true = retry, false = quit */

  private:
    TryAgainAction(const TryAgainAction &);
    TryAgainAction &operator=(const TryAgainAction &);
};
CHECK_SIZEOF(TryAgainAction, 0xC);

class ShowAction : public IAction {
  public:
    ShowAction();
    ~ShowAction();

    virtual void fn_8017458C(); /* 0x8034897C */

    /* Unclassified storage in the original 0x18-byte allocation. */
    /* 0x4 */ u8 field_0x4[0x18 - 0x4];

  private:
    ShowAction(const ShowAction &);
    ShowAction &operator=(const ShowAction &);
};
CHECK_SIZEOF(ShowAction, 0x18);

class FlashbackAction : public IAction {
  public:
    /* Freezes players/pause/sound/message managers (requires live sound manager from
     * fn_80053164()), sets lbl_8057D6A0.field_0x1C = 0.0f and clears field_0x60.field_0x0, and
     * initializes m_state to 0. */
    FlashbackAction();
    /* Releases sound restriction via fn_801D4E50(fn_80053164()) (requires live sound manager),
     * restores lbl_8057D6A0.field_0x1C = 1.0f, and unfreezes players and the message manager. */
    ~FlashbackAction();

    /* State 0: when no TPjsEventActionManager is active (fn_801723E0()->field_0x0 == 0), peeks
     * lbl_80584720.m_flashbackQueue.Front() into m_entry (borrowed pointer to queue slot 0). If
     * non-null and entry->stageId matches lbl_8057D6A0.field_0xA8.field_0x0 (and is non-zero),
     * transitions to state 1; otherwise requests action 16.
     * State 1: when fn_80177CB8() returns true, launches m_entry->eventId via fn_8017430C, pops
     * the queue, and returns to state 0. The selected entry must remain at the front of
     * lbl_80584720.m_flashbackQueue (no external Pop, Clear, or queue rebuild) between state 0 and
     * state 1 so m_entry still refers to the same entry when launched and popped. */
    virtual void fn_8017458C(); /* 0x80353BF4 */

    /* 0x4 */ s32 m_state;             /* name inferred; 0 = poll queue, 1 = wait to launch */
    /* 0x8 */ FlashbackEntry *m_entry; /* name inferred; borrowed pointer from m_flashbackQueue */

  private:
    FlashbackAction(const FlashbackAction &);
    FlashbackAction &operator=(const FlashbackAction &);
};
CHECK_SIZEOF(FlashbackAction, 0xC);

class Result2PAction : public IAction {
  public:
    Result2PAction();
    ~Result2PAction();

    virtual void fn_8017458C(); /* 0x803508EC */

    /* Unclassified storage in the original 0x3C-byte allocation. */
    /* 0x4 */ u8 field_0x4[0x3C - 0x4];

  private:
    Result2PAction(const Result2PAction &);
    Result2PAction &operator=(const Result2PAction &);
};
CHECK_SIZEOF(Result2PAction, 0x3C);

class TimeupAction : public IAction {
  public:
    /* Locks stage action requests, freezes players (fn_800A8D48 + fn_800A8CF4), and initializes
     * m_state = 0 and m_timer = 1. */
    TimeupAction();
    ~TimeupAction();

    /* Indexes lbl_804C4A18[0x3B] unchecked with lbl_8057D6A0.field_0xA8.field_0x4 (must be in
     * 0..0x3A) and requests action 14 when bit 2 of field_0x8 is set; otherwise counts down
     * m_timer from 1, starts a black fade (fn_80204874 + fn_80173878), and once fn_80044E10() == 1
     * requests action 11 when fn_80178B5C(fn_80079808(), 0)->field_0x20 == 0 (requires entry 0
     * non-null) or action 7 otherwise. */
    virtual void fn_8017458C(); /* 0x80351BDC */

    /* 0x4 */ s32 m_state; /* name inferred; 0 = countdown, 1 = waiting for fade */
    /* 0x8 */ s32 m_timer; /* name inferred; initialized to 1 */

  private:
    TimeupAction(const TimeupAction &);
    TimeupAction &operator=(const TimeupAction &);
};
CHECK_SIZEOF(TimeupAction, 0xC);

class EndAction : public IAction {
  public:
    /* Starts fade-out (fn_80173878(1.0f, 0, 1)), locks stage action requests, closes pause via
     * fn_800BADE8() (requires non-null TPauseManager), sets fn_8003A840()->field_0x1810 = 1,
     * and restricts sound via fn_801D4E78(fn_80053164()) (requires live sound manager). */
    EndAction();
    /* Releases sound restriction via fn_801D4E50(fn_80053164()) (requires live sound manager),
     * clears lbl_8057D6A0.field_0x60.field_0x0, and calls fn_80178778(fn_80177D14()). */
    ~EndAction();

    /* Once fn_80044E10() == 1, waits for fn_8025D104(fn_80014B90(), 2) == false,
     * fn_8004D4D4(fn_8004B13C()) == true, and lbl_805EE194 == 0, then counts down m_timer from
     * 10 before requesting action 1 and unlocking stage action requests. */
    virtual void fn_8017458C(); /* 0x80204950 */

    /* 0x4 */ u8 m_flag;   /* name inferred */
    /* 0x8 */ s32 m_timer; /* name inferred; initialized to 10 */

  private:
    EndAction(const EndAction &);
    EndAction &operator=(const EndAction &);
};
CHECK_SIZEOF(EndAction, 0xC);

} // namespace StageAction

/* Only the vtable pointer: InitAction, PlayAction and PauseAction are 4-byte allocations. */
CHECK_SIZEOF(StageAction::IAction, 0x4);

/* Opaque manager returned by fn_800522A8 (placeholder name; original class and size unknown). */
struct UnkManager_800522A8;

/* Opaque manager returned by fn_80178678 (placeholder name; original class and size unknown). */
struct UnkManager_80178678;

/* Opaque manager returned by fn_8004B13C (placeholder name; original class and size unknown). */
struct UnkManager_8004B13C;

/* Placeholder view of the manager returned by fn_80177D14 (USA 0x80177D14). Only the bytes at
 * 0x14 and 0x29 are mapped; full size and class name are not established. */
struct UnkStageManager_80177D14 {
    /* 0x00 */ u8 field_0x0[0x14];
    /* 0x14 */ u8 field_0x14;
    /* 0x15 */ u8 field_0x15[0x29 - 0x15];
    /* 0x29 */ u8 field_0x29;
};
CHECK_OFFSETOF(UnkStageManager_80177D14, field_0x14, 0x14);
CHECK_OFFSETOF(UnkStageManager_80177D14, field_0x29, 0x29);

extern "C" {
/* Lazily initializes and returns the static manager pointer (USA 0x800522A8). */
UnkManager_800522A8 *fn_800522A8(void);
/* Calls fn_80058E9C on the pointer at offset 0 of manager (USA 0x80058B38; requires manager to be
 * non-null). */
void fn_80058B38(UnkManager_800522A8 *manager);
/* Returns whether the stage-action readiness check passes (checks lbl_805EF320 and lbl_805EF318,
 * calling fn_8004CAF8 when both are non-null) (USA 0x80177CB8). */
bool fn_80177CB8(void);
/* Lazily initializes and returns the static manager pointer at USA .sbss 0x805EF3E8 (never
 * null). */
UnkManager_80178678 *fn_80178678(void);
/* Pops an event matching arg1 from UnkManager_801D3140; when found, requests stage action 4,
 * launches the event, and returns true (USA 0x8025DBC0; returns false if no matching entry;
 * requires manager non-null). */
bool fn_8025DBC0(UnkManager_80178678 *manager, int arg1);
/* Lazily initializes and returns the static manager pointer (USA 0x8004B13C). */
UnkManager_8004B13C *fn_8004B13C(void);
/* Queries whether manager has finished pending work (USA 0x8004D4D4; requires manager to be
 * non-null). */
bool fn_8004D4D4(UnkManager_8004B13C *manager);
/* Returns the stage manager singleton (USA 0x80177D14). */
UnkStageManager_80177D14 *fn_80177D14(void);
/* Teardown callback invoked by StageAction::EndAction::~EndAction (USA 0x80178778; requires
 * manager to be non-null). */
void fn_80178778(UnkStageManager_80177D14 *manager);
/* Marks the try-again UI task (lbl_805F06F4) as closing by setting bytes 0x3D and 0x3F if non-null
 * (USA 0x802E3AEC). */
void fn_802E3AEC(void);
/* Stores selection in byte 0x3C of the try-again UI task (lbl_805F06F4) if non-null
 * (USA 0x802E3B0C). */
void fn_802E3B0C(bool selection);
/* Returns byte 0x3F of the try-again UI task (lbl_805F06F4), or false if null (USA 0x802E3B20). */
bool fn_802E3B20(void);
/* Sets bit 0 of field_0x4 on the try-again UI task (lbl_805F06F4) and returns true, or false if
 * null (USA 0x802E3B3C). */
bool fn_802E3B3C(void);
/* Returns false if the try-again UI task (lbl_805F06F4) is already active. Otherwise takes the
 * creation path (attempting to allocate and start the 0x40-byte task) and returns true even if
 * allocation fails and leaves lbl_805F06F4 null (USA 0x802E3B64). */
bool fn_802E3B64(void);
}

/* Global counter checked by StageAction::EndAction::fn_8017458C (USA .sbss 0x805EE194; meaning
 * unknown). */
extern s32 lbl_805EE194;

#endif
