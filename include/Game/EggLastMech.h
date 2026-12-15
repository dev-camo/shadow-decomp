#ifndef GAME_EGGLASTMECH_H
#define GAME_EGGLASTMECH_H

#include "Game/CharaColliAttack.h"
#include "Game/EnemyCharInfo.h"
#include "Game/Task.h"
#include "Game/EnemyMotionEventArg.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
#include "boost/enable_shared_from_this.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharCommand;
class Target;
class Unk801A4430;
class Unk802CD448;
class Unk80336A58;
class UnkGadgetOwner_800C9CD0;
struct Unk801A35ACParameters;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

namespace EggLastMech {

class EggLastMech;

/* The resource key under which the gadget's load hook registers EggLastMechData.one; the boss
 * builds its model wrapper and its probe from resources under it (name inferred). */
static const int kResourceKey = 0x16;
/* The model frame whose position the boss's Target follows. fn_802FACE8's effect starts there, and
 * an attack callback whose part (param.field_0x14) has this frame id hurts the boss (name
 * inferred). */
static const int kTargetFrame = 0x36;

/* EggLastMech::EggLastMechAIStateBase (class name from RTTI): the base of the boss's AI states
 * (EggLastMech::AIState::*, defined in another file). Its vtable (0x8055BBC0, USA (GUPE8P)) has the
 * destructor and four null slots, which the states fill. Only those slots are declared here; their
 * names are inferred from the state changes and the update (UnkStateMachine_802FD008). */
class EggLastMechAIStateBase {
  public:
    virtual ~EggLastMechAIStateBase();
    /* Called with the boss and the state change's argument when the state is entered. The boss
     * passes numbers (0, 1 or a bit index of field_0x110), except that fn_802FCEDC passes
     * fn_80311060's state a reaction state's pointer converted to int. */
    virtual void Enter(EggLastMech *mech, int arg) = 0;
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

    /* When m_lock is 0 or m_updating is set, and there is a current state: makes the current state
     * the previous one, calls its Exit, makes state current and calls its Enter with arg.
     * Otherwise nothing changes and the request is dropped (behaviour from its body). */
    void fn_802FD008(EggLastMechAIStateBase *state, int arg);

    /* 0x00 */ EggLastMech *m_mech;
    /* 0x04 */ EggLastMechAIStateBase *m_current;
    /* 0x08 */ EggLastMechAIStateBase *m_previous;
    /* fn_802FCFD0 counts it up and fn_802FCFBC down; while it is not 0, fn_802FD008 changes the
     * state only during the current state's Execute (m_updating set). */
    /* 0x0C */ int m_lock;
    /* 0x10 */ bool m_updating;
};
CHECK_SIZEOF(UnkStateMachine_802FD008, 0x14);

/* The five parts the boss owns (placeholder names after their constructors; the original classes
 * are not known). Each is constructed with the boss and deleted by the destructor; the sizes are
 * the ones Init allocates. Only the members that this file uses are declared; the rest of each
 * layout is not recovered. */

/* The object that Unk803142C0 holds in a shared pointer (placeholder name after its constructor;
 * fn_8032D744 allocates it with 4 bytes). Its members, defined with it from USA (GUPE8P)
 * 0x8032D518 on, forward to the object that its one pointer refers to. Placed in the boss's
 * namespace like the other parts (assumed). */
class Unk8032DB1C {
  public:
    void fn_8032D9D8();
    void fn_8032D9E8();
    void fn_8032DA18(int part, float value);
    void fn_8032DA3C(int choice, int kind);

    /* 0x00 */ void *field_0x0;
};
CHECK_SIZEOF(Unk8032DB1C, 0x4);

/* Returns a new Unk8032DB1C in a shared pointer (behaviour from its body). When the allocation
 * fails it skips the constructor and returns a shared pointer holding null (USA (GUPE8P)
 * 0x8032D764). */
boost::shared_ptr<Unk8032DB1C> fn_8032D744();

/* One of the three 0x44-byte objects that Unk803142C0 creates with the boss and its index
 * (placeholder name after its constructor; namespace assumed as for Unk8032DB1C). */
class Unk8032F704 {
  public:
    Unk8032F704(EggLastMech *mech, int index);
    ~Unk8032F704();
    void fn_8032ED90();
    void fn_8032EEB8(int choice);
    void fn_8032EFE4();

    /* 0x00 */ u8 field_0x0[0x38];
    /* Passed to Unk8032DB1C's fn_8032DA18 with the object's index after every update. */
    /* 0x38 */ float field_0x38;
    /* 0x3C */ u8 field_0x3C[0x44 - 0x3C];
};
CHECK_OFFSETOF(Unk8032F704, field_0x38, 0x38);
CHECK_SIZEOF(Unk8032F704, 0x44);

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
 * each of the three Unk8032F704 objects and whether all three were the same. Unk803142C0's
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
    /* The choice given to each Unk8032F704 (UNK_CHOICE_NONE when none is). */
    /* 0x04 */ UnkChoice_803142C0 field_0x4[3];
    /* The kind (0 or 1) of the last choice stored; fn_802FADB4 receives it. */
    /* 0x10 */ int field_0x10;
};
CHECK_SIZEOF(Unk803141C4, 0x14);

