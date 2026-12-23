#ifndef GAME_UNKGLOBAL_8057D6A0_H
#define GAME_UNKGLOBAL_8057D6A0_H

#include "Game/UnkBuildSettings_800CBA58.h"
#include "Game/UnkCharacterId.h"
#include "Game/UnkMissionType.h"
#include "Game/fn_80305AD8.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The text languages, in the order of the suffixes in lbl_8051D528. The enumerators follow the
 * values of TGameDefaultParam's LANGUAGE key (type and enumerator names inferred). The original has
 * an enum here: Mission::Mission's fn_8016AF4C and ResultTask::Init keep the language in a variable
 * before they index the suffixes, and GC/2.7 leaves such a variable alone for an enum, while it
 * replaces an int by the value it was set from. */
enum UnkLanguage {
    LANGUAGE_JAPANESE,
    LANGUAGE_ENGLISH,
    LANGUAGE_FRENCH,
    LANGUAGE_SPANISH,
    LANGUAGE_GERMAN,
    LANGUAGE_ITALIAN
};

/* The rank of a stage's result, best first: the index of the first of the four thresholds that the
 * total reaches, or RANK_E for none, and the pattern of the "rank_alphabet" node (type and
 * enumerator names inferred). The original has an enum here: GoalAction's fn_80204D00 compares the
 * saved rank with the new one in registers that GC/2.7 gives an enum and not an int. */
enum UnkRank { RANK_A, RANK_B, RANK_C, RANK_D, RANK_E };

/* The two words at 0x58 of lbl_8057D6A0 (placeholder name): every call of fn_801DF6A0 (USA
 * (GUPE8P) 0x801DF65C, 0x801DF68C, 0x801E023C and 0x802B8218) passes their address as this.
 *
 * Matching workaround: the record is inferred from those calls and its size from the member at
 * 0x60; fn_801DF6A0 stores only to 0x4 of it, and the original type may be larger. Revisit when
 * the original type is identified. */
struct UnkLanguage_801DF6A0 {
    /* Stores voice in field_0x4. When noReload is false, it first stops the sounds and deletes the
     * stream tasks (AudioManager::StopAll and DestroyADXTask) and afterwards creates the tasks
     * again (CreateADXTask). The parameter names are inferred. */
    void fn_801DF6A0(s32 voice, bool noReload);

    /* The text language: TGameDefaultParam's LANGUAGE key and fn_801E0194 set it, and the file
     * names of texts take their suffix by it (name inferred from those uses). */
    /* 0x0 */ UnkLanguage language;
    /* IsndADX::CreateTask loads the voice archive only when this differs from the value it last
     * recorded (this word after a successful load; 6 initially, after a failed load and after
     * IsndADX::Initialize or IsndADX::Finalize). The SPEECH key of TGameDefaultParam sets it to 0
     * for JAPANESE and 1 for ENGLISH (meaning inferred). */
    /* 0x4 */ s32 field_0x4;
};
CHECK_SIZEOF(UnkLanguage_801DF6A0, 0x8);

/* The record that starts at 0xA8 of lbl_8057D6A0 (placeholder name): every caller of fn_802039C8
 * and fn_802039E8 passes the address of lbl_8057D6A0 plus 0xA8. Its size is not known: 0x24 only
 * covers the bytes up to 0x23 that fn_802039C8 and fn_802039E8 read. */
struct UnkRecord_802039C8 {
    /* The number of the stage, as in the names of its files ("stg0402").
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * The fog file loader's FormatPath, which reads only this number, stays a call in its own file
     * (USA (GUPE8P) 0x8016A2D8), which the compiler does with a short function only when it
     * contains a call that could be expanded as well. Four functions load the number before they
     * call Instance, as the compiler does with a getter's result: ResetCheckpoints (0x8016F518) and
     * the stage manager's fn_801773E4 (0x80177410), stageFinalize (0x80177E20) and stageInitialize
     * (0x80178278). Where it is loaded after that call, as at 0x800B7464 and 0x8017707C, the
     * functions read field_0x0 themselves. Revisit when a release with a copy turns up. */
    s32 GetStageId() const {
        return field_0x0;
    }

