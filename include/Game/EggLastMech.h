#ifndef GAME_EGGLASTMECH_H
#define GAME_EGGLASTMECH_H

#include <cstdint>
#include "Game/CharaColliAttack.h"
#include "Game/EffectKage.h"
#include "Game/EnemyCharInfo.h"
#include "Game/Task.h"
#include "Game/EnemyMotionEventArg.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/AudioLoopHandle.h"
#include "Game/PathCtrl.h"
#include "boost/enable_shared_from_this.hpp"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;
class Target;
class Unk801A4430;
class EnemyRender;
class SetAdapter;
struct RpClump;
struct MaterialParam;

namespace Effect {
namespace System {
class EffectElement;
} // namespace System
} // namespace Effect

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace EggLastMech {

class EggLastMech;

/* The model frame whose position the boss's Target follows. SpawnBomb's bomb starts there, and an
 * attack callback whose part (param.field_0x14) has this frame id hurts the boss (name
 * inferred). */
static const int kTargetFrame = 0x36;

/* Boss enumerations (type and enumerator names inferred from the state classes, tables and
 * callers). The PS2 release (SLUS-21261) stores and passes these as single bytes: SlotMark and
 * StopAt's argument (0x610F64, 0x639278), SlotSide and the arguments of SelectSlot, FireMissile
 * and SpawnBomb (0x610FF8, 0x610FC8, 0x6026A0, 0x60252C), SlotManager::m_reaction (0x610C5C),
 * SlotManager::m_state and SlotSwitch::m_state (0x610C1C, 0x639454), EggLastMech::m_currentEvent
 * (0x60F0C8), ShowMessage's argument (0x6022B4) and EffectMode (0x641678). */
enum EventId {
    EVENT_NONE = -1,
    EVENT_START = 0,
    EVENT_HALF_HEALTH = 1,
    EVENT_END = 2,
    EVENT_FEVER_PAWN = 3,
    EVENT_FEVER_BOMB = 4,
    EVENT_FEVER_SHADOW = 5,
    EVENT_FEVER_MISSILE = 6,
    EVENT_FEVER_RING = 7
};
enum MessageId {
    MESSAGE_CLEAR = -2,
    MESSAGE_NONE = -1,
    MESSAGE_START = 0,
    MESSAGE_FIRST_DAMAGE = 1,
    MESSAGE_HALF_HEALTH = 2,
    MESSAGE_END = 3,
    MESSAGE_MISSILE_BOSS = 4,
    MESSAGE_MISSILE_PLAYER = 5,
    MESSAGE_BOMB_BOSS = 6,
    MESSAGE_BOMB_PLAYER = 7,
    MESSAGE_PAWN = 8,
    MESSAGE_SHADOW = 9,
    MESSAGE_RING = 10,
    MESSAGE_SLOT_STOP_1 = 11,
    MESSAGE_SLOT_STOP_2 = 12
};
enum EffectMode {
    EFFECT_MODE_0,
    EFFECT_MODE_1,
    EFFECT_MODE_2,
    EFFECT_MODE_3,
    EFFECT_MODE_4,
    EFFECT_MODE_5
};
enum SlotSide { SLOT_SIDE_PLAYER = 0, SLOT_SIDE_BOSS = 1 };
enum SlotReaction {
    SLOT_REACTION_NONE = -2,
    SLOT_REACTION_PENDING = -1,
    SLOT_REACTION_MISSILE_BOSS = 0,
    SLOT_REACTION_MISSILE_PLAYER = 1,
    SLOT_REACTION_BOMB_BOSS = 2,
    SLOT_REACTION_BOMB_PLAYER = 3,
    SLOT_REACTION_PAWN = 4,
    SLOT_REACTION_SHADOW = 5,
    SLOT_REACTION_RING = 6,
    SLOT_REACTION_BREAK_TIME = 7
};
enum SlotMark {
    SLOT_MARK_NONE = -1,
    SLOT_MARK_PAWN = 0,
    SLOT_MARK_SHADOW = 1,
    SLOT_MARK_MISSILE = 2,
    SLOT_MARK_RING = 3,
    SLOT_MARK_BOMB = 4
};

/* EggLastMech::EggLastMechAIStateBase (class name from RTTI): the base of the boss's AI states
 * (EggLastMech::AIState::*, Game/EggLastMechAIState.h). Its vtable (0x8055BBC0, USA (GUPE8P)) has
 * the destructor and four null slots, which the states fill. The slot names are inferred from the
 * state changes and the update (StateMachine). */
class EggLastMechAIStateBase {
  public:
    virtual ~EggLastMechAIStateBase() {}
    /* Called with the boss and the state change's argument when the state is entered. The
     * argument is a number (0, 1, a bit index of m_playedEvents or an event index) or a pointer
     * converted to std::intptr_t: the Brake state receives the state to change to next
     * (StartReactionState, Pursuit and Flee), and the Idle state the address of the time to wait
     * (FeverMissile) or 0. Each converts it back to the pointer type it was made from. */
    virtual void Enter(EggLastMech *mech, std::intptr_t arg) = 0;
    /* Called with the boss on every update while the state is current. */
    virtual void Execute(EggLastMech *mech) = 0;
    /* Called with the boss when the state is left. */
    virtual void Exit(EggLastMech *mech) = 0;
    /* Returns a number; IsPlayingHalfHealthEvent compares it with 4. */
    virtual int GetId() = 0;
};
CHECK_SIZEOF(EggLastMechAIStateBase, 0x4);

/* The boss's current and previous AI state (class and member names inferred; no RTTI).
 * EggLastMech's Init allocates it with plain new and constructs it inline. */
class StateMachine {
  public:
    StateMachine(EggLastMech *mech)
        : m_mech(mech), m_current(0), m_previous(0), m_lock(0), m_updating(false) {}
    /* EggLastMech's destructor keeps delete's own null test after its own one (USA (GUPE8P)
     * 0x802FD6A4), which MWCC emits only for a class with a declared destructor. */
    ~StateMachine() {}

    /* Inline members (names inferred from what they do). ChangeState stays a call in the game (USA
     * (GUPE8P) 0x802FD008), so it contains a call that could be expanded as well: that of IsLocked,
     * which the PS2 release (SLUS-21261) has as a function of its own (0x604AB0), called where it
     * expands ChangeState. */
    bool IsLocked() const {
        return m_lock != 0;
    }
    /* When the machine is not locked or m_updating is set, and there is a current state: makes the
     * current state the previous one, calls its Exit, makes state current and calls its Enter with
     * arg. Otherwise nothing changes and the request is dropped. */
    void ChangeState(EggLastMechAIStateBase *state, std::intptr_t arg) {
        if (!IsLocked() || m_updating) {
            if (m_current != 0) {
                m_previous = m_current;
                m_current->Exit(m_mech);
                m_current = state;
                m_current->Enter(m_mech, arg);
            }
        }
    }

    /* 0x00 */ EggLastMech *m_mech;
    /* 0x04 */ EggLastMechAIStateBase *m_current;
    /* 0x08 */ EggLastMechAIStateBase *m_previous;
    /* LockStateMachine counts it up and UnlockStateMachine down; while it is not 0, ChangeState
     * changes the state only during the current state's Execute (m_updating set). */
    /* 0x0C */ int m_lock;
    /* 0x10 */ bool m_updating;
};
CHECK_SIZEOF(StateMachine, 0x14);

/* EggLastMech::EggLastMechSlotDisp2D (class name from the RTTI name of its shared pointer's
 * counter, USA (GUPE8P) 0x8050EF18; Game/EggLastMechSlotDisp2D.cpp): the slot machine's 2D
 * display, which SlotManager holds in a shared pointer. Its members forward to the implementation
 * (class name from the RTTI name of its draw callback's bind type, USA 0x8050EA84), defined in the
 * display's file, without testing m_impl: the constructor's allocation must have succeeded. Method
 * names are inferred from EggLastMechSlotDisp2D.cpp. */
class EggLastMechSlotDisp2D {
  public:
    class Impl;

    EggLastMechSlotDisp2D();
    ~EggLastMechSlotDisp2D();

    /* Returns a new EggLastMechSlotDisp2D in a shared pointer (when allocation fails it skips the
     * constructor and returns a shared pointer holding null, USA (GUPE8P) 0x8032D764). */
    static boost::shared_ptr<EggLastMechSlotDisp2D> Create();
    /* Loads and unloads the shared CsdFiles/EggBoss project (called by the gadget's Initialize and
     * Finalize hooks, and UnloadProject also by AIState::End). */
    static void LoadProject();
    static void UnloadProject();

    void Hide();
    void Open();
    void SetReelPosition(int slot, float value);
    void ShowResult(SlotMark mark, SlotSide side);

    /* 0x00 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(EggLastMechSlotDisp2D, 0x4);

/* EggLastMech::SlotSwitch (class name from the RTTI name of its attack callback's bind type,
 * USA (GUPE8P) 0x8050F044; Game/EggLastMechSlotSwitch.cpp): one of the three switches that
 * SlotManager creates with the boss and their index (0 to 2). Each turns a five-symbol reel
 * (m_reelPos) and carries its own model, probe, target and effect. Method and member names are
 * inferred from EggLastMechSlotSwitch.cpp. */
class SlotSwitch {
  public:
    enum State { STATE_START, STATE_TURN, STATE_STOP, STATE_SETTLE, STATE_DONE };
    /* index must be 0 to 2: it selects the model data from a three-entry table without a
     * check. The model (EnemyRender::Create) and the target (fn_801E72DC) must be created: they
     * are used without a check. The probe (fn_800C7EA8) is tested before the callback is installed,
     * but Update, Reset and StopAt use it unconditionally, so it must be created too. The callback
     * holds a raw this, so its calls must end before the switch is destroyed. */
    SlotSwitch(EggLastMech *mech, int index);
    ~SlotSwitch();
    /* The probe's attack callback: an attack whose word at 0x40 has bit 3 set is accepted
     * (param.field_0x54 = 1) and passes the hit to the boss, which then stops this switch for the
     * player's side (SlotManager::StopSlotByPlayer); any other attack is answered with 5. The
     * attack locked from param.field_0x0 is used without a null check (USA (GUPE8P) 0x8032ECB4),
     * so it must still be alive when the callback runs. */
    void OnHit(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Makes the switch hittable again: sets m_hittable and the target's bit 0, enables the probe
     * and returns to STATE_START. */
    void Reset();
    /* Stops the reel at mark: clears m_hittable and the target's bit 0, disables the probe and
     * enters STATE_STOP, in which the reel turns on until it reaches mark. */
    void StopAt(SlotMark mark);
    /* Turns the reel and moves the model, the probe and the target with it. Both matrix lookups
     * must succeed: SlotSwitch::GetNodeMatrix and EnemyRender::GetNodeMatrix (both through
     * fn_801A46E4, which can return null) are used without a check. UpdateClumpUVAnim accepts a
     * null clump. */
    void Update();
    /* The matrix of this switch's node on the boss model (inline; defined in the source file). */
    Matrix34 *GetNodeMatrix();

    /* STATE_START after Reset and the constructor, STATE_TURN while turning, STATE_STOP until the
     * reel reaches m_targetMark, STATE_SETTLE while it settles and STATE_DONE once stopped. */
    /* 0x00 */ State m_state;
    /* 0x04 */ EggLastMech *m_mech;
    /* 0x08 */ int m_index;
    /* The boss model's node for this switch (0x13DA minus the index), passed to fn_801A46E4. */
    /* 0x0C */ unsigned int m_nodeId;
    /* The symbol to stop at, from StopAt. */
    /* 0x10 */ SlotMark m_targetMark;
    /* The time left to settle in STATE_SETTLE (0.2 seconds at first). */
    /* 0x14 */ float m_settleTimer;
    /* 0x18 */ boost::shared_ptr<EnemyRender> m_model;
    /* 0x20 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* 0x28 */ boost::shared_ptr<Target> m_target;
    /* 0x30 */ boost::weak_ptr<Effect::System::EffectElement> m_effect;
    /* The reel's position, nominally from 0 up to 5/6, one sixth per symbol. Passed to
     * EggLastMechSlotDisp2D::SetReelPosition with the object's index after every update. While
     * settling (STATE_SETTLE) a decaying wobble of up to 1/120 is added to the chosen mark's
     * position and only values above 5/6 wrap, so at SLOT_MARK_PAWN (0) it can go slightly
     * negative (+0.0066 and then -0.0060 for the first two updates at a 1/60 step). */
    /* 0x38 */ float m_reelPos;
    /* Set while the switch can be hit (Reset), cleared by StopAt. */
    /* 0x3C */ bool m_hittable;
    /* The reel's model data (resource 0x16, file 6, 4 or 8 by index). */
    /* 0x40 */ RpClump *m_reelClump;
};
CHECK_OFFSETOF(SlotSwitch, m_model, 0x18);
CHECK_OFFSETOF(SlotSwitch, m_effect, 0x30);
CHECK_OFFSETOF(SlotSwitch, m_reelPos, 0x38);
CHECK_OFFSETOF(SlotSwitch, m_reelClump, 0x40);
CHECK_SIZEOF(SlotSwitch, 0x44);

/* The record at 0x08 of SlotManager (class, method and member names inferred; no RTTI): the mark
 * given to each of the three SlotSwitch objects and whether all three were the same. SlotManager's
 * SelectSlot stores the marks; the boss's AI states test AreAllDifferent. */
class SlotResult {
  public:
    SlotResult();

    /* Clears the flag and the marks. The constructor and SlotManager::ResetSlots both expand it. */
    void Reset() {
        m_matched = false;
        for (int i = 0; i < 3; i++) {
            m_marks[i] = SLOT_MARK_NONE;
        }
        m_side = SLOT_SIDE_BOSS;
    }

    /* True when the flag is set, or when all three marks are set and equal; in that case the flag
     * is set. SlotManager::SelectSlot and Update both expand the same code, each ending in a test
     * of the returned bool. */
    bool IsComplete() {
        if (m_matched) {
            return true;
        }
        if (m_marks[0] == m_marks[1] && m_marks[1] == m_marks[2] && m_marks[0] != SLOT_MARK_NONE) {
            m_matched = true;
            return true;
        }
        return false;
    }

    /* True when the three marks are all different. */
    bool AreAllDifferent() const;

    /* 0x00 */ bool m_matched;
    /* The mark given to each SlotSwitch (SLOT_MARK_NONE when none is). */
    /* 0x04 */ SlotMark m_marks[3];
    /* The side (player or boss) of the last mark stored; EggLastMech::FireMissile receives it. */
    /* 0x10 */ SlotSide m_side;
};
CHECK_SIZEOF(SlotResult, 0x14);

/* The part at 0xEC: the boss's slot machine and reaction sequence, with three SlotSwitch objects
 * (class, method and member names inferred except m_uEnableMarkBit; no RTTI;
 * Game/EggLastMechSlotManager.cpp). */
class SlotManager {
  public:
    enum State { STATE_START, STATE_NEW_ROUND, STATE_SPIN, STATE_WAIT, STATE_DONE };
    SlotManager(EggLastMech *mech);
    ~SlotManager();
    void HideDisplay();
    void OpenDisplay();
    /* slot is a switch index, 0 to 2 (not checked). */
    void SetDisplayReelPosition(int slot, float value);
    void StartNewRound();
    /* slot is a switch index, 0 to 2 (not checked). */
    void StopSlotByPlayer(int slot);
    /* Runs the sequence's state (m_state), then updates the three SlotSwitch objects. */
    void Update();
    /* The index of the first switch whose bit in m_spinningMask is set, or 0. */
    int GetFirstSpinningSlot();
    void ResetSlots();
    /* Stores mark (unless it is SLOT_MARK_NONE) for side and gives side's mark to slot. slot is 0
     * to 2 and side is SLOT_SIDE_PLAYER or SLOT_SIDE_BOSS; neither is checked. */
    void SelectSlot(int slot, SlotSide side, SlotMark mark);
    /* Stores a random mark for each side in m_selectedMark: one of its marks that is still unused,
     * or any of them when all were used. */
    void ChooseMarks();

    /* Matching workaround: the two inline helpers below are inferred (names too). The boss's Flee
     * state reads m_result.AreAllDifferent() and m_spinningMask through the boss's out-of-line
     * accessor GetSlotManager (USA (GUPE8P) 0x803114B4, 0x8031154C and 0x80311590). MWCC calls an
     * accessor out of line only where it is an argument or the object of an inline call that makes
     * up the whole condition; written as a plain member access, the accessor is expanded in place.
     * Revisit if the original helpers are found. */
    bool AreAllDifferent() const {
        return m_result.AreAllDifferent();
    }
    u32 GetSpinningMask() const {
        return m_spinningMask;
    }

    /* 0x00 */ EggLastMech *m_mech;
    /* HandleSlotReaction picks a reaction for it when it is 0 or more. */
    /* 0x04 */ SlotReaction m_reaction;
    /* 0x08 */ SlotResult m_result;
    /* 0x1C */ float m_waitTimer; /* counted down by the boss's frame time in STATE_WAIT */
    /* 0x20 */ State m_state;
    /* Owned: created by the constructor, deleted by the destructor in reverse order, and assumed
     * non-null on every update. The class has no copy operations of its own, so a copy would
     * share these pointers and delete them twice. */
    /* 0x24 */ SlotSwitch *m_switches[3];
    /* From EggLastMechSlotDisp2D::Create, so it can hold null. SetDisplayReelPosition and
     * OpenDisplay check it; HideDisplay and the reaction in STATE_WAIT of Update use it
     * unchecked. */
    /* 0x30 */ boost::shared_ptr<EggLastMechSlotDisp2D> m_display;
    /* 0x38 */ AudioLoopHandle m_spinSound;
    /* Bit i is set while switch i has no mark yet (7: none has one). */
    /* 0x54 */ u32 m_spinningMask;
    /* The marks (bits 0 to 4) not used yet (0x1F at first). */
    /* 0x58 */ u32 m_unusedMarkMask;
    /* For each side, the marks (bits 0 to 4) that it may still pick. The North American Xbox
     * release prints "m_uEnableMarkBit seems to be 0...", in Japanese, when no mark is left
     * (0x115350). */
    /* 0x5C */ u32 m_uEnableMarkBit[2];
    /* For each side, the mark picked (SLOT_MARK_MISSILE at first). */
    /* 0x64 */ SlotMark m_selectedMark[2];
};
CHECK_OFFSETOF(SlotManager, m_result, 0x8);
CHECK_OFFSETOF(SlotManager, m_waitTimer, 0x1C);
CHECK_OFFSETOF(SlotManager, m_display, 0x30);
CHECK_OFFSETOF(SlotManager, m_spinSound, 0x38);
CHECK_OFFSETOF(SlotManager, m_spinningMask, 0x54);
CHECK_OFFSETOF(SlotManager, m_selectedMark, 0x64);
CHECK_SIZEOF(SlotManager, 0x6C);

/* The part at 0xF0 (class, method and member names inferred; Game/EggLastMechPathNavigator.cpp):
 * moves the boss along a path. The boss's Pursuit and Flee states take their destination and their
 * turn target from it. */
class PathNavigator {
  public:
    /* Sets up m_path for path number 1 (SelectPathByNumber, whose result is not checked).
     * m_direction is left unset until SelectDirection writes it (0 in builds without
     * SHADOW_MATCHING). */
    PathNavigator(EggLastMech *mech);
    ~PathNavigator();
    /* When FindNearestOnLink (with the boss's position, the zero vector and a radius of 0) returns
     * false, returns before writing either vector (USA (GUPE8P) 0x8032D568). Otherwise moves
     * outPosition along m_path (AdvanceAlongPath, direction m_direction) by the distance from the
     * boss to the path's current point (GetPosition) plus the length of the boss's field_0x18 times
     * fn_8019FFE0's result, and, when outDirection is not null, sets outDirection to (0, 0, 1) when
     * m_direction is 1, or to (0, 0, -1) otherwise, rotated by the rotation AdvanceAlongPath gives.
     */
    void SampleNextPoint(Vector3 *outPosition, Vector3 *outDirection);
    /* Passes m_path, the boss's position, direction, the address of m_direction and a radius of 0
     * to FindNearestOnLink (the boss's states ignore the result). Pursuit passes the vector from
     * the boss to the player and Flee its negation. */
    void SelectDirection(const Vector3 &direction);

    /* 0x00 */ EggLastMech *m_mech;
    /* 0x04 */ SonicteamUSA::System::PathCtrl m_path;
    /* The direction along m_path: SampleNextPoint passes it to AdvanceAlongPath, and
     * SelectDirection lets FindNearestOnLink write it (0 or 1), which happens only when the path is
     * found and direction is not the zero vector (USA (GUPE8P) 0x8001A6C0-0x8001A7A8). The
     * constructor does not set it in the original, so SampleNextPoint needs an earlier
     * SelectDirection that wrote it: the boss's Flee and Pursuit states call SelectDirection on
     * entry, but with a zero vector (no player) the value stays unset. UpdateCornerMotion in the AI
     * state file picks motion 15 when it is 1 and motion 14 otherwise. */
    /* 0x5C */ int m_direction;
};
CHECK_OFFSETOF(PathNavigator, m_path, 0x4);
CHECK_OFFSETOF(PathNavigator, m_direction, 0x5C);
CHECK_SIZEOF(PathNavigator, 0x60);

/* The boss's camera (Game/EggLastMechCamera.h). */
class EggLastMechCamera;

/* The boss's part at 0xF8 (class, method and field names inferred; Game/EggLastMechArenaGrid.cpp)
 * that tracks which cell of a 3 by 3 grid the player and the boss stand in. A cell is ten times
 * its row (1 to 3, from z) plus its column (1 to 3, from x), split at -200 and 200. */
class ArenaGrid {
  public:
    ArenaGrid(EggLastMech *mech);
    ~ArenaGrid();

    /* Updates both cells and the time spent in them. Stops at the first character that no longer
     * exists, after clearing its cell. */
    void Update();
    /* Whether the boss's cell is a corner (11, 13, 31 or 33). */
    bool IsBossInCorner();
    /* A distance between the player's cell and the boss's: 0 for the same cell, 2 when the player
     * is in the centre, 4 when the player is in the cell opposite the boss's, 3 when the boss is in
     * a corner and they share no row or column, and otherwise the sum of the row and column
     * differences. The cells must be valid (not -1). */
    int GetCellDistance();
    /* The player's cell. The AI state file keeps an out-of-line copy (USA (GUPE8P) 0x803102A8),
     * which the BreakTime state calls. */
    int GetPlayerCell() const {
        return m_cell[0];
    }
    /* The boss's cell. Matching workaround: an inferred inline member (name inferred), of which no
     * copy is known. IsBossInCorner, which reads only this cell, stays a call in GetCellDistance
     * (USA (GUPE8P) 0x80334A14), which the compiler does only to a function that contains a call
     * that could be expanded as well. Revisit when a release with a copy turns up. */
    int GetBossCell() const {
        return m_cell[1];
    }
    /* Changes the cell of character index: keeps the old one and restarts the time spent in the new
     * one (inline function and name inferred).
     * Matching workaround: no release has a copy of this function. Update has these statements in
     * two places, and behind the second it computes the address of the time again (USA (GUPE8P)
     * 0x80334BA8), which this compiler does when their index has another integer type than the
     * loop's. The parameter's s32 gives that; with the loop's int in the statements 41 words
     * differ. Revisit if a copy or another reason for the second type is found. */
    void SetCell(s32 index, int cell) {
        if (m_cell[index] != cell) {
            m_prevCell[index] = m_cell[index];
            m_cell[index] = cell;
            m_cellTime[index] = 0.0f;
        }
    }

    /* 0x00 */ EggLastMech *m_mech;
    /* The player ([0]) and the boss ([1]). */
    /* 0x04 */ boost::weak_ptr<CharInfo> m_chars[2];
    /* -1 until a character is seen. */
    /* 0x14 */ int m_cell[2];
    /* 0x1C */ int m_prevCell[2];
    /* Reset to 0 when the cell changes. */
    /* 0x24 */ float m_cellTime[2];
};
CHECK_SIZEOF(ArenaGrid, 0x2C);

/* Arena center reference point: (0, 20, 0) in stage 40, otherwise lbl_805E07A0
 * (Game/EggLastMechArenaGrid.cpp; name inferred from its use as FeverRing spawn and camera
 * target). */
Vector3 GetArenaCenter();

/* The boss's effect and sound helper (class, method and member names inferred;
 * Game/EggLastMechEffectController.cpp). It keeps ten effect slots, which follow eight distinct
 * model frames; the modes of StartEffect and StopEffect select slots 0-3 (modes 0 and 4), 4, 5-6,
 * 7-8 or 9. */
class EffectController {
  public:
    EffectController(EggLastMech *mech);
    /* Stops every slot's effect. */
    ~EffectController();
    /* Plays sound id at the boss's position (AudioManager::Play, with id cut to 16 bits there). */
    void PlaySoundAtMech(int id);
    /* Starts sound id at the boss's position with this as its owner and returns its handle
     * (passes them to PlayLoopFollowingByTable). */
    AudioLoopHandle PlayLoopSound(u16 id);
    /* Plays sound id once through the sound manager (AudioManager::Play, with id cut to 16 bits
     * there). It does not read this; it is a member here only because the reaction code calls it
     * with m_effectController (inferred). */
    void PlaySound2D(int id);
    /* Stops the effects of the slots that mode selects. mode must be 0 to 5 to do anything. */
    void StopEffect(EffectMode mode);
    /* Starts mode's effect in the slots that mode selects. mode must be 0 to 5 to do anything. */
    void StartEffect(EffectMode mode);

  private:
    /* Starts mode's effect in slot at its model frame unless the slot already holds a live effect
     * with that id, stopping the old one first. slot must be 0 to 9 and mode 0 to 5. */
    void StartSlot(int slot, EffectMode mode);
    /* Stops the slot's effect when it is still alive and forgets it. slot must be 0 to 9. */
    void StopSlot(int slot);

    /* 0x00 */ EggLastMech *m_mech;
    /* 0x04 */ boost::weak_ptr<Effect::System::EffectElement> m_effects[10];
};
CHECK_SIZEOF(EffectController, 0x54);

/* The boss's countdown at 0x118 (class and member names inferred; no RTTI): the time left and the
 * time it was last set to. The boss's update subtracts fn_8019FFE0's result from m_time every
 * frame; the AI states set and test it through the inline members, which every caller expands.
 * EnemyBaseAI's floats at 0x6C and 0x70 are set and read the same way; whether they are the same
 * class is not known. */
class CountdownTimer {
  public:
    /* Whether the time has run out (m_time below 0). The callers test the bool that this result
     * variable holds (USA (GUPE8P) 0x80310254..0x8031026C); a plain return of the comparison
     * branches on it directly. */
    bool IsExpired() const {
        bool expired = false;
        if (m_time < 0.0f) {
            expired = true;
        }
        return expired;
    }
    void Set(float time) {
        m_time = time;
        m_duration = time;
    }
    /* The time left, 0 once it has run out. */
    float GetRemaining() const {
        return m_time < 0.0f ? 0.0f : m_time;
    }
    /* The fraction of the time left, or 0 when the time was set to 0.01 or less. */
    float GetRatio() const {
        return m_duration > 0.01f ? m_time / m_duration : 0.0f;
    }

    /* 0x0 */ float m_time;
    /* 0x4 */ float m_duration;
};
CHECK_SIZEOF(CountdownTimer, 0x8);

/* EggLastMech::EggLastMech (class name from RTTI, with EnemyCharInfo and
 * boost::enable_shared_from_this<EggLastMech::EggLastMech> as its bases): the character info and
 * logic of the boss that the gadget's task, EggLastMech::EggLastMechTask, creates. Method and
 * member names (except inherited ones) are inferred from EggLastMech.cpp and its callers. */
class EggLastMech : public EnemyCharInfo, public boost::enable_shared_from_this<EggLastMech> {
  public:
    EggLastMech(Task *task);
    virtual ~EggLastMech();

    /* Allocates the boss for task and returns the shared pointer that owns it. */
    static boost::shared_ptr<EggLastMech> Create(Task *task);

    /* For id -2, calls fn_801FABE4 on the message manager (UnkManager_80109D64); -1 does nothing.
     * Any other id is passed to UnkManager_80109D64::EntryMessage plus 0x11E, 0x149 or 0x15D for
     * the stages 37, 39 and 40 (g_gameState.currentStage.stageIndex; other stages pass nothing),
     * with Enable called before and Disable after while the messages are disabled. It takes no
     * object. That it is a static member of the boss is inferred, and so is its place in this file:
     * it is the first function after the stage message file (Game/fn_802FA9C0.cpp), and nothing in
     * the code places it on one side of that boundary. */
    static void ShowMessage(MessageId id);

    /* Reads the position and rotation from the owner, installs the command handler, builds the
     * model wrapper, the probe, the Target, the state machine and the parts, and enters the Start
     * state. */
    void Init(SetAdapter *owner);
    void Update(float dt);

    bool IsStopped();
    void SpawnBomb(SlotSide side);
    void FireMissile(SlotSide side, int index);
    Vector3 GetVectorToPlayer();
    Matrix34 *GetNodeMatrix(unsigned int nodeId);
    Unk801A4430 *GetMotionControl();
    void StopEffect(EffectMode mode);
    void StartEffect(EffectMode mode);
    void OnMotionEvent(EnemyMotionEventArg &event);
    void ApplyDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void InitCollision();
    void InitModel();
    void InitCommandHandler();
    void OnCommand(CharCommand &command);
    bool IsPlayingHalfHealthEvent();
    void StartReactionState(SlotReaction reaction);
    void UnlockStateMachine();
    void LockStateMachine();
    void ChangeState(EggLastMechAIStateBase *state, std::intptr_t arg);
    void CheckDefeated();
    void HandleSlotReaction();

    /* Inline members whose out-of-line copies the original emits in this file (USA (GUPE8P)
     * 0x802FB1B8, 0x802FB430 and 0x802FCE30) and other files call: they call inline functions
     * (the weak_ptr copy and shared_from_this), so MWCC does not expand them. They return a copy of
     * m_player, a weak pointer to the boss and a shared pointer to the boss. */
    boost::weak_ptr<CharInfo> GetPlayer() const {
        return m_player;
    }
    boost::weak_ptr<EggLastMech> GetWeakSelf() {
        return shared_from_this();
    }
    boost::shared_ptr<EggLastMech> GetSharedSelf() {
        return shared_from_this();
    }

    /* Accessors whose out-of-line copies the AI state file keeps (USA (GUPE8P) 0x803102B8,
     * 0x803102B0 and 0x80311710). MWCC calls them out of line where the result is the object or an
     * argument of an inline call that makes up a whole statement or condition, and expands them
     * everywhere else. */
    CountdownTimer *GetTimer() {
        return &m_timer;
    }
    ArenaGrid *GetArenaGrid() {
        return m_arenaGrid;
    }
    SlotManager *GetSlotManager() {
        return m_slotManager;
    }
    /* Matching workaround: accessors for the parts at 0xF0 and 0xF4, inferred from evaluation
     * order alone (names inferred): no region keeps an out-of-line copy of either. Pursuit::Enter,
     * Flee::Enter and Event::Execute load the part pointer before the call that computes the
     * argument and keep it across that call (USA (GUPE8P) 0x80311320, 0x80311738 and
     * 0x80311F78). MWCC does that for an inline accessor as the object of the call, and loads a
     * member read after the call. A named local holding the pointer gives the same code. Every
     * other read of the two parts in the states compiles the same through these accessors.
     * Revisit if a copy or another expansion turns up. */
    PathNavigator *GetPathNavigator() {
        return m_pathNavigator;
    }
    EggLastMechCamera *GetCamera() {
        return m_camera;
    }
    /* An accessor like the ones above. Matching workaround: an inferred inline member (name
     * inferred), of which no copy is known. PlayEventCue, the function that plays an event's sound
     * and shows its message, uses it and stays a call in End::Enter and Event::Execute (USA
     * (GUPE8P) 0x80310164 and 0x80311DAC), which the compiler does only to a function that contains
     * a call that could be expanded as well. Revisit when a release with a copy turns up. */
    EffectController *GetEffectController() {
        return m_effectController;
    }

    /* 0xC4 */ UnkBitFlags_80014E04 field_0xC4;
    /* The model wrapper that EnemyRender::Create builds. */
    /* 0xC8 */ boost::shared_ptr<EnemyRender> m_model;
    /* 0xD0 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* Created by fn_801E7128 with 0x800 and flag 1. */
    /* 0xD8 */ boost::shared_ptr<Target> m_target;
    /* The character info that PlayerManager::GetPlayer returns for g_player1Id when the boss is
     * built (FireMissile casts it to Player::PlayerBase). */
    /* 0xE0 */ boost::weak_ptr<CharInfo> m_player;
    /* 0xE8 */ StateMachine *m_stateMachine;
    /* 0xEC */ SlotManager *m_slotManager;
    /* 0xF0 */ PathNavigator *m_pathNavigator;
    /* 0xF4 */ EggLastMechCamera *m_camera;
    /* 0xF8 */ ArenaGrid *m_arenaGrid;
    /* 0xFC */ EffectController *m_effectController;
    /* The task that created the boss (the constructor's argument); fn_80336888 creates its
     * object under it. */
    /* 0x100 */ Task *m_task;
    /* Set by the first update in which the health is below 150, which also passes 1 to
     * ShowMessage. */
    /* 0x104 */ bool m_hasTakenDamage;
    /* Set by SlotManager::SelectSlot and cleared on every update. */
    /* 0x105 */ bool m_slotSelectedThisFrame;
    /* Starts at 150; ApplyDamage subtracts the attack's damage and sets it to 0 when the result is
     * below 0; Update sets it to 0 when fn_802DFA00 returns true. */
    /* 0x108 */ float m_health;
    /* Current event index (0 to 7), set by AIState::BeginEvent. */
    /* 0x10C */ EventId m_currentEvent;
    /* Bit i is set once event i has started (AIState::BeginEvent). */
    /* 0x110 */ UnkBitFlags_80014E04 m_playedEvents;
    /* Every update subtracts dt and clamps to 0; OnHitBefore tests whether it is > 0 (never set
     * nonzero in this file). */
    /* 0x114 */ float field_0x114;
    /* Set and tested by the AI states. Every update subtracts fn_8019FFE0's result from its time
     * (no lower limit). */
    /* 0x118 */ CountdownTimer m_timer;
    /* The step of the AI states that have several (End, FeverBombFailed, FeverBomb, FeverMissile
     * and Event), reset to 0 when they are entered; Flee resets it too. The constructor does not
     * initialise it. */
    /* 0x120 */ int m_phase;
    /* Set by Flee when ArenaGrid::GetCellDistance gives at most 2, cleared by Pursuit and by Flee
     * once the timer ratio drops below 0.7 and the distance is at least 2. While set, Brake and
     * Flee play reverse motions, and Flee moves at 0.6 times speed while turning toward
     * m_position - direction instead of m_position + direction. The constructor does not
     * initialise it. */
    /* 0x124 */ bool m_reverseFlee;
};
CHECK_OFFSETOF(EggLastMech, m_timer, 0x118);
CHECK_OFFSETOF(EggLastMech, m_phase, 0x120);
CHECK_OFFSETOF(EggLastMech, m_reverseFlee, 0x124);
CHECK_SIZEOF(EggLastMech, 0x128);

} // namespace EggLastMech

/* Parameters passed to EggLastMechFeverRing::CreateFeverRingGenerator (struct and member names
 * inferred). The generator's constructor (USA (GUPE8P) 0x80357B24) copies them to its 0x28 and
 * replaces a ringCount that is not positive with lbl_805F3CA8, the default ring count of
 * ScatteringRing::Create, whose record (ScatteringRing::UnkScatterRecord_800B7E40) has the same
 * two members. It is another type: the boss's FeverRing reaction calls this file's own copy of the
 * compiler-generated constructor (0x803125FC), not the record's (0x800B7E40), and then stores
 * EggLastMech::GetArenaCenter() and 30. */
struct EggLastMechFeverRingParams {
    /* 0x0 */ Vector3 position;
    /* 0xC */ int ringCount;
};
CHECK_SIZEOF(EggLastMechFeverRingParams, 0x10);

namespace EggLastMechFeverRing {
/* Creates an EggLastMechFeverRing::EggLastMechFeverRingGenerator task (class name from RTTI, USA
 * (GUPE8P) 0x80512B94) with params under the task that TaskManager::GetTaskRoot returns for 11
 * (name inferred; the return type is not known, and the caller ignores the result). */
void CreateFeverRingGenerator(const EggLastMechFeverRingParams *params);
} // namespace EggLastMechFeverRing

#endif
