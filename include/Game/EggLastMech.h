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
struct Unk801A35ACParameters;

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

/* The model frame whose position the boss's Target follows. fn_802FACE8's effect starts there, and
 * an attack callback whose part (param.field_0x14) has this frame id hurts the boss (name
 * inferred). */
static const int kTargetFrame = 0x36;

/* EggLastMech::EggLastMechAIStateBase (class name from RTTI): the base of the boss's AI states
 * (EggLastMech::AIState::*, Game/EggLastMechAIState.h). Its vtable (0x8055BBC0, USA (GUPE8P)) has
 * the destructor and four null slots, which the states fill. The slot names are inferred from the
 * state changes and the update (UnkStateMachine_802FD008). */
class EggLastMechAIStateBase {
  public:
    virtual ~EggLastMechAIStateBase() {}
    /* Called with the boss and the state change's argument when the state is entered. The
     * argument is a number (0, 1, a bit index of field_0x110 or an event index) or a pointer
     * converted to std::intptr_t: the Brake state receives the state to change to next
     * (fn_802FCEDC, Pursuit and Flee), and the Idle state the address of the time to wait
     * (FeverMissile) or 0. Each converts it back to the pointer type it was made from. */
    virtual void Enter(EggLastMech *mech, std::intptr_t arg) = 0;
    /* Called with the boss on every update while the state is current. */
    virtual void Execute(EggLastMech *mech) = 0;
    /* Called with the boss when the state is left. */
    virtual void Exit(EggLastMech *mech) = 0;
    /* Returns a number; fn_802FCE60 compares it with 4. */
    virtual int GetId() = 0;
};
CHECK_SIZEOF(EggLastMechAIStateBase, 0x4);

/* The boss's current and previous AI state (placeholder name; the original class is unknown).
 * EggLastMech's Init allocates it with plain new and constructs it inline. */
class UnkStateMachine_802FD008 {
  public:
    UnkStateMachine_802FD008(EggLastMech *mech)
        : m_mech(mech), m_current(0), m_previous(0), m_lock(0), m_updating(false) {}
    /* EggLastMech's destructor keeps delete's own null test after its own one (USA (GUPE8P)
     * 0x802FD6A4), which MWCC emits only for a class with a declared destructor. */
    ~UnkStateMachine_802FD008() {}

    /* Inline members (names inferred from what they do). ChangeState stays a call in the game (USA
     * 0x802FD008), so it contains a call that could be expanded as well: that of IsLocked, which
     * the PS2 release (SLUS-21261) has as a function of its own (0x604AB0), called where it expands
     * ChangeState. */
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
    /* fn_802FCFD0 counts it up and fn_802FCFBC down; while it is not 0, ChangeState changes the
     * state only during the current state's Execute (m_updating set). */
    /* 0x0C */ int m_lock;
    /* 0x10 */ bool m_updating;
};
CHECK_SIZEOF(UnkStateMachine_802FD008, 0x14);

/* The five parts the boss owns (placeholder names after their constructors; the original classes
 * are not known). Each is constructed with the boss and deleted by the destructor; the sizes are
 * the ones Init allocates. Only the members that this file uses are declared; the rest of each
 * layout is not recovered. */

/* EggLastMech::EggLastMechSlotDisp2D (class name from the RTTI name of its shared pointer's
 * counter, USA (GUPE8P) 0x8050EF18; Game/EggLastMechSlotDisp2D.cpp): the slot machine's 2D
 * display, which Unk803142C0 holds in a shared pointer. Its members forward to the
 * implementation (class name from the RTTI name of its draw callback's bind type, USA
 * 0x8050EA84), defined in the display's file, without testing m_impl: the constructor's
 * allocation must have succeeded. Method names are placeholders. */
class EggLastMechSlotDisp2D {
  public:
    class Impl;

    EggLastMechSlotDisp2D();
    ~EggLastMechSlotDisp2D();

    void fn_8032D9D8();
    void fn_8032D9E8();
    void fn_8032DA18(int part, float value);
    void fn_8032DA3C(int choice, int kind);