    /* The index of the stage's record, which fn_802038B4 stores.
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * The lookup of a stage's messages, fn_802FAAB8, switches on it and stays a call (USA (GUPE8P)
     * 0x802FAA68), which the compiler does only to a function that contains a call that could be
     * expanded as well. Its only caller is in the same file: in the North American Xbox release
     * (0x14D120) it takes its argument in eax, which only a static function does. The stage
     * manager's stageInitialize loads the index before it calls Instance (0x801781EC), as it does
     * with the number. Revisit when a release with a copy turns up. */
    s32 GetStageIndex() const {
        return field_0x4;
    }

    /* Whether play is stopped. PlayAction clears the flag, and ten other stage actions, such as the
     * pause, the goal and an event, set it (fn_80203970). While it is set, the players' input is
     * ignored, enemies, vehicles and attacks do nothing and the stage clock stands still.
     * Matching workaround: an inferred inline member (name inferred), of which no copy is known.
     * ThrowBombImpl's UpdateTimer, which tests the flag, stays a call in its own file (USA (GUPE8P)
     * 0x8020B37C), which the compiler does only to a short function that contains a call that could
     * be expanded as well. When it reads the flag itself, it is expanded in ThrowBombImpl's Update,
     * which then has 145 instructions, not 129. Revisit when a release with a copy turns up. */
    bool IsStopped() const {
        return field_0x20 != 0;
    }

    /* The stage's number (see GetStageId): Fan compares it with 501, BkWorm with 601 and
     * NpcEggMonitor's constructor with 402. */
    /* 0x00 */ s32 field_0x0;
    /* ThreatObjHolder compares it with 9 to pick its model table, FallBuildingHolder's initialize
     * hook with 12 and 5 to limit the building type, and GrindGadget's initialize hook with 13 to
     * pick its PTB file. */
    /* 0x04 */ s32 field_0x4;
    /* 0x08 */ u8 field_0x8;
    /* When the SET_CHARACTOR gadget places a character whose fn_80073708 returns false, it also
     * calls fn_80073838 on it if this byte is non-zero (meaning unknown). */
    /* 0x09 */ u8 field_0x9;
    /* When it is set, fn_80169BE4 also tests the distance to the second camera (camera unit 1).
     * While it is set, fn_801E3A28 also tests bit 0x400 of the second pad's word, and
     * fn_801E2F88 clears TPauseManager's field_0x3D. */
    /* 0x0A */ u8 field_0xA;
    /* fn_802038B4 copies bit 0x8 of the record's flags here (meaning unknown). */
    /* 0x0B */ u8 field_0xB;
    /* fn_802038B4 copies bit 0x20 of the record's flags here; while it is clear,
     * TGameInfomation creates its HUD child tasks (meaning unknown). */
    /* 0x0C */ u8 field_0xC;
    /* TPauseManager sets it when the pause opens and clears it when the pause ends (meaning
     * unknown). */
    /* 0x0D */ u8 field_0xD;
    /* 0x0E */ u8 field_0xE[0x10 - 0xE];
    /* High score / clear score compared against UnkPart_801E5684::field_0x14 (meaning inferred).
     * ResultTask stores the stage's total in it. */
    /* 0x10 */ s32 field_0x10;
    /* The rank of the stage's result, which ResultTask's ShowRank stores and GoalAction compares
     * with the saved one (name inferred). */
    /* 0x14 */ UnkRank rank;
    /* While it is non-zero, ActStageController's Update does not start the stage's song (meaning
     * unknown). */
    /* 0x18 */ u8 field_0x18;
    /* CityChaosEmerald and GoalRing (unless its colour is 7) set it to 1 in their collision
     * callbacks (meaning unknown). */
    /* 0x19 */ u8 field_0x19;
    /* 0x1A */ u8 field_0x1A[0x1C - 0x1A];
    /* The type of the mission that GoalAction found completed. The .CEN reader's Update takes its
     * goal position from the current record of TGameDefaultParam while field_0x9 is clear (name
     * inferred from those uses). */
    /* 0x1C */ UnkMissionType clearedMission;
    /* See IsStopped. While it is set, ElecSecurityCode's update returns true right after its model
     * update (the model's fn_80162FB0, called only when the model pointer is not null), skipping
     * its state, model matrix and part updates. WarpHole's ManagerTask sets it through fn_80203970
     * in its constructor and may clear it in its destructor. */
    /* 0x20 */ u8 field_0x20;
    /* bool (inferred): fn_802039C8 and fn_802039D8 return the bytes at 0x23 and 0x22 as their
     * bool results without reducing them to 0 or 1 first, which the compiler does for a u8. */
    /* 0x21 */ bool field_0x21; /* fn_802039E8 tests it */
    /* 0x22 */ bool field_0x22;
    /* 0x23 */ bool field_0x23; /* fn_802039C8 returns it and fn_802039E8 tests it */
};
CHECK_SIZEOF(UnkRecord_802039C8, 0x24);