/* The part at 0xEC: the boss's reaction sequence, with three Unk8032F704 objects (behaviour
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
    /* Runs the sequence's state (field_0x20), then updates the three Unk8032F704 objects. */
    void fn_80313CC0();
    /* The index of the first object whose bit in field_0x54 is set, or 0. */
    int fn_80313F48();
    void fn_80313F80();
    /* Stores choice arg2 (unless it is UNK_CHOICE_NONE) for kind arg1 and gives kind arg1's
     * choice to object arg0 (behaviour from its body). arg0 is 0 to 2 and arg1 is 0 or 1; neither
     * is checked. */
    void fn_80314004(int arg0, int arg1, UnkChoice_803142C0 arg2);

    /* 0x00 */ EggLastMech *m_mech;
    /* fn_802FD384 picks a reaction for it when it is 0 or more. */
    /* 0x04 */ int field_0x4;
    /* 0x08 */ Unk803141C4 field_0x8;
    /* 0x1C */ float field_0x1C; /* counted down by the boss's frame time in state 3 */
    /* 0x20 */ int field_0x20;   /* the state: 0 to 4 */
    /* Owned: created by the constructor, deleted by the destructor in reverse order, and assumed
     * non-null on every update. The class has no copy operations of its own, so a copy would
     * share these pointers and delete them twice. */
    /* 0x24 */ Unk8032F704 *field_0x24[3];
    /* From fn_8032D744, so it can hold null. fn_80313C60 and fn_80313C34 check it; fn_80313C10
     * and the reaction in state 3 of fn_80313CC0 use it unchecked. */
    /* 0x30 */ boost::shared_ptr<Unk8032DB1C> field_0x30;
    /* 0x38 */ UnkSoundHandle_801D3DC8 field_0x38;
    /* Bit i is set while object i has no choice (7: none has one). */
    /* 0x54 */ u32 field_0x54;
    /* The choices (bits 0 to 4) not used yet (0x1F at first). */
    /* 0x58 */ u32 field_0x58;
    /* For each kind, the choices (bits 0 to 4) that it may still pick. */
    /* 0x5C */ u32 field_0x5C[2];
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

class Unk8032D6FC {
  public:
    Unk8032D6FC(EggLastMech *mech);
    ~Unk8032D6FC();

    /* 0x00 */ u8 field_0x0[0x60];
};
CHECK_SIZEOF(Unk8032D6FC, 0x60);

class Unk80313648 {
  public:
    Unk80313648(EggLastMech *mech);
    ~Unk80313648();

    /* 0x00 */ u8 field_0x0[0x60];
};
CHECK_SIZEOF(Unk80313648, 0x60);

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
Fn8040Vector3 fn_80334918();

class Unk80336F48 {
  public:
    Unk80336F48(EggLastMech *mech);
    ~Unk80336F48();
    void fn_80336B58(int id);
    /* Starts sound id for the object at 0x00 and returns its handle (behaviour from its body: it
     * passes them to fn_801D3C38). */
    UnkSoundHandle_801D3DC8 fn_80336AE4(int id);
    /* Plays sound id once through the sound manager (behaviour from its body: fn_801D560C, with id
     * cut to 16 bits there). It does not read this; it is a member here only because the reaction
     * code calls it with field_0xFC (inferred). */
    void fn_80336B1C(int id);
    void fn_80336D38();
    void fn_80336DF4(int arg0);

