#ifndef GAME_UNKOBJECT_800BB74C_H
#define GAME_UNKOBJECT_800BB74C_H

#include <dolphin/types.h>
#include "Game/Singleton.h"
#include "Game/BitSet.h"
#include "Game/UnkGameTime_801E45A4.h"
#include "Game/GameState.h"
#include "Game/StageEndMode.h"
#include "Game/StageId.h"
#include "layout_check.h"

/* One of the three 0x18-byte parts at 0x4 of a UnkRecord_801E5684 (placeholder name). The
 * compiler-generated constructor (0x801E56CC in USA (GUPE8P)) only constructs the time, and the
 * generated copy assignment (0x801E5540) copies the members one by one. folderStoryRoute draws a
 * route line in its lit colour when field_0x0 of the line's part is non-zero, and dims a stage
 * whose three parts all have it clear (meaning unknown). */
struct UnkPart_801E5684 {
    /* 0x00 */ u8 field_0x0;
    /* The best rank so far; UnkObject_800BB74C::fn_801E51E4 stores RANK_E in every part (name
     * inferred). */
    /* 0x04 */ StageRank rank;
    /* UnkObject_800BB74C::fn_801E51E4 sets it to 99 minutes, 59 seconds and 99 centiseconds. */
    /* 0x08 */ UnkGameTime_801E45A4 field_0x8;
    /* 0x14 */ s32 field_0x14;
};
CHECK_SIZEOF(UnkPart_801E5684, 0x18);

/* What the save data keeps of one stage, a record of 0x60 bytes of UnkObject_801E5614 (placeholder
 * name after the compiler-generated constructor at 0x801E5684, which constructs the three parts;
 * the original class is unknown). The generated copy assignment is at 0x801E54B8. */
struct UnkRecord_801E5684 {
    /* The number of words of field_0x4C that are not -1 (0x801E5700; the name is unknown). */
    int fn_801E5700() const;

    /* 0x00 */ s32 field_0x0;
    /* 0x04 */ UnkPart_801E5684 field_0x4[3];
    /* UnkObject_800BB74C::fn_801E51E4 sets the five words to -1 in every record, and the SECRETKEY
     * gadget's file copies its key list to and from the current stage's record. */
    /* 0x4C */ s32 field_0x4C[5];
};
CHECK_SIZEOF(UnkRecord_801E5684, 0x60);

/* The player's progress, which GoalAction::SaveResult updates at the goal of a stage: field_0x6C
 * and field_0x70 belong to the hard mode (StageSequence::PlayHard), the other members to the story
 * (StageSequence::PlayStory). Placeholder name after fn_801E5040, which looks up the row of the
 * story's stages in a table of 326; the meaning is inferred from these uses.
 *
 * That it is a record of its own is inferred from two facts. fn_801E5040, GoalAction::SaveResult,
 * StoryCheck::fn_801ABDB8 and the constructor of PlayStory's phase keep its address in a register
 * and use only these members through it; SaveResult reaches the members behind it from the save
 * object. And UnkObject_801E55E0's constructor calls UnkObject_801E5614's, so that one contains a
 * call that GC/2.7 could expand as well, here another record's generated constructor.
 *
 * The generated copy assignment, which is expanded in UnkObject_801E5614's (0x801E53C4), copies
 * field_0x0 alone, field_0x4 as one block and the other members one by one. */