/* The frame-time record that starts at 0xC of lbl_8057D6A0 (placeholder name): fn_801E1BD4
 * passes its address to fn_80203A10 once a frame, which writes the word at 0x0 and the floats
 * from 0xC to 0x20. Init sets it up when fn_800CBB10 sets up lbl_8057D6A0; maxFrameCount is the
 * last member that it writes, so the size is 0x2C. Offsets below are relative to the record; add
 * 0xC for the global's. */
struct UnkRecord_80203A10 {
    /* The names of the three inline members are inferred. fn_800CBB10 calls Init (USA (GUPE8P)
     * 0x800CBBD0), as GC/2.7 does when a function contains a call that could be expanded as well.
     * The PS2 release (SLUS-21261) has copies of the other two, ResetTimeScales at 0x400490 and
     * SetMaxFrameCount at 0x400480. */

    /* Sets the wait to one frame period with field_0x8 clear, the scales to 1.0f and the limit to
     * 3 frame periods. */
    void Init() {
        field_0x4 = 1;
        field_0x8 = 0;
        ResetTimeScales();
        SetMaxFrameCount(3);
    }
    void ResetTimeScales() {
        field_0x24 = 1.0f;
        field_0x10 = 1.0f;
        field_0x18 = 1.0f;
    }
    void SetMaxFrameCount(s32 count) {
        maxFrameCount = count;
    }

    /* The number of frame periods the last frame took, at least 1 (fn_80203A10). EffectTask::Update
     * clamps it to at most maxFrameCount and multiplies it by
     * 60.0f / static_cast<float>(field_0x50) (meaning otherwise unknown). */
    /* 0x00 */ s32 field_0x0;
    /* fn_801E1BD4 waits until this many frame periods have passed since the previous frame,
     * unless field_0x8 is set (meaning otherwise unknown). */
    /* 0x04 */ s32 field_0x4;
    /* 0x08 */ u8 field_0x8;
    /* 0x09 */ u8 field_0x9[0xC - 0x9];
    /* The frame time times field_0x10 (fn_80203A10). RollCircle divides the vector it passes to
     * an attacked object by it, and HeavyDog0510ModeCtrlUnit_GET_ATK's Update adds it to its
     * field_0x10 while BossVarParam::field_0x18 is non-zero (meaning unknown). */
    /* 0x0C */ float field_0xC;
    /* Default time-scale float returned by fn_8005E4B8 when the owner weak_ptr has expired
     * (behaviour from its body; meaning otherwise unknown). */
    /* 0x10 */ float field_0x10;
    /* The frame time times field_0x18 (fn_80203A10). AttackObject adds it to its timer in each
     * fn_80198D84, the Update functions of the boss tasks BossAfterCtrl, BossCharaColli,
     * BossCtrl, BossMotion, BossRender and BossTarget pass it to their objects' updates, and the
     * BatteryArmy vehicle scales the angle changes of an AccelerateInputCommand by 20 times it
     * (meaning unknown). */
    /* 0x14 */ float field_0x14;
    /* HeavyDog0410CtrlUnit_Dust gives its address to its effect as the source of the effect's
     * time scale (meaning otherwise unknown). */
    /* 0x18 */ float field_0x18;
    /* The frame time times field_0x10, like field_0xC (fn_80203A10). Coaster multiplies it by
     * 540 (meaning unknown). */
    /* 0x1C */ float field_0x1C;
    /* The frame time times field_0x18, like field_0x14 (fn_80203A10; no reader known). */
    /* 0x20 */ float field_0x20;
    /* Player::Effect's slow task stores the same value here as in field_0x18 (meaning
     * unknown). */
    /* 0x24 */ float field_0x24;
    /* The most frame periods that one frame may count for: GameSystem.cpp limits the frame time and
     * the frame count to it, EffectTask::Update the count (name inferred). 3, and 60 while a
     * TPjsEventActionManager exists. */
    /* 0x28 */ s32 maxFrameCount;
};
CHECK_SIZEOF(UnkRecord_80203A10, 0x2C);