    /* 0x00 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(EggLastMechSlotDisp2D, 0x4);

/* Returns a new EggLastMechSlotDisp2D in a shared pointer (behaviour from its body). When the
 * allocation fails it skips the constructor and returns a shared pointer holding null (USA
 * (GUPE8P) 0x8032D764). */
boost::shared_ptr<EggLastMechSlotDisp2D> fn_8032D744();

/* EggLastMech::SlotSwitch (class name from the RTTI name of its attack callback's bind type,
 * USA (GUPE8P) 0x8050F044; Game/EggLastMechSlotSwitch.cpp): one of the three switches that
 * Unk803142C0 creates with the boss and their index (0 to 2). Each turns a five-symbol reel
 * (field_0x38) and carries its own model, probe, target and effect. Method names are
 * placeholders. */
class SlotSwitch {
  public:
    /* index must be 0 to 2: it selects the model data from a three-entry table without a
     * check. The model (fn_802CDB08) and the target (fn_801E72DC) must be created: they are used
     * without a check. The probe (fn_800C7EA8) is tested before the callback is installed, but
     * fn_8032EFE4, fn_8032ED90 and fn_8032EEB8 use it unconditionally, so it must be created too.
     * The callback holds a raw this, so its calls must end before the switch is destroyed. */
    SlotSwitch(EggLastMech *mech, int index);
    ~SlotSwitch();
    /* The probe's attack callback (behaviour from its body): an attack whose word at 0x40 has
     * bit 3 set is accepted (param.field_0x54 = 1) and passes the hit to the boss, which then
     * gives this switch a choice (Unk803142C0::fn_80313C98); any other attack is answered with
     * 5. The attack locked from param.field_0x0 is used without a null check (USA (GUPE8P)
     * 0x8032ECB4), so it must still be alive when the callback runs. */
    void fn_8032EC7C(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Makes the switch hittable again (behaviour from its body): sets field_0x3C and the
     * target's bit 0, enables the probe and returns to state 0. */
    void fn_8032ED90();
    /* Stops the reel at choice (behaviour from its body): clears field_0x3C and the target's
     * bit 0, disables the probe and enters state 2, in which the reel turns on until it reaches
     * the symbol of choice. */
    void fn_8032EEB8(int choice);
    /* Turns the reel and moves the model, the probe and the target with it (behaviour from its
     * body). Both matrix lookups must succeed: GetNodeMatrix's and the model's fn_802CD560 (both
     * through fn_801A46E4, which can return null) are used without a check. fn_80039B94 accepts
     * a null clump. */
    void fn_8032EFE4();
    /* The matrix of this switch's node on the boss model (inline; defined in the source file). */
    Matrix34 *GetNodeMatrix();

    /* The state: 0 after fn_8032ED90 and the constructor, 1 while turning, 2 until the reel
     * reaches field_0x10, 3 while it settles and 4 once stopped. */
    /* 0x00 */ int field_0x0;
    /* 0x04 */ EggLastMech *m_mech;
    /* 0x08 */ int m_index;
    /* The boss model's node for this switch (0x13DA minus the index), passed to fn_801A46E4. */
    /* 0x0C */ unsigned int field_0xC;
    /* The symbol to stop at, from fn_8032EEB8. */
    /* 0x10 */ int field_0x10;
    /* The time left to settle in state 3 (0.2 seconds at first). */
    /* 0x14 */ float field_0x14;
    /* 0x18 */ boost::shared_ptr<EnemyRender> field_0x18;
    /* 0x20 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> field_0x20;
    /* 0x28 */ boost::shared_ptr<Target> field_0x28;
    /* 0x30 */ boost::weak_ptr<Effect::System::EffectElement> field_0x30;
    /* The reel's position, nominally from 0 up to 5/6, one sixth per symbol. Passed to
     * EggLastMechSlotDisp2D's fn_8032DA18 with the object's index after every update. While
     * settling (state 3) a decaying wobble of up to 1/120 is added to the chosen symbol's position
     * and only values above 5/6 wrap, so at choice 0 it can go slightly negative (+0.0066 and
     * then -0.0060 for the first two updates at a 1/60 step). */
    /* 0x38 */ float field_0x38;
    /* Set while the switch can be hit (fn_8032ED90), cleared by fn_8032EEB8. */
    /* 0x3C */ bool field_0x3C;
    /* The reel's model data (resource 0x16, file 6, 4 or 8 by index). */
    /* 0x40 */ RpClump *field_0x40;
};
CHECK_OFFSETOF(SlotSwitch, field_0x18, 0x18);
CHECK_OFFSETOF(SlotSwitch, field_0x30, 0x30);
CHECK_OFFSETOF(SlotSwitch, field_0x38, 0x38);
CHECK_OFFSETOF(SlotSwitch, field_0x40, 0x40);
CHECK_SIZEOF(SlotSwitch, 0x44);

/* One of the five choices of a kind (placeholder name and enumerators; the meaning of each choice
 * is not known). Unk803142C0 picks a choice for each of its two kinds from the kind's bits (bit i
 * stands for choice i), and the kind's table in Game/fn_80313C10.cpp turns a choice into the
 * reaction stored in Unk803142C0's field_0x4.
 *
 * Matching workaround: the choices are an enum, as the original reloads one after testing it: in
 * fn_80314004 (USA (GUPE8P) 0x80314064) the choice tested against 4 and 2 is loaded again to be
 * copied, which MWCC does for an enum-typed field but not for an int one (with int the test's
 * value is reused and the function is one word shorter). Revisit when the original type is
 * known. */
enum UnkChoice_803142C0 {
    UNK_CHOICE_NONE = -1,
    UNK_CHOICE_0 = 0,
    UNK_CHOICE_1 = 1,
    UNK_CHOICE_2 = 2,
    UNK_CHOICE_3 = 3,
    UNK_CHOICE_4 = 4
};

/* The record at 0x08 of Unk803142C0 (placeholder name after its constructor): the choice given to
 * each of the three SlotSwitch objects and whether all three were the same. Unk803142C0's
 * fn_80314004 stores the choices; the boss's AI states test fn_80314190. */
class Unk803141C4 {
  public:
    Unk803141C4();