struct UnkProgress_801E5040 {
    /* The index of the last used entry of field_0x4, the stage to be played next.
     * StageSequence::PlayStory sets it to 0 when a new story starts (the constructor of
     * Phase::Impl, USA (GUPE8P) 0x802D2144) and once the story has ended (StartSave, 0x802D1174);
     * GoalAction::SaveResult stores the stage at this index, adds 1 (0x80204D94) and stores the
     * next stage at the new index, with no upper bound check. The index must be at most 0x17:
     * folderStoryRoute indexes field_0x4 with 0 to it unchecked (0x800BB5E0 and 0x800BB8B4). */
    /* 0x00 */ s32 field_0x0;
    /* The stages on the way through the story: the ones that were played and, at index field_0x0,
     * the one to be played next, Stage::End behind the last one (behaviour from
     * GoalAction::SaveResult and StageSequence::PlayStory). folderStoryRoute marks the icons of
     * these stages. For each two of them in a row, where it leaves out those behind
     * Stage::DoomsCore, it colours the line node between the two 0xFFFFFFC0 when the scene has that
     * node. UnkObject_800BB74C::fn_801E51E4 stores Stage::City1 in the first entry of an object
     * that it clears. An enumeration in the original too: the PS2 release (SLUS-21261) copies each
     * entry as a byte (0x2D1B74). */
    /* 0x04 */ Stage::Id field_0x4[0x18];
    /* The lives of player 0 in story mode. GoalAction::SaveResult stores them here (0x80204E40) in
     * the branch where it also extends field_0x4: the stage sequence mode is MODE_STORY and the
     * stage is not one of the last story (StageInfo::FLAG_LAST_STORY). LifeCount::Reset reads
     * them. */
    /* 0x64 */ s32 field_0x64;
    /* How the last stage without a boss ended (name inferred), so EndMode::Dark, Normal or Hero:
     * GoalAction::SaveResult stores the action manager's end mode here in the same branch when
     * g_gameState.currentStage.isBoss is clear (0x80204DE0). GoalAction::InitGoal takes the mission
     * of a boss stage from it, and fn_801E5040 compares it for Stage::BossEggmanRobbo_0614. A
     * single byte in the PS2 release (0x2D1BA4). */
    /* 0x68 */ StageBase::EndMode::Id lastEndMode;
    /* GoalAction::SaveResult adds 1 to it when g_gameState.sequence.isHardMode is set (0x80204E60;
     * meaning unknown). */
    /* 0x6C */ s32 field_0x6C;
    /* The lives of player 0 in hard mode. GoalAction::SaveResult (0x80204E74) and TPauseManager's
     * fn_801E3120 (answer 2 of SaveMessageManager::PollMessage) and fn_801E333C (pause text entry
     * 2) store them here when g_gameState.sequence.isHardMode is set, and LifeCount::Reset reads
     * them. */
    /* 0x70 */ s32 field_0x70;
    /* 0x74 */ BitSet<u16> field_0x74;
};
CHECK_SIZEOF(UnkProgress_801E5040, 0x78);

/* The 0x1744-byte object at 0x30 of a UnkObject_801E55E0 (placeholder name after its generated
 * constructor at 0x801E5614 in USA (GUPE8P); the original class is unknown). The generated copy
 * assignment is at 0x801E53C4. */
struct UnkObject_801E5614 {
    /* 0x0000 */ UnkProgress_801E5040 progress; /* name inferred */
    /* 0x0078 */ UnkRecord_801E5684 field_0x78[Stage::Count];
    /* 0x1698 */ bool field_0x1698;
    /* 0x1699 */ u8 field_0x1699;
    /* 0x169C */ s32 field_0x169C;
    /* fn_801E515C returns whether the bit of its row number is set here (meaning unknown). */
    /* 0x16A0 */ BitArray<512> field_0x16A0;
    /* 0x16E0 */ BitSet<u16> field_0x16E0;
    /* One bit for each of the 55 numbers of the file name table: fn_801E4F70 sets the bit of a
     * BGM or movie file name, and fn_801E4FE0 returns a number's BGM file name only when its bit
     * is set. */
    /* 0x16E4 */ BitArray<512> field_0x16E4;
    /* 0x1724 */ BitArray<256> field_0x1724;
};
CHECK_SIZEOF(UnkObject_801E5614, 0x1744);

/* Two words that the copy assignment of UnkObject_801E55E0 copies as a pair (placeholder name;
 * meaning unknown). */
struct UnkPair_801E52F0 {
    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ s32 field_0x4;
};
CHECK_SIZEOF(UnkPair_801E52F0, 0x8);

/* The 0x18 bytes at 0x18 of UnkObject_801E55E0, which its copy assignment copies as one block
 * (placeholder name). UnkObject_800BB74C::fn_801E51E4 fills the first 0xD bytes of an object that
 * it clears from g_gameState: the two languages, the sound mode and whether the rumble is on. */
struct UnkRecord_801E51E4 {
    /* 0x00 */ Language language; /* name inferred */
    /* 0x04 */ s32 field_0x4;
    /* 0x08 */ s32 field_0x8;
    /* bool inferred: SaveCycle::Check::phaseImpl::ApplyLoadedOptions passes it to
     * OptionFlags::SetRumbleEnabled's bool parameter without normalising it (USA 0x80359C04). */
    /* 0x0C */ bool field_0xC;
    /* 0x0D */ u8 field_0xD[0x10 - 0xD];
    /* Updated from g_gameState.clock.playFrameCount on stage goal (offset 0x28 of
     * UnkObject_800BB74C). */
    /* 0x10 */ u32 field_0x10;
    /* 0x14 */ u8 field_0x14[0x18 - 0x14];
};
CHECK_SIZEOF(UnkRecord_801E51E4, 0x18);