/* Stores value in count elements (name inferred). Its copy for bytes (USA (GUPE8P) 0x800CBBFC)
 * stands in fn_800CBB10.cpp here, but in another file in the PS2 release (SLUS-21261, 0x31FFC0), so
 * it is a template or an inline function. None of its 16 callers expands it. GC/2.7 treats a
 * function template that is not inline like that: it creates the function only after the code that
 * calls it. */
template <class T> void Fill(T *values, T value, u32 count) {
    while (count != 0) {
        *values = value;
        values++;
        count--;
    }
}

/* Three display flags at 0x148 of lbl_8057D6A0 (placeholder name). Init clears them and the stage
 * sequences set all three through Fill, which writes count bytes from a u8 pointer, so they are one
 * byte array (meanings unknown):
 * - [0]: the draw callbacks of the in-game display's gauge tasks (the functions at 0x800BCFA4,
 *   0x800BD950 and 0x800BE468 in the USA release) draw only while it is non-zero.
 * - [1]: ResultTask::Update draws its project only while it is set.
 * - [2]: set by MissionManager when the active mission slot (or every mission slot) is a
 *   timer mission, and cleared otherwise. */
struct UnkDisplayFlags_800CBBA8 {
    /* Both clear all three (names inferred). fn_800CBB10 calls Init (USA (GUPE8P) 0x800CBBA8), so
     * Init contains a call that could be expanded as well. The PS2 release (SLUS-21261) has a copy
     * of that one, Clear, at 0x400470. */
    void Init() {
        Clear();
    }
    void Clear() {
        Fill<u8>(field_0x0, 0, sizeof(field_0x0));
    }

    /* 0x0 */ u8 field_0x0[3];
};
CHECK_SIZEOF(UnkDisplayFlags_800CBBA8, 0x3);

/* The record at 0x60 of lbl_8057D6A0 (placeholder name, after the function that fn_800CBB10
 * calls on it when it sets up lbl_8057D6A0). The next member that fn_800CBB10 sets up starts at
 * 0x78, which bounds the size. */
struct UnkRecord_8027DE0C {
    /* Signed (inferred): RenderDiv::Update compares field_0x0 with 0, 1 and 2 as signed words,
     * fn_80205E28 stores 1, 0 and 1 in field_0x0 and field_0x4[0..1], and RenderStatic::Update
     * and RenderDiv::Update store 0..4 in field_0xC, advance field_0x10 across 0..1 and index
     * field_0x4 by field_0x10 (meanings unknown). */
    /* 0x00 */ s32 field_0x0;
    /* 0x04 */ s32 field_0x4[2];
    /* 0x0C */ s32 field_0xC;
    /* 0x10 */ s32 field_0x10;
    /* 0x14 */ float field_0x14;
};
CHECK_SIZEOF(UnkRecord_8027DE0C, 0x18);

/* The colour at the start of lbl_8057D6A0 (placeholder name): TFogSet stores the blue, green and
 * red bytes of its RwRGBA fog colour here in this order (member names inferred from that use). */
struct UnkColor_8057D6A0 {
    /* 0x0 */ u8 blue;
    /* 0x1 */ u8 green;
    /* 0x2 */ u8 red;
    /* 0x3 */ u8 field_0x3;
};
CHECK_SIZEOF(UnkColor_8057D6A0, 0x4);

/* The 0x78-byte stage/score state record at 0xCC of lbl_8057D6A0 (placeholder name): Advertise
 * passes &lbl_8057D6A0.field_0xCC to fn_802062FC (which resets offsets 0x05..0x5F), and
 * fn_80206354 performs the same reset and gives the two players their first characters. */
