#ifndef GAME_BOSS_EGGLASTMECH_EGGLASTMECH_H
#define GAME_BOSS_EGGLASTMECH_EGGLASTMECH_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Common/CountdownTimer.h"
#include "Game/Boss/EggLastMech/EggLastMechSlotDisp2D.h"
#include "Game/Effect/EffectKage.h"
#include "Game/Enemy/EnemyCharInfo.h"
#include "Game/System/Task.h"
#include "Game/Enemy/EnemyMotionEventArg.h"
#include "Game/System/BitSet.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "Game/Sound/SoundId.h"
#include "Game/Path/PathCtrl.h"
#include "boost/enable_shared_from_this.hpp"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;
class Target;
class EnemyMotion;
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

/* The model frame whose position the boss's Target follows. SpawnBomb's bomb starts there, and a
 * hit on the part with this frame id (param.m_defenderRange) hurts the boss (name inferred). */
static const int kTargetFrame = 0x36;

/* The nodes of the boss's model that its effects and the slot switches follow, by their ids (names
 * inferred). One type for both by inference: in the PS2 release (SLUS-21261) the effects' table
 * (0x85F8A0) and SlotSwitch hold the ids as two-byte enumerations, and GetNodeMatrix takes one: an
 * entry of the table is passed to it unchanged (0x64150C), and it widens the id itself
 * (0x602F54). */
enum NodeId {
    NODE_1388 = 0x1388,
    NODE_1389 = 0x1389,
    NODE_1394 = 0x1394,
    NODE_139E = 0x139E,
    NODE_13A8 = 0x13A8,
    NODE_13B2 = 0x13B2,
    NODE_13CE = 0x13CE,
    NODE_13CF = 0x13CF,
    /* The three switches: 0x13DA minus the SlotId. */
    NODE_SLOT_2 = 0x13D8,
    NODE_SLOT_1 = 0x13D9,
    NODE_SLOT_0 = 0x13DA
};

/* Boss enumerations (type and enumerator names inferred from the state classes, tables and
 * callers). The PS2 release (SLUS-21261) stores and passes these as single bytes: SlotId
 * (0x610FC0, 0x610E98, 0x610DDC, 0x6113D8, 0x637FE4, 0x639BB8/0x639BBC, 0x6390A0), SlotMark and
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
/* Indices into EffectController's effect table (USA 0x8050FD68). The names follow the
 * effect records in EggLastMechEffect.one and the common BossEnd effect. */
enum EffectMode {
    EFFECT_MODE_RUN,
    EFFECT_MODE_FALL,
    EFFECT_MODE_BOOST,
    EFFECT_MODE_JET,
    EFFECT_MODE_BRAKE,
    EFFECT_MODE_BOSS_END
};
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

/* EggLastMech::EggLastMechAIStateBase (class name from RTTI): the base of the boss's AI states
 * (EggLastMech::AIState::*, EggLastMechAIState.h). Its vtable (0x8055BBC0, USA (GUPE8P)) has
 * the destructor and four null slots, which the states fill. The slot names are inferred from the
 * state changes and the update (StateMachine). */