    /* Clears the flag and the choices (name inferred). The constructor and Unk803142C0's
     * fn_80313F80 both expand it. */
    void Reset() {
        field_0x0 = false;
        for (int i = 0; i < 3; i++) {
            field_0x4[i] = UNK_CHOICE_NONE;
        }
        field_0x10 = 1;
    }

    /* True when the flag is set, or when all three choices are set and equal; in that case the
     * flag is set (name inferred). Unk803142C0's fn_80314004 and fn_80313CC0 both expand the same
     * code, each ending in a test of the returned bool. */
    bool IsComplete() {
        if (field_0x0) {
            return true;
        }
        if (field_0x4[0] == field_0x4[1] && field_0x4[1] == field_0x4[2] &&
            field_0x4[0] != UNK_CHOICE_NONE) {
            field_0x0 = true;
            return true;
        }
        return false;
    }

    /* True when the three choices are all different (behaviour from its body). */
    bool fn_80314190() const;

    /* 0x00 */ bool field_0x0;
    /* The choice given to each SlotSwitch (UNK_CHOICE_NONE when none is). */
    /* 0x04 */ UnkChoice_803142C0 field_0x4[3];
    /* The kind (0 or 1) of the last choice stored; fn_802FADB4 receives it. */
    /* 0x10 */ int field_0x10;
};
CHECK_SIZEOF(Unk803141C4, 0x14);

/* The part at 0xEC: the boss's reaction sequence, with three SlotSwitch objects (behaviour
 * inferred). */
class Unk803142C0 {
  public:
    Unk803142C0(EggLastMech *mech);
    ~Unk803142C0();
    void fn_80313C10();
    void fn_80313C34();
    /* part is an object index, 0 to 2 (not checked). */
    void fn_80313C60(int part, float value);
    void fn_80313C8C();
    /* part is an object index, 0 to 2 (not checked). */
    void fn_80313C98(int part);
    /* Runs the sequence's state (field_0x20), then updates the three SlotSwitch objects. */
    void fn_80313CC0();
    /* The index of the first object whose bit in field_0x54 is set, or 0. */
    int fn_80313F48();
    void fn_80313F80();
    /* Stores choice arg2 (unless it is UNK_CHOICE_NONE) for kind arg1 and gives kind arg1's
     * choice to object arg0 (behaviour from its body). arg0 is 0 to 2 and arg1 is 0 or 1; neither
     * is checked. */
    void fn_80314004(int arg0, int arg1, UnkChoice_803142C0 arg2);
    /* Stores a random choice for each kind in field_0x64: one of its choices that is still unused,
     * or any of them when all were used (name inferred). */
    void ChooseSlots();