struct UnkRecord_802062FC {
    /* The stage sequence mode (StageSequence::Manager::Mode), which the manager stores here.
     * folderPause's scene setup lets it queue the "SROpen" and "SRClose" motions of its "SRText"
     * scene only when this is MODE_STORY and bit 0x10 of the current record's
     * UnkRecord_80176C3C::field_0x8 is clear. */
    /* 0x00 */ s32 field_0x0;
    /* 0x04 */ u8 field_0x4;
    /* Saved and cleared by StageAction::GoalAction::GoalAction, set before events/exit, and
     * restored in ~GoalAction; also cleared by StageAction::ShowAction::ShowAction and set to 1
     * in ~ShowAction (meaning unknown). */
    /* 0x05 */ u8 field_0x5;
    /* 0x06 */ u8 field_0x6[0x08 - 0x06];
    /* Twenty flag inputs visited by StageAction::GoalAction::fn_80204D00 (indices 0..19) and
     * passed to UnkProgress_801E5040::field_0x74 (sixteen flag bits); bits 0..15 update the
     * stored u16, while indices 16..19 shift past bit 15 and narrow back to the same u16 value. */
    /* 0x08 */ s32 field_0x8[0x14];
    /* The music of the event that was just shown goes on into the stage: some events set it at
     * their end (TPjsEventActionManager::Update), and SetStageSE and EndStageSE of the sound
     * manager get it (name inferred). StageAction::PlayAction::PlayAction clears it, and so do
     * event 8203 at its start (TPjsEventActionManager::fn_80172BA8) and the two functions that
     * reset the record. */
    /* 0x58 */ bool keepBgm;
    /* The Researcher and ElecAccessPanel gadgets pass MISSION_NORMAL to fn_800740E4 when it is set,
     * otherwise MISSION_HERO; CityBombBig passes MISSION_NORMAL when it is set, otherwise
     * MISSION_DARK (meaning unknown). */
    /* 0x59 */ u8 field_0x59;
    /* When non-zero, fn_80176E84 places player 0 at (-100000, -100000, -100000) (meaning
     * unknown). */
    /* 0x5A */ u8 field_0x5A;
    /* 0x5B */ u8 field_0x5B;
    /* Stored from entry 0 of UnkManager_80079808 (+0x20) on stage goal when field_0x0 is MODE_STORY
     * and bit 0x10 of the current stage record's field_0x8 is set (meaning unknown). */
    /* 0x5C */ s32 field_0x5C;
    /* 2P match configuration/progress words initialized by StageSequence::Play2POnce and
     * Play2PThree (1 or 3 rounds in field_0x60, current round index in field_0x64, zeroed
     * counters in field_0x68 and field_0x6C). */
    /* 0x60 */ s32 field_0x60;
    /* 0x64 */ s32 field_0x64;
    /* 0x68 */ s32 field_0x68;
    /* 0x6C */ s32 field_0x6C;
    /* The characters of the two players in a 2-player stage (name inferred): TStageInitalizeTask
     * passes them to fn_800AD298 when bit 0x4 of the current stage record's field_0x8 is set and
     * takes CHARACTER_SHADOW for a value outside CHARACTER_SHADOW to CHARACTER_2P_CANNON_GREEN;
     * StageAction::Result2PAction indexes them by field_0x144. */
    /* 0x70 */ UnkCharacterId characters[2];
};
CHECK_SIZEOF(UnkRecord_802062FC, 0x78);

/* The frame and time counters at 0x88 of lbl_8057D6A0 (placeholder name, after the function that
 * updates them each frame). fn_8033709C clears the whole record when fn_800CBB10 sets up
 * lbl_8057D6A0, and fn_80336FF8 advances it once per frame (behaviour from their bodies; member
 * meanings inferred from those bodies and their users). */