    /* 0x00 */ u8 field_0x0[0x54];
};
CHECK_SIZEOF(Unk80336F48, 0x54);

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

    /* For id -2, calls fn_801FABE4 on the message manager (fn_80109D64); -1 does nothing. Any
     * other id is passed to fn_801FAF00 plus 0x11E, 0x149 or 0x15D for the stages 37, 39 and
     * 40 (the word at 0x4 of lbl_8057D6A0's record at 0xA8; other stages pass nothing), with
     * fn_801FAAA4 called before and fn_801FAAB4 after when the manager's word at 0x24 is set.
     * It takes no object. That it is a static member of the boss is inferred, and so is its place
     * in this file: it is the first function after the stage message file (Game/fn_802FA9C0.cpp),
     * and nothing in the code places it on one side of that boundary. Its callers outside this
     * file are at USA (GUPE8P) 0x80311BD0, 0x80312090 and 0x8032EC7C. */
    static void fn_802FAB88(int id);

    /* Reads the position and rotation from the owner, installs the command handler, builds the
     * model wrapper, the probe, the Target, the state machine and the parts, and enters
     * fn_80311C5C's state (name inferred). */
    void Init(UnkGadgetOwner_800C9CD0 *owner);
    void Update(float dt);

    bool fn_802FAC7C();
    void fn_802FACE8(int arg);
    void fn_802FADB4(int kind, int index);
    Fn8040Vector3 fn_802FB504();
    Fn8040Matrix34 *fn_802FB5C0(unsigned int nodeId);
    Unk801A4430 *fn_802FB5F4();
    void fn_802FB618();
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
    void fn_802FCFE4(EggLastMechAIStateBase *state, int arg);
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

    /* 0xC4 */ UnkBitFlags_80014E04 field_0xC4;
    /* The model wrapper that fn_802CDB08 builds (name inferred). */
    /* 0xC8 */ boost::shared_ptr<Unk802CD448> m_model;
    /* 0xD0 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* Created by fn_801E7128 with 0x800 and flag 1 (names inferred, as in the gadgets). */
    /* 0xD8 */ boost::shared_ptr<Target> m_target;
    /* The character info that fn_800A8B74 returns for lbl_805EE588 when the boss is built (name
     * inferred: fn_802FADB4 casts it to Player::PlayerBase). */
    /* 0xE0 */ boost::weak_ptr<CharInfo> m_player;
    /* 0xE8 */ UnkStateMachine_802FD008 *m_stateMachine;
    /* 0xEC */ Unk803142C0 *field_0xEC;
    /* 0xF0 */ Unk8032D6FC *field_0xF0;
    /* 0xF4 */ Unk80313648 *field_0xF4;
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
    /* Starts at 150; fn_802FB7BC subtracts the attack's field_0x50 and sets it to 0 when the
     * result is below 0; Update sets it to 0 when fn_802DFA00 returns true (name inferred). */
    /* 0x108 */ float m_health;
    /* 0x10C */ int field_0x10C;
    /* 0x110 */ UnkBitFlags_80014E04 field_0x110;
    /* Every update subtracts the time and sets it to 0 when the result is below 0;
     * fn_802FBA28 tests whether it is > 0. */
    /* 0x114 */ float field_0x114;
    /* Every update subtracts fn_8019FFE0's result from it (no lower limit). */
    /* 0x118 */ float field_0x118;
    /* 0x11C */ float field_0x11C;
    /* Not touched by this file; the constructor does not initialise it. */
    /* 0x120 */ u8 field_0x120[0x128 - 0x120];
};
CHECK_SIZEOF(EggLastMech, 0x128);

} // namespace EggLastMech

extern "C" {
/* Called by the boss but defined in files that have no header yet (placeholder names; the
 * descriptions come from their bodies, the parameter and return types are inferred).
 * fn_8019A890 returns the resource that UnkResourceManager_800122D4::GetData gives for key and
 * index, or null, after storing 0x202 in the word at 0x8 of each of its 0x10-byte entries up to
 * the one whose word at 0x4 is 0; the boss passes it to fn_800C7F7C as the probe's collision data.
 * fn_80356400 is passed a position, a direction and a size. */
void *fn_8019A890(int key, int index);
void fn_80356400(const Fn8040Vector3 &position, const Fn8040Vector3 &direction, float size);
/* Allocates a 0x40-byte object (constructor fn_80336A58) under parent with the parameters and the
 * four floats and returns it, null when the allocation fails (behaviour from its body). The boss
 * passes the parameters of its model's part 0 and (1, 0, 0, 1) when an attack hurts it. */
Unk80336A58 *fn_80336888(Task *parent, const Unk801A35ACParameters *parameters, float arg2,
                         float arg3, float arg4, float arg5);

/* Return AI states; defined in the AI state file (placeholder names, return types inferred from
 * the boss's use). */
EggLastMech::EggLastMechAIStateBase *fn_8031017C(void);
EggLastMech::EggLastMechAIStateBase *fn_80310314(void);
EggLastMech::EggLastMechAIStateBase *fn_803104C0(void);
EggLastMech::EggLastMechAIStateBase *fn_8031062C(void);
EggLastMech::EggLastMechAIStateBase *fn_803107FC(void);
EggLastMech::EggLastMechAIStateBase *fn_80310C9C(void);
EggLastMech::EggLastMechAIStateBase *fn_80310EA0(void);
EggLastMech::EggLastMechAIStateBase *fn_80311060(void);
EggLastMech::EggLastMechAIStateBase *fn_80311AE4(void);
EggLastMech::EggLastMechAIStateBase *fn_80311C5C(void);
EggLastMech::EggLastMechAIStateBase *fn_80312274(void);
EggLastMech::EggLastMechAIStateBase *fn_803123E8(void);
EggLastMech::EggLastMechAIStateBase *fn_803124BC(void);
}

#endif