    /* Matching workaround: the two inline helpers below are inferred (names too). The boss's Flee
     * state reads field_0x8's fn_80314190 and field_0x54 through the boss's out-of-line accessor
     * GetField0xEC (USA (GUPE8P) 0x803114B4, 0x8031154C and 0x80311590). MWCC calls an accessor
     * out of line only where it is an argument or the object of an inline call that makes up the
     * whole condition; written as a plain member access, the accessor is expanded in place.
     * Revisit if the original helpers are found. */
    bool fn_80314190() const {
        return field_0x8.fn_80314190();
    }
    u32 GetField0x54() const {
        return field_0x54;
    }

    /* 0x00 */ EggLastMech *m_mech;
    /* fn_802FD384 picks a reaction for it when it is 0 or more. */
    /* 0x04 */ int field_0x4;
    /* 0x08 */ Unk803141C4 field_0x8;
    /* 0x1C */ float field_0x1C; /* counted down by the boss's frame time in state 3 */
    /* 0x20 */ int field_0x20;   /* the state: 0 to 4 */
    /* Owned: created by the constructor, deleted by the destructor in reverse order, and assumed
     * non-null on every update. The class has no copy operations of its own, so a copy would
     * share these pointers and delete them twice. */
    /* 0x24 */ SlotSwitch *field_0x24[3];
    /* From fn_8032D744, so it can hold null. fn_80313C60 and fn_80313C34 check it; fn_80313C10
     * and the reaction in state 3 of fn_80313CC0 use it unchecked. */
    /* 0x30 */ boost::shared_ptr<EggLastMechSlotDisp2D> field_0x30;
    /* 0x38 */ AudioLoopHandle field_0x38;
    /* Bit i is set while object i has no choice (7: none has one). */
    /* 0x54 */ u32 field_0x54;
    /* The choices (bits 0 to 4) not used yet (0x1F at first). */
    /* 0x58 */ u32 field_0x58;
    /* For each kind, the choices (bits 0 to 4) that it may still pick. The North American Xbox
     * release prints "m_uEnableMarkBit seems to be 0...", in Japanese, when no choice is left
     * (0x115350). */
    /* 0x5C */ u32 m_uEnableMarkBit[2];
    /* For each kind, the choice picked (UNK_CHOICE_2 at first). */
    /* 0x64 */ UnkChoice_803142C0 field_0x64[2];
};
CHECK_OFFSETOF(Unk803142C0, field_0x8, 0x8);
CHECK_OFFSETOF(Unk803142C0, field_0x1C, 0x1C);
CHECK_OFFSETOF(Unk803142C0, field_0x30, 0x30);
CHECK_OFFSETOF(Unk803142C0, field_0x38, 0x38);
CHECK_OFFSETOF(Unk803142C0, field_0x54, 0x54);
CHECK_OFFSETOF(Unk803142C0, field_0x64, 0x64);
CHECK_SIZEOF(Unk803142C0, 0x6C);

/* The part at 0xF0 (placeholder name after its constructor; Game/fn_8032D518.cpp): moves the boss
 * along a path. The boss's Pursuit and Flee states take their destination and their turn target
 * from it. */
class Unk8032D6FC {
  public:
    /* Sets up m_path for path number 1 (fn_8001C7B4, whose result is not checked). field_0x5C is
     * left unset until fn_8032D674 writes it (0 in builds without SHADOW_MATCHING). */
    Unk8032D6FC(EggLastMech *mech);
    ~Unk8032D6FC();
    /* When fn_80018150 (with the boss's position, the zero vector and a radius of 0) returns
     * false, returns before writing either vector (USA (GUPE8P) 0x8032D568). Otherwise moves arg0
     * along m_path (fn_8001C91C, direction field_0x5C) by the distance from the boss to the path's
     * current point (fn_80018634) plus the length of the boss's field_0x18 times fn_8019FFE0's
     * result, and, when arg1 is not null, sets arg1 to (0, 0, 1) when field_0x5C is 1, or to
     * (0, 0, -1) otherwise, rotated by the rotation fn_8001C91C gives (behaviour from its body,
     * meanings inferred). */
    void fn_8032D518(Vector3 *arg0, Vector3 *arg1);
    /* Passes m_path, the boss's position, direction, the address of field_0x5C and a radius of 0
     * to fn_80018150 (behaviour from its body; the boss's states ignore the result). Pursuit
     * passes the vector from the boss to the player and Flee its negation (name inferred). */
    void fn_8032D674(const Vector3 &direction);