struct UnkRecord_80336FF8 {
    /* Counts every frame. The BkSoldierAI NearAttack and Attack states store its bit 0 in
     * BkSoldierBase::field_0x348. */
    /* 0x00 */ u32 field_0x0;
    /* Counts the frames that run while the game is not paused. Copied to
     * UnkRecord_801E51E4::field_0x10 (offset 0x28 of UnkObject_800BB74C) on stage goal. */
    /* 0x04 */ u32 field_0x4;
    /* Counts the same frames as field_0x4; fn_80336FE4 clears it. */
    /* 0x08 */ u32 field_0x8;
    /* Seconds while field_0x20 of lbl_8057D6A0.field_0xA8 is clear; fn_80336FE4 clears it. The
     * ELEC_BAR gadget adds it to the times of its bars' cycles, and SpringPanel's colour cycle
     * follows its fractional part. */
    /* 0x0C */ float field_0xC;
    /* Seconds of every frame. ElecFan and Fan pass it to cos. */
    /* 0x10 */ float field_0x10;
    /* The value of field_0xC at which field_0x18 reaches zero; 0 or less means no limit. While it
     * is positive, TGiScoreDisplay's draw callback (when it runs: field_0x148 of lbl_8057D6A0 set
     * and, in one-player play, entry 0 present) colours its digits for the time in field_0x18,
     * updates their step state and pulse, and draws that time when field_0x14A is also set. */
    /* 0x14 */ float field_0x14;
    /* field_0x14 minus field_0xC, not below 0, or -1 while field_0x14 is not positive. Read as
     * the remaining mission time by TimerMission::fn_8016AA98. */
    /* 0x18 */ float field_0x18;
    /* The duration that fn_80336F98 restarts the limit with; fn_80336FB4 saves field_0x18 here. */
    /* 0x1C */ float field_0x1C;
};
CHECK_SIZEOF(UnkRecord_80336FF8, 0x20);

/* The 0x150-byte object at 0x8057D6A0 in .bss (placeholder name; the original name and type are
 * unknown). More than 400 functions across the game read it. */
struct UnkGlobal_8057D6A0 {
    /* Initialises nothing. Matching workaround: the constructor is inferred. The file of
     * lbl_8057D6A0 has a static initialiser that only returns (USA (GUPE8P) 0x800CBC18), which the
     * compiler writes for an object with a constructor. It may also be that of a member. Revisit
     * when a member's own constructor is found. */
    UnkGlobal_8057D6A0() {}