/* One of the two 0x1F5C-byte halves of UnkObject_800BB74C (placeholder name after its generated
 * constructor at 0x801E55E0 in USA (GUPE8P); the original class is unknown). The generated
 * copy assignment is at 0x801E52F0. */
struct UnkObject_801E55E0 {
    /* 0x0000 */ UnkPair_801E52F0 field_0x0;
    /* 0x0008 */ UnkPair_801E52F0 field_0x8;
    /* 0x0010 */ UnkPair_801E52F0 field_0x10;
    /* 0x0018 */ UnkRecord_801E51E4 field_0x18;
    /* 0x0030 */ UnkObject_801E5614 field_0x30;
    /* The ID of the save: the time (psTimer, in milliseconds) at which TMemoryCardCtrl last created
     * or wrote the file. It refuses a file with another ID than the save in memory has
     * (RESULT_ID_MISMATCH). */
    /* 0x1774 */ u32 field_0x1774;
    /* Copied as one block by the copy assignment (contents unknown). */
    /* 0x1778 */ u8 field_0x1778[0x1F54 - 0x1778];
    /* 0x1F54 */ UnkPair_801E52F0 field_0x1F54;
};
CHECK_SIZEOF(UnkObject_801E55E0, 0x1F5C);

/* The save data (placeholder name after its accessor, USA (GUPE8P) 0x800BB74C; the class has no
 * RTTI). */
class UnkObject_800BB74C : public Sonicteam::System::Singleton<UnkObject_800BB74C> {
  public:
    /* Constructs both halves and calls fn_801E51E4 with a null source (0x801E559C in USA
     * (GUPE8P)). */
    UnkObject_800BB74C();

    /* Copies 0x1F5C bytes from source to field_0x0, or, when source is null, clears field_0x0, sets
     * the first stage of the progress to Stage::City1 and fills field_0x18 from g_gameState. In
     * both cases it then resets the parts' field_0x4 and time and the five key words of every
     * record of field_0x0, and copies field_0x0 to field_0x1F5C. The parameter type is inferred
     * from the size; the only known caller is the constructor. A non-null source must have 0x1F5C
     * readable bytes that do not overlap field_0x0 (the copy is a plain byte copy). */
    void fn_801E51E4(const UnkObject_801E55E0 *source);

    /* 0x0000 */ UnkObject_801E55E0 field_0x0;
    /* 0x1F5C */ UnkObject_801E55E0 field_0x1F5C;
};
CHECK_SIZEOF(UnkObject_800BB74C, 0x3EB8);

extern "C" {
/* For each of the 78 name and number pairs at USA 0x804D2470 whose name equals name, sets the bit
 * of the pair's number in field_0x0.field_0x30.field_0x16E4 of the object (the purpose and the void
 * return are inferred). The names in the table are BGM (.adx) and movie (.sfd) file names;
 * AudioManager::PlayBGM passes it the BGM file name it also gives IsndADX::BGM_Play. Requires a
 * live object and a NUL-terminated name (compared with strcmp). */
void fn_801E4F70(UnkObject_800BB74C *object, const char *name);
/* The BGM file name of number index, or null when index is 55 or more or fn_801E4F70 has not set
 * the number's bit. */
const char *fn_801E4FE0(UnkObject_800BB74C *object, u32 index);
/* The number of BGM file names (55). object is not read; each caller passes UnkObject_800BB74C, as
 * for fn_801E4F70 and fn_801E4FE0 (parameter inferred from the callers). */
int fn_801E5038(UnkObject_800BB74C *object);
/* The first of the 326 rows of the row table (USA 0x804D1690) whose seven entries all select, in
 * the seven tables of stages at USA 0x8053D9B0, a stage that is among those of the object's
 * progress (UnkProgress_801E5040::field_0x4); -1 when there is none. Stage::BossEggmanRobbo_0614
 * only counts for entry value 4 when lastEndMode is EndMode::Dark and for entry value 5 when it is
 * EndMode::Hero. Requires a live object whose progress.field_0x0 is at most 0x17, as for that
 * member. */
int fn_801E5040(UnkObject_800BB74C *object);
/* The stage at index in table number table of the seven tables of stages at USA 0x8053D9B0,
 * Stage::None behind the last stage of that table. Neither number is range checked: table must be 0
 * to 6 and index 0 to 9. */
Stage::Id fn_801E5140(int table, int index);
/* Copies the seven entries of row row of the row table to entries and returns whether the row's
 * bit is set in field_0x0.field_0x30.field_0x16A0; returns false without storing when row is not
 * in 0 to 325. For rows 0 to 325 it requires a live object and room for seven entries. */
bool fn_801E515C(UnkObject_800BB74C *object, s8 *entries, int row);
}

#endif