    /* 0x00 */ EggLastMech *m_mech;
    /* 0x04 */ SonicteamUSA::System::PathCtrl m_path;
    /* The direction along m_path: fn_8032D518 passes it to fn_8001C91C, and fn_8032D674 lets
     * fn_80018150 write it (0 or 1), which happens only when the path is found and direction is not
     * the zero vector (USA (GUPE8P) 0x8001A6C0-0x8001A7A8). The constructor does not set it in the
     * original, so fn_8032D518 needs an earlier fn_8032D674 that wrote it: the boss's Flee and
     * Pursuit states call fn_8032D674 on entry, but with a zero vector (no player) the value stays
     * unset. fn_80311900 in the AI state file picks motion 15 when it is 1 and
     * motion 14 otherwise. */
    /* 0x5C */ int field_0x5C;
};
CHECK_OFFSETOF(Unk8032D6FC, m_path, 0x4);
CHECK_OFFSETOF(Unk8032D6FC, field_0x5C, 0x5C);
CHECK_SIZEOF(Unk8032D6FC, 0x60);

/* The boss's camera (Game/EggLastMechCamera.h). */
class EggLastMechCamera;

/* The boss's part at 0xF8 (placeholder name; fn_80334918.cpp) that tracks which cell of a 3 by 3
 * grid the player and the boss stand in. A cell is ten times its row (1 to 3, from z) plus its
 * column (1 to 3, from x), split at -200 and 200 (field names inferred). */
class Unk80334C78 {
  public:
    Unk80334C78(EggLastMech *mech);
    ~Unk80334C78();

    /* Updates both cells and the time spent in them. Stops at the first character that no longer
     * exists, after clearing its cell. */
    void fn_80334A70();
    /* Whether the boss's cell is a corner (11, 13, 31 or 33). */
    bool fn_8033496C();
    /* A distance between the player's cell and the boss's: 0 for the same cell, 2 when the player
     * is in the centre, 4 when the player is in the cell opposite the boss's, 3 when the boss is in
     * a corner and they share no row or column, and otherwise the sum of the row and column
     * differences. The cells must be valid (not -1). */
    int fn_803349A0();
    /* The player's cell (name inferred). The AI state file keeps an out-of-line copy (USA (GUPE8P)
     * 0x803102A8), which the BreakTime state calls. */
    int GetPlayerCell() const {
        return m_cell[0];
    }
    /* The boss's cell. Matching workaround: an inferred inline member (name inferred), of which no
     * copy is known. fn_8033496C, which reads only this cell, stays a call in fn_803349A0 (USA
     * (GUPE8P) 0x80334A14), which the compiler does only to a function that contains a call that
     * could be expanded as well. Revisit when a release with a copy turns up. */
    int GetBossCell() const {
        return m_cell[1];
    }
    /* Changes the cell of character index: keeps the old one and restarts the time spent in the new
     * one (inline function and name inferred).
     * Matching workaround: no release has a copy of this function. fn_80334A70 has these statements
     * in two places, and behind the second it computes the address of the time again (USA (GUPE8P)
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
CHECK_SIZEOF(Unk80334C78, 0x2C);

/* (0, 20, 0) in stage 40, otherwise lbl_805E07A0 (fn_80334918.cpp; meaning unknown). */
Vector3 fn_80334918();

/* The boss's effect and sound helper (placeholder name; Game/fn_80336AE4.cpp defines its
 * members). It keeps ten effect slots, which follow eight distinct model frames; the modes of
 * fn_80336DF4 and fn_80336D38 select the slots 0-3 (modes 0 and 4), 4, 5-6, 7-8 or 9 (behaviour
 * from their bodies; member names are placeholders). */
class Unk80336F48 {
  public:
    Unk80336F48(EggLastMech *mech);
    /* Stops every slot's effect. */
    ~Unk80336F48();
    /* Plays sound id at the boss's position (AudioManager::Play, with id cut to 16 bits there). */
    void fn_80336B58(int id);
    /* Starts sound id at the boss's position with this as its owner and returns its handle
     * (behaviour from its body: it passes them to PlayLoopFollowingByTable). */
    AudioLoopHandle fn_80336AE4(u16 id);
    /* Plays sound id once through the sound manager (behaviour from its body: AudioManager::Play,
     * with id cut to 16 bits there). It does not read this; it is a member here only because the
     * reaction code calls it with field_0xFC (inferred). */
    void fn_80336B1C(int id);
    /* Stops the effects of the slots that mode selects. mode must be 0 to 5 to do anything. */
    void fn_80336D38(int mode);
    /* Starts mode's effect in the slots that mode selects. mode must be 0 to 5 to do anything. */
    void fn_80336DF4(int mode);