    /* 0x00 */ UnkColor_8057D6A0 field_0x0;
    /* 0x04 */ u8 field_0x4[0x8 - 0x4];
    /* fn_800CBB10 sets field_0x8, field_0x9 and field_0xA to 1 (meaning unknown). */
    /* 0x08 */ u8 field_0x8;
    /* 0x09 */ u8 field_0x9;
    /* fn_80049BC0 returns null at once when this is 0 (meaning unknown). */
    /* 0x0A */ u8 field_0xA;
    /* 0x0B */ u8 field_0xB;
    /* 0x0C */ UnkRecord_80203A10 field_0xC;
    /* 0x38 */ UnkBuildSettings_800CBA58 field_0x38;
    /* TPjsEventActionFade takes the width and the height of the rectangle it fills from these two
     * words (meaning unknown). */
    /* 0x44 */ s32 field_0x44;
    /* 0x48 */ s32 field_0x48;
    /* The current video mode's depth (fn_801E1EB8 and fn_801E2234 copy the mode's width and
     * height to field_0x44 and field_0x48). */
    /* 0x4C */ s32 field_0x4C;
    /* The current video mode's refresh rate, or, when the mode gives 0, 50 when fn_80305BE8
     * returns non-zero and 60 otherwise. EffectTask::Update divides 60.0f by this signed word. */
    /* 0x50 */ s32 field_0x50;
    /* Bits of the current video mode's flags: bit 0x1, whether bit 0x100 or 0x200 is set, and
     * bit 0x4. */
    /* 0x54 */ u8 field_0x54;
    /* 0x55 */ u8 field_0x55[0x56 - 0x55];
    /* 0x56 */ u8 field_0x56;
    /* 0x57 */ u8 field_0x57;
    /* 0x58 */ UnkLanguage_801DF6A0 field_0x58;
    /* 0x60 */ UnkRecord_8027DE0C field_0x60;
    /* fn_800CBB10 sets it up with fn_80305B34, which stores 1 when OSGetSoundMode returns 0
     * (OS_SOUND_MODE_MONO) and 0 otherwise. fn_80305B88 stores its argument here and calls
     * OSSetSoundMode with 0 when it is 1, otherwise with 1. The BGM tasks of Game/IsndADX.cpp
     * take -150 as their target volume when it is 1, otherwise -100. */
    /* 0x78 */ UnkSoundModeOption_80305B34 field_0x78;
    /* fn_80305AD8 initializes it and fn_80305AF0 sets enabled; UnkObject_800BB74C::fn_801E51E4
     * copies enabled to the byte at 0x24 of an object that it clears. */
    /* 0x7C */ UnkRumbleOption_80305AD8 field_0x7C;
    /* AdvReal::Logo::Phase's UnkSlot1 lets button set 0 on pad 4 skip the logo only while it is 0;
     * the logo's phaseImpl clears it when it is destroyed (meaning unknown). */
    /* 0x7F */ u8 field_0x7F;
    /* fn_800CBB10 sets it to 1 and field_0x81 to 0 (meaning unknown). */
    /* 0x80 */ u8 field_0x80;
    /* 0x81 */ u8 field_0x81;
    /* fn_801E1EB8 passes whether it is 0 to fn_8032BB78 and then sets it to 1 (meaning
     * unknown). */
    /* 0x82 */ u8 field_0x82;
    /* 0x83 */ u8 field_0x83[0x84 - 0x83];
    /* While it is set, the SAVEPOINT gadget's CanSave returns false and its PauseWatch task clears
     * the gadget's flags 0 and 1; fn_801E2EDC clears it (meaning unknown). */
    /* 0x84 */ u8 field_0x84;
    /* 0x85 */ u8 field_0x85[0x88 - 0x85];
    /* 0x88 */ UnkRecord_80336FF8 field_0x88;
    /* 0xA8 */ UnkRecord_802039C8 field_0xA8;
    /* 0xCC */ UnkRecord_802062FC field_0xCC;
    /* Set to -2 by StageSequence::Play2POnce and Play2PThree when starting a 2P stage. */
    /* 0x144 */ s32 field_0x144;
    /* 0x148 */ UnkDisplayFlags_800CBBA8 field_0x148;
    /* 0x14B */ u8 field_0x14B[0x150 - 0x14B];
};
CHECK_SIZEOF(UnkGlobal_8057D6A0, 0x150);

extern UnkGlobal_8057D6A0 lbl_8057D6A0;

/* The text language that the LANGUAGE key of the default parameters also stores at 0x58 of
 * lbl_8057D6A0 (placeholder name; defined in another file). */
extern s32 lbl_805EE180;

/* The language suffixes "_JP", "_EN", "_FR", "_SP", "_GE" and "_IT" (USA (GUPE8P) .data
 * 0x8051D528; name and defining file unknown), indexed by UnkLanguage. */
extern const char *lbl_8051D528[6];

/* fn_802039C8 returns the record's byte at 0x23 and fn_802039E8 whether its byte at 0x21 or 0x23
 * is nonzero (behaviour inferred from their bodies; constness inferred). */