class EggLastMechAIStateBase {
  public:
    virtual ~EggLastMechAIStateBase() {}
    /* Called with the boss and the state change's argument when the state is entered. The Brake
     * state receives the state to change to next, an EggLastMechAIStateBase * (StartReactionState,
     * Pursuit and Flee), the Idle state the address of the time to wait, a float (FeverMissile), or
     * null, and the EventStart and Event states an EventId converted to a pointer. The others
     * ignore it. It is a void pointer because of two calls in the PS2 release (SLUS-21261).
     * HandleSlotReaction sign-extends the event once more when it passes it (0x604E60), which
     * CodeWarrior does for a conversion to a pointer or to an unsigned type, and
     * FeverMissile::Execute completes the address of the time behind the state argument (0x60D934),
     * which it does not for a conversion to an integer type. */
    virtual void Enter(EggLastMech *mech, void *arg) = 0;
    /* Called with the boss on every update while the state is current. */
    virtual void Execute(EggLastMech *mech) = 0;
    /* Called with the boss when the state is left. */
    virtual void Exit(EggLastMech *mech) = 0;
    /* Returns the state's number (AIState::StateId). IsPlayingHalfHealthEvent compares the
     * full result with STATE_EVENT in the PS2 release (SLUS-21261, 0x604878 to 0x604884). */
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
    void ChangeState(EggLastMechAIStateBase *state, void *arg) {
        if (!IsLocked() || m_updating) {
            if (m_current) {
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

/* EggLastMech::SlotSwitch (class name from the RTTI name of its damage callback's bind type, USA
 * (GUPE8P) 0x8050F044; EggLastMechSlotSwitch.cpp): one of the three switches that SlotManager
 * creates with the boss and their index (0 to 2). Each turns a five-symbol reel (m_reelPos) and
 * carries its own model, collision object, target and effect. Method and member names are inferred
 * from EggLastMechSlotSwitch.cpp. */
class SlotSwitch {
  public:
    enum State { STATE_START, STATE_TURN, STATE_STOP, STATE_SETTLE, STATE_DONE };
    /* index must be 0 to 2: it selects the model data from a three-entry table without a check. The
     * model (EnemyRender::Create) and the target (Target::Create) must be created: they are used
     * without a check. The collision object (CreateSphere) is tested before the callback is
     * installed, but Update, Reset and StopAt use it unconditionally, so it must be created too.
     * The callback holds a raw this, so its calls must end before the switch is destroyed. */
    SlotSwitch(EggLastMech *mech, SlotId index);
    ~SlotSwitch();
    /* The collision object's damage callback: a homing attack gets ATTACK_RESULT_DAMAGED and passes
     * the hit to the boss, which then stops this switch for the player's side
     * (SlotManager::StopSlotByPlayer). Every other attack is blocked. The attack locked from
     * param.m_attacker is used without a null check (USA (GUPE8P) 0x8032ECB4), so it must still be
     * alive when the callback runs. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Makes the switch hittable again: sets m_hittable and the target's Status::Enabled, enables
     * the collision object and returns to STATE_START. */
    void Reset();
    /* Stops the reel at mark: clears m_hittable and the target's Status::Enabled, disables the
     * collision object and enters STATE_STOP, in which the reel turns on until it reaches mark. */
    void StopAt(SlotMark mark);
    /* Turns the reel and moves the model, collision object and target with it. Both the boss and
     * switch models must have the requested nodes. Update dereferences both results of
     * GetNodeMatrix without a null check. UpdateClumpUVAnim accepts a null clump. */
    void Update();
    /* The matrix of this switch's node on the boss model (inline; defined in the source file). */
    Matrix34 *GetNodeMatrix();

    /* STATE_START after Reset and the constructor, STATE_TURN while turning, STATE_STOP until the
     * reel reaches m_targetMark, STATE_SETTLE while it settles and STATE_DONE once stopped. */
    /* 0x00 */ State m_state;
    /* 0x04 */ EggLastMech *m_mech;
    /* 0x08 */ SlotId m_index;
    /* The switch's node on the boss model (NODE_SLOT_0 minus the index). */
    /* 0x0C */ NodeId m_nodeId;
    /* The symbol to stop at, from StopAt. */
    /* 0x10 */ SlotMark m_targetMark;
    /* The time left to settle in STATE_SETTLE (0.2 seconds at first). */
    /* 0x14 */ float m_settleTimer;
    /* 0x18 */ boost::shared_ptr<EnemyRender> m_model;
    /* 0x20 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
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
    /* The reel's model (s_modelFiles in EggLastMechSlotSwitch.cpp, by m_index). */
    /* 0x40 */ RpClump *m_reelClump;
};
CHECK_OFFSETOF_GC(SlotSwitch, m_model, 0x18);
CHECK_OFFSETOF_GC(SlotSwitch, m_effect, 0x30);
CHECK_OFFSETOF_GC(SlotSwitch, m_reelPos, 0x38);
CHECK_OFFSETOF_GC(SlotSwitch, m_reelClump, 0x40);
CHECK_SIZEOF_GC(SlotSwitch, 0x44);
CHECK_SIZEOF_PS2(SlotSwitch, 0x40);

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
CHECK_SIZEOF_GC(SlotResult, 0x14);

/* The part at 0xEC: the boss's slot machine and reaction sequence, with three SlotSwitch objects
 * (class, method and member names inferred except m_uEnableMarkBit; no RTTI;
 * EggLastMechSlotManager.cpp). */
class SlotManager {
  public:
    enum State { STATE_START, STATE_NEW_ROUND, STATE_SPIN, STATE_WAIT, STATE_DONE };
    SlotManager(EggLastMech *mech);
    ~SlotManager();
    void HideDisplay();
    void OpenDisplay();
    /* slot is a switch index, SLOT_0 to SLOT_2 (not checked). */
    void SetDisplayReelPosition(SlotId slot, float value);
    void StartNewRound();
    /* slot is a switch index, SLOT_0 to SLOT_2 (not checked). */
    void StopSlotByPlayer(SlotId slot);
    /* Runs the sequence's state (m_state), then updates the three SlotSwitch objects. */
    void Update();
    /* The index of the first switch whose bit in m_spinningMask is set, or SLOT_0. */
    SlotId GetFirstSpinningSlot();
    void ResetSlots();
    /* Stores mark (unless it is SLOT_MARK_NONE) for side and gives side's mark to slot. slot is
     * SLOT_0 to SLOT_2 and side is SLOT_SIDE_PLAYER or SLOT_SIDE_BOSS; neither is checked. */
    void SelectSlot(SlotId slot, SlotSide side, SlotMark mark);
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
CHECK_OFFSETOF_GC(SlotManager, m_result, 0x8);
CHECK_OFFSETOF_GC(SlotManager, m_waitTimer, 0x1C);
CHECK_OFFSETOF_GC(SlotManager, m_display, 0x30);
CHECK_OFFSETOF_GC(SlotManager, m_spinSound, 0x38);
CHECK_OFFSETOF_GC(SlotManager, m_spinningMask, 0x54);
CHECK_OFFSETOF_GC(SlotManager, m_selectedMark, 0x64);
CHECK_SIZEOF_GC(SlotManager, 0x6C);
CHECK_SIZEOF_PS2(SlotManager, 0x80);

/* The part at 0xF0 (class, method and member names inferred; EggLastMechPathNavigator.cpp):
 * moves the boss along a path. The boss's Pursuit and Flee states take their destination and their
 * turn target from it. */
class PathNavigator {
  public:
    /* Sets up m_path for path number 1 (SelectPathByNumber, whose result is not checked).
     * m_direction is left unset until SelectDirection writes it (PATH_DIRECTION_FORWARD in builds
     * without SHADOW_MATCHING). */
    PathNavigator(EggLastMech *mech);
    ~PathNavigator();
    /* When MoveToNearestPoint (with the boss's position, the zero vector and a radius of 0) returns
     * false, returns before writing either vector (USA (GUPE8P) 0x8032D568). Otherwise moves
     * outPosition along m_path in m_direction by the distance from the boss to the path's
     * current point plus m_velocity.Length() times GetDeltaTime(). If outDirection is non-null,
     * the rotation from AdvanceAlongPath turns (0, 0, 1) for backward travel or (0, 0, -1) for
     * forward travel into the requested direction.
     */
    void SampleNextPoint(Vector3 *outPosition, Vector3 *outDirection);
    /* Passes m_path, the boss's position, direction, the address of m_direction and a radius of 0
     * to MoveToNearestPoint (the boss's states ignore the result). Pursuit passes the vector from
     * the boss to the player and Flee its negation. */
    void SelectDirection(const Vector3 &direction);

    /* 0x00 */ EggLastMech *m_mech;
    /* 0x04 */ SonicteamUSA::System::PathCtrl m_path;
    /* The direction along m_path: SampleNextPoint passes it to AdvanceAlongPath, and
     * SelectDirection lets MoveToNearestPoint write it, which happens only when the path is found
     * and direction is not the zero vector (USA (GUPE8P) 0x8001A6C0-0x8001A7A8). The constructor
     * does not set it in the original, so SampleNextPoint needs an earlier SelectDirection that
     * wrote it: the boss's Flee and Pursuit states call SelectDirection on entry, but with a zero
     * vector (no player) the value stays unset. UpdateCornerMotion in the AI state file picks
     * EGGLASTBOSS_TURNR when it is backward and EGGLASTBOSS_TURNL otherwise. */
    /* 0x5C */ PathDirection m_direction;
};
CHECK_OFFSETOF(PathNavigator, m_path, 0x4);
CHECK_OFFSETOF(PathNavigator, m_direction, 0x5C);
CHECK_SIZEOF(PathNavigator, 0x60);

/* The boss's camera (EggLastMechCamera.h). */
class EggLastMechCamera;

/* The boss's part at 0xF8 (class, method and field names inferred; EggLastMechArenaGrid.cpp)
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

/* Arena center reference point: (0, 20, 0) in stage 40, otherwise g_zeroVector
 * (EggLastMechArenaGrid.cpp; name inferred from its use as FeverRing spawn and camera
 * target). */
Vector3 GetArenaCenter();

/* The boss's effect and sound helper (class, method and member names inferred;
 * EggLastMechEffectController.cpp). It keeps ten effect slots, which follow eight distinct
 * model frames. Running and braking share slots 0 to 3. Falling uses slot 4, boost uses 5
 * and 6, the jets use 7 and 8, and the final effect uses 9. */
class EffectController {
  public:
    EffectController(EggLastMech *mech);
    /* Stops every slot's effect. */
    ~EffectController();
    /* Plays sound id at the boss's position (AudioManager::Play). The id is an enumeration: a word
     * on the GameCube, cut to 16 bits for AudioManager::Play (USA (GUPE8P) 0x80336B78), and an
     * unsigned 16-bit value in the PS2 release (SLUS-21261), which passes it on as it is
     * (0x641380). */
    void PlaySoundAtMech(SoundId id);
    /* Starts sound id at the boss's position with this as its owner and returns its handle
     * (passes them to PlayLoopFollowingByTable). */
    AudioLoopHandle PlayLoopSound(u16 id);
    /* Plays sound id once through the sound manager (AudioManager::Play). Takes SoundId (32-bit on
     * GameCube with clrlwi at USA 0x80336B34, 16-bit unsigned in the PS2 release at 0x641310
     * without masking). It does not read this; it is a member here only because the reaction code
     * calls it with m_effectController (inferred). */
    void PlaySound2D(SoundId id);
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

    /* For id -2, calls MessageManager::Clear; -1 does nothing. Any other id is passed to
     * MessageManager::EntryMessage plus 0x11E in Stage::BossEggmanRobbo_0612, 0x149 in
     * Stage::BossEggmanRobbo_0614 and 0x15D in Stage::BossEggmanRobbo_0615 (other stages pass
     * nothing), with Enable called before and Disable after while the messages are disabled. It
     * takes no object. That it is a static member of the boss is inferred, and so is its place in
     * this file: it is the first function after the voice file (GunSoldierVoice.cpp), and
     * nothing in the code places it on one side of that boundary. */
    static void ShowMessage(MessageId id);

    /* Reads the position and rotation from the owner, installs the command handler, builds the
     * model wrapper, the collision object, the Target, the state machine and the parts, and enters
     * the Start state. */
    void Init(SetAdapter *owner);
    void Update(float dt);

    bool IsStopped();
    void SpawnBomb(SlotSide side);
    void FireMissile(SlotSide side, int index);
    Vector3 GetVectorToPlayer();
    Matrix34 *GetNodeMatrix(NodeId nodeId);
    EnemyMotion *GetMotionControl();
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
    void ChangeState(EggLastMechAIStateBase *state, void *arg);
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

    /* 0xC4 */ BitSet32 field_0xC4;
    /* The model wrapper that EnemyRender::Create builds. */
    /* 0xC8 */ boost::shared_ptr<EnemyRender> m_model;
    /* 0xD0 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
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
    /* The task that created the boss (the constructor's argument); CreateMaterialBlink creates its
     * object under it. */
    /* 0x100 */ Task *m_task;
    /* Set by the first update in which the health is below 150, which also passes 1 to
     * ShowMessage. */
    /* 0x104 */ bool m_hasTakenDamage;
    /* Set by SlotManager::SelectSlot and cleared on every update. */
    /* 0x105 */ bool m_slotSelectedThisFrame;
    /* Starts at 150; ApplyDamage subtracts the attack's damage and sets it to 0 when the result is
     * below 0; Update sets it to 0 when BossForceClear::IsTriggered returns true. */
    /* 0x108 */ float m_health;
    /* Current event index (0 to 7), set by AIState::BeginEvent. */
    /* 0x10C */ EventId m_currentEvent;
    /* Bit i is set once event i has started (AIState::BeginEvent). */
    /* 0x110 */ BitSet32 m_playedEvents;
    /* Countdown timer tested in OnHitBefore to cancel hits when > 0 and the locked attacker owner
     * has CATEGORY_PLAYER (name inferred). Cleared in the constructor, decremented by dt and
     * clamped to 0 each Update, and never set nonzero in the recovered code; in addition,
     * OnHitBefore checks param.m_attacker's owner (which for EggLastMech's body attack is the boss
     * itself, CATEGORY_ENEMY), not param.m_defender's. */
    /* 0x114 */ float m_hitCancelTimer;
    /* Set and tested by the AI states. Each update subtracts GetDeltaTime() from the remaining
     * time, which can become negative. */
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
CHECK_OFFSETOF_GC(EggLastMech, m_timer, 0x118);
CHECK_OFFSETOF_GC(EggLastMech, m_phase, 0x120);
CHECK_OFFSETOF_GC(EggLastMech, m_reverseFlee, 0x124);
CHECK_SIZEOF_GC(EggLastMech, 0x128);
CHECK_SIZEOF_PS2(EggLastMech, 0x170);

} // namespace EggLastMech

/* Parameters passed to EggLastMechFeverRing::CreateFeverRingGenerator (struct and member names
 * inferred). The generator's constructor (USA (GUPE8P) 0x80357B24) copies them to its 0x28 and
 * replaces a ringCount that is not positive with g_defaultRingCount, the default ring count of
 * ScatteringRing::Create, whose record (ScatteringRing::ScatteringRingParams) has the same two
 * members. It is another type: the boss's FeverRing reaction calls this file's own copy of the
 * compiler-generated constructor (0x803125FC), not the record's (0x800B7E40), and then stores
 * EggLastMech::GetArenaCenter() and 30. */
struct EggLastMechFeverRingParams {
    /* 0x0 */ Vector3 position;
    /* 0xC */ int ringCount;
};
CHECK_SIZEOF_GC(EggLastMechFeverRingParams, 0x10);

namespace EggLastMechFeverRing {
/* Creates an EggLastMechFeverRing::EggLastMechFeverRingGenerator task (class name from RTTI, USA
 * (GUPE8P) 0x80512B94) with params under the Gadget root (name inferred; the return type is not
 * known, and the caller ignores the result). */
void CreateFeverRingGenerator(const EggLastMechFeverRingParams *params);
} // namespace EggLastMechFeverRing

#endif