  private:
    /* Starts mode's effect in slot at its model frame unless the slot already holds a live effect
     * with that id, stopping the old one first. slot must be 0 to 9 and mode 0 to 5. */
    void fn_80336C48(int slot, int mode);
    /* Stops the slot's effect when it is still alive and forgets it. slot must be 0 to 9. */
    void fn_80336B9C(int slot);

    /* 0x00 */ EggLastMech *m_mech;
    /* 0x04 */ boost::weak_ptr<Effect::System::EffectElement> m_effects[10];
};
CHECK_SIZEOF(Unk80336F48, 0x54);

/* The boss's countdown at 0x118 (placeholder name after the boss's accessor that returns it, USA
 * (GUPE8P) 0x803102B8): the time left and the time it was last set to. The boss's update subtracts
 * fn_8019FFE0's result from m_time every frame; the AI states set and test it through the inline
 * members, which every caller expands (names inferred from their bodies). EnemyBaseAI's floats at
 * 0x6C and 0x70 are set and read the same way; whether they are the same class is not known. */
class UnkTimer_803102B8 {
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
CHECK_SIZEOF(UnkTimer_803102B8, 0x8);

/* EggLastMech::EggLastMech (class name from RTTI, with EnemyCharInfo and
 * boost::enable_shared_from_this<EggLastMech::EggLastMech> as its bases): the character info and
 * logic of the boss that the gadget's task, EggLastMech::EggLastMechTask, creates. Method names are
 * placeholders unless marked "(name inferred)"; the behaviour descriptions are inferred from the
 * code. */
class EggLastMech : public EnemyCharInfo, public boost::enable_shared_from_this<EggLastMech> {
  public:
    EggLastMech(Task *task);
    virtual ~EggLastMech();

    /* Allocates the boss for task and returns the shared pointer that owns it (name inferred). */
    static boost::shared_ptr<EggLastMech> Create(Task *task);

    /* For id -2, calls fn_801FABE4 on the message manager (UnkManager_80109D64); -1 does nothing.
     * Any other id is passed to UnkManager_80109D64::EntryMessage plus 0x11E, 0x149 or 0x15D for
     * the stages 37, 39 and 40 (the word at 0x4 of lbl_8057D6A0's record at 0xA8; other stages pass
     * nothing), with Enable called before and Disable after while the messages are
     * disabled. It takes no object. That it is a static member of the boss is inferred, and so
     * is its place in this file: it is the first function after the stage message file
     * (Game/fn_802FA9C0.cpp), and nothing in the code places it on one side of that boundary. Its
     * callers outside this file are at USA (GUPE8P) 0x80311BD0, 0x80312090 and 0x8032EC7C. */
    static void fn_802FAB88(int id);