extern "C" {
bool fn_802039C8(const UnkRecord_802039C8 *record);
bool fn_802039E8(const UnkRecord_802039C8 *record);
/* Returns the record's byte at 0x22 (behaviour from its body; bool and constness inferred:
 * EnemyCharInfo::fn_8019FFE0 tests only the low byte of the result). */
bool fn_802039D8(const UnkRecord_802039C8 *record);
/* Sets (set true) or clears the record's field_0x20 and returns true when that changed it
 * (behaviour inferred from its body). */
bool fn_80203970(UnkRecord_802039C8 *record, bool set);
/* Clears the record's three words and stores lbl_805F1C08 in its float (behaviour from its body;
 * the signature is inferred). fn_800CBB10 calls it on field_0x60. */
void fn_8027DE0C(UnkRecord_8027DE0C *record);
/* Store value in the record's byte at 0x23 (fn_802039C0) or 0x22 (fn_802039D0) (behaviour from
 * their bodies; the bool type is inferred: Game/PlayerEffect.cpp passes 0 and 1). */
void fn_802039C0(UnkRecord_802039C8 *record, bool value);
void fn_802039D0(UnkRecord_802039C8 *record, bool value);
/* Store value in the record's byte at 0x21 (behaviour from its body; the bool type is inferred
 * from its two callers, which pass 0 and 1). */
void fn_802039E0(UnkRecord_802039C8 *record, bool value);
/* Sets both words of the record to -1 and clears its field_0x20 (behaviour from its body). */
void fn_80203890(UnkRecord_802039C8 *record);
/* Stores number in field_0x0 and the index of the stage-table record whose number it is
 * (FindIndex, -1 when there is none) in field_0x4. When the table address of that index is
 * null, which it never is, it resets the record (fn_80203890) and returns false. Otherwise it
 * copies bits 0x1, 0x4, 0x8 and 0x20 of the table record's flags (field_0x8) to the bytes at 0x9
 * to 0xC, copies field_0x9 to field_0x8, clears the bytes at 0xD, 0x18, 0x19, 0x21 and 0x23 and
 * returns true (behaviour from its body; names and types inferred). Unchecked: for a number that
 * no record has, the index is -1 and the flags are read from the bytes before the table. */
bool fn_802038B4(UnkRecord_802039C8 *record, int number);
/* Stores count in the record's field_0x0, raised to at least 1, and the frame time times
 * field_0x10 in field_0xC and field_0x1C and times field_0x18 in field_0x14 and field_0x20
 * (behaviour from its body; fn_801E1BD4 passes the global's field_0xC, the number of frame
 * periods and the frame time in seconds). */
void fn_80203A10(UnkRecord_80203A10 *record, int count, float time);
/* Sets up lbl_8057D6A0 (GameSystem passes its address): sets the bytes at 0x8, 0x9, 0xA, 0x7F
 * and 0x80 to 1 and those at 0x81 and 0x82 to 0, and sets up its records with fn_800CBA58 and
 * the records' own functions (behaviour from its body). */
void fn_800CBB10(UnkGlobal_8057D6A0 *global);
/* Copies the ROM, REGION and AREA values of the default parameters (TGameDefaultParam) into
 * settings (behaviour from its body). */
void fn_800CBA58(UnkBuildSettings_800CBA58 *settings);
/* The clock record's operations (Game/fn_80336F98.cpp; behaviour from their bodies, names are
 * placeholders). Every caller passes &lbl_8057D6A0.field_0x88. */
/* Sets the limit to the current time plus field_0x1C and the remaining time to field_0x1C. */
void fn_80336F98(UnkRecord_80336FF8 *clock);
/* Saves the remaining time in field_0x1C. */
void fn_80336FB4(UnkRecord_80336FF8 *clock);
/* Stores duration as the limit, the remaining time and field_0x1C. */
void fn_80336FC0(UnkRecord_80336FF8 *clock, float duration);
/* Clears the limit, the remaining time and field_0x1C. */
void fn_80336FD0(UnkRecord_80336FF8 *clock);
/* Clears field_0x8 and field_0xC. */
void fn_80336FE4(UnkRecord_80336FF8 *clock);
/* Advances the record by one frame of lbl_8057D6A0's frame time; while paused (the caller passes
 * lbl_805EE1DC) field_0x4 and field_0x8 hold. */
void fn_80336FF8(UnkRecord_80336FF8 *clock, u8 paused);
/* Clears every member. */
void fn_8033709C(UnkRecord_80336FF8 *clock);
/* Waits for the frame and updates the frame-time record at field_0xC (defined in
 * Game/GameSystem.cpp). */
void fn_801E1BD4(void);
}

/* A float -7 in .sdata2 (USA (GUPE8P) 0x805F1C08; name and meaning unknown), defined in
 * Game/LandManager.cpp. fn_801E0258 and fn_8027DE0C, which are in different files, both read this
 * one object, so it is a variable with external linkage and not a literal. The const is measured:
 * declared without it, fn_8027DE0C loads the float after its three word stores, where the
 * original loads it before them (4 words differ). */
extern const float lbl_805F1C08;

#endif