    /* Reads the position and rotation from the owner, installs the command handler, builds the
     * model wrapper, the probe, the Target, the state machine and the parts, and enters
     * the Start state (name inferred). */
    void Init(SetAdapter *owner);
    void Update(float dt);

    bool fn_802FAC7C();
    void fn_802FACE8(int arg);
    void fn_802FADB4(int kind, int index);
    Vector3 fn_802FB504();
    Matrix34 *fn_802FB5C0(unsigned int nodeId);
    Unk801A4430 *fn_802FB5F4();
    void fn_802FB618(int arg0);
    void fn_802FB644(int arg0);
    void fn_802FB670(EnemyMotionEventArg &event);
    void fn_802FB7BC(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802FB8DC(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802FBA24(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802FBA28(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802FBDE4();
    void fn_802FC574();
    void fn_802FCB10();
    void fn_802FCD20(CharCommand &command);
    bool fn_802FCE60();
    void fn_802FCEDC(int kind);
    void fn_802FCFBC();
    void fn_802FCFD0();
    void fn_802FCFE4(EggLastMechAIStateBase *state, std::intptr_t arg);
    void fn_802FD2F8();
    void fn_802FD384();

    /* Inline members whose out-of-line copies the original emits in this file (USA (GUPE8P)
     * 0x802FB1B8, 0x802FB430 and 0x802FCE30) and other files call: they call inline functions
     * (the weak_ptr copy and shared_from_this), so MWCC does not expand them. They return a copy of
     * m_player, a weak pointer to the boss and a shared pointer to the boss. */
    boost::weak_ptr<CharInfo> fn_802FB1B8() const {
        return m_player;
    }
    boost::weak_ptr<EggLastMech> fn_802FB430() {
        return shared_from_this();
    }
    boost::shared_ptr<EggLastMech> fn_802FCE30() {
        return shared_from_this();
    }

    /* Accessors whose out-of-line copies the AI state file keeps (USA (GUPE8P) 0x803102B8,
     * 0x803102B0 and 0x80311710; names inferred). MWCC calls them out of line where the result is
     * the object or an argument of an inline call that makes up a whole statement or condition,
     * and expands them everywhere else. */
    UnkTimer_803102B8 *GetTimer() {
        return &m_timer;
    }
    Unk80334C78 *GetField0xF8() {
        return field_0xF8;
    }
    Unk803142C0 *GetField0xEC() {
        return field_0xEC;
    }
    /* Matching workaround: accessors for the parts at 0xF0 and 0xF4, inferred from evaluation
     * order alone (names inferred): no region keeps an out-of-line copy of either. Pursuit::Enter,
     * Flee::Enter and Event::Execute load the part pointer before the call that computes the
     * argument and keep it across that call (USA (GUPE8P) 0x80311320, 0x80311738 and
     * 0x80311F78). MWCC does that for an inline accessor as the object of the call, and loads a
     * member read after the call. A named local holding the pointer gives the same code. Every
     * other read of the two parts in the states compiles the same through these accessors.
     * Revisit if a copy or another expansion turns up. */
    Unk8032D6FC *GetField0xF0() {
        return field_0xF0;
    }
    EggLastMechCamera *GetCamera() {
        return m_camera;
    }
    /* An accessor like the ones above. Matching workaround: an inferred inline member (name
     * inferred), of which no copy is known. fn_80312090, the function that plays an event's sound
     * and shows its message, uses it and stays a call in End::Enter and Event::Execute (USA
     * (GUPE8P) 0x80310164 and 0x80311DAC), which the compiler does only to a function that contains
     * a call that could be expanded as well. Revisit when a release with a copy turns up. */
    Unk80336F48 *GetField0xFC() {
        return field_0xFC;
    }

    /* 0xC4 */ UnkBitFlags_80014E04 field_0xC4;
    /* The model wrapper that fn_802CDB08 builds (name inferred). */
    /* 0xC8 */ boost::shared_ptr<EnemyRender> m_model;
    /* 0xD0 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* Created by fn_801E7128 with 0x800 and flag 1 (names inferred, as in the gadgets). */
    /* 0xD8 */ boost::shared_ptr<Target> m_target;
    /* The character info that fn_800A8B74 returns for lbl_805EE588 when the boss is built (name
     * inferred: fn_802FADB4 casts it to Player::PlayerBase). */
    /* 0xE0 */ boost::weak_ptr<CharInfo> m_player;
    /* 0xE8 */ UnkStateMachine_802FD008 *m_stateMachine;
    /* 0xEC */ Unk803142C0 *field_0xEC;
    /* 0xF0 */ Unk8032D6FC *field_0xF0;
    /* 0xF4 */ EggLastMechCamera *m_camera;
    /* 0xF8 */ Unk80334C78 *field_0xF8;
    /* 0xFC */ Unk80336F48 *field_0xFC;
    /* The task that created the boss (the constructor's argument); fn_80336888 creates its
     * object under it. */
    /* 0x100 */ Task *m_task;
    /* Set by the first update in which the health is below 150, which also passes 1 to
     * fn_802FAB88. */
    /* 0x104 */ bool field_0x104;
    /* Cleared on every update. */
    /* 0x105 */ bool field_0x105;
    /* Starts at 150; fn_802FB7BC subtracts the attack's damage and sets it to 0 when the
     * result is below 0; Update sets it to 0 when fn_802DFA00 returns true (name inferred). */
    /* 0x108 */ float m_health;
    /* 0x10C */ int field_0x10C;
    /* 0x110 */ UnkBitFlags_80014E04 field_0x110;
    /* Every update subtracts the time and sets it to 0 when the result is below 0;
     * fn_802FBA28 tests whether it is > 0. */
    /* 0x114 */ float field_0x114;
    /* Set and tested by the AI states (name inferred). Every update subtracts fn_8019FFE0's result
     * from its time (no lower limit). */
    /* 0x118 */ UnkTimer_803102B8 m_timer;
    /* The step of the AI states that have several (End, FeverBombFailed, FeverBomb, FeverMissile
     * and Event), reset to 0 when they are entered; Flee resets it too (name inferred). The
     * constructor does not initialise it. */
    /* 0x120 */ int m_phase;
    /* Set by the Flee state when Unk80334C78::fn_803349A0 gives at most 2, cleared by Pursuit and
     * by Flee as its time runs down. While it is set, Brake and Flee start other motions, and Flee
     * moves at 0.6 times the speed and turns toward its position minus the turn vector instead of
     * plus it (meaning unknown). The constructor does not initialise it. */
    /* 0x124 */ bool field_0x124;
};
CHECK_OFFSETOF(EggLastMech, m_timer, 0x118);
CHECK_OFFSETOF(EggLastMech, m_phase, 0x120);
CHECK_OFFSETOF(EggLastMech, field_0x124, 0x124);
CHECK_SIZEOF(EggLastMech, 0x128);

} // namespace EggLastMech

/* The parameters of fn_803577D4 (placeholder name). The generator's constructor (USA (GUPE8P)
 * 0x80357B24) copies them to its 0x28 and replaces a field_0xC that is not positive with
 * lbl_805F3CA8, the default ring count of ScatteringRing::Create, whose record
 * (ScatteringRing::UnkScatterRecord_800B7E40) has the same two members. It is another type: the
 * boss's FeverRing reaction calls this file's own copy of the compiler-generated constructor
 * (0x803125FC), not the record's (0x800B7E40), and then stores the position that
 * EggLastMech::fn_80334918 returns and 30. */
struct UnkParams_803577D4 {
    /* 0x0 */ Vector3 position;
    /* 0xC */ int field_0xC;
};
CHECK_SIZEOF(UnkParams_803577D4, 0x10);

extern "C" {
/* Creates an EggLastMechFeverRing::EggLastMechFeverRingGenerator task (class name from RTTI, USA
 * (GUPE8P) 0x80512B94) with params under the task that TaskManager::GetTaskRoot returns
 * for 11 (behaviour from its body; the return type is not known, and the caller ignores the
 * result). */
void fn_803577D4(const UnkParams_803577D4 *params);
}

#endif
