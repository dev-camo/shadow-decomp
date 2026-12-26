#ifndef GAME_UNKOBJECT_800B74B4_H
#define GAME_UNKOBJECT_800B74B4_H

#include "Game/Singleton.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* One of the 0x3B records of 0x50 bytes in the stage table (UnkObject_800B74B4::s_records;
 * placeholder name, the original type is unknown). Field types
 * come from the table's initializers and callers; meanings beyond field_0x0, field_0x4 and the
 * documented flag/entry uses are not established. */
struct UnkRecord_80176C3C {
    /* 0x00 */ s32 field_0x0; /* the number FindRecord looks for */
    /* 0x04 */ const char *field_0x4;
    /* TGiPause loads the pause project "CsdFiles/pause/pauseBoss" when the record of
     * g_gameState.currentStage.stageId has bit 0x10 or bit 0x4 set; TStageInitalizeTask tests bit
     * 0x4 (2-player character selection) and bit 0x8 (the first player starts as Super Shadow:
     * ChangePlayerToSuper). */
    /* 0x08 */ u32 field_0x8;
    /* The stage's own steps, or null (names inferred): when the stage starts, when the player
     * continues, when the player starts over and when the stage ends. The functions of four stages
     * in the North American Xbox release say which step they are, in Japanese ("the initialisation
     * for stg0000 was done", 0x2366E0-0x236A40). */
    /* 0x0C */ bool (*m_initialize)();
    /* 0x10 */ bool (*m_resume)();
    /* 0x14 */ bool (*m_startOver)();
    /* 0x18 */ bool (*m_finish)();
    /* Three entries of three words, which the pause screen indexes by 0, 1 and 2 (the order of
     * its "dark", "normal" and "hero" nodes). folderPause sets the pattern of an entry's node to 0
     * when the entry's second word is -1 and the entry's icon scene has that node, and draws its
     * message only when the selected entry's second word is not -1. folderStoryRoute takes an
     * entry's first word as the index of a record in this table (meanings unknown; the
     * two-dimensional array is inferred). */
    /* 0x1C */ s32 field_0x1C[3][3];
    /* 0x40 */ s32 field_0x40;
    /* folderPause passes positive values to DrawMessage as the message ID. */
    /* 0x44 */ s32 field_0x44;
    /* 0x48 */ s32 field_0x48;
    /* 0x4C */ s32 field_0x4C;
};
CHECK_SIZEOF(UnkRecord_80176C3C, 0x50);

/* The stage callbacks that the records' four callback slots point to, besides those that
 * BASwitch.h, FrameEffectPool.h, fn_80254E90.h and fn_8031E960.h declare. The eight fn_8016A*
 * callbacks are defined in fn_8016A9E0.cpp, the twelve Circuit/eWorld/BossLast callbacks in
 * fn_80286D4C.cpp and the four EggBalloon callbacks in EggBalloonColi.cpp. Every callback returns
 * true, and the four callers (one per slot: USA (GUPE8P) 0x80177E04, 0x80178020 and the Continue
 * and Restart actions) discard the result, so the bool return type is inferred. */
extern "C" {
bool fn_8016A9E0(void);
bool fn_8016AA20(void);
bool fn_8016AA28(void);
bool fn_8016AA30(void);
bool fn_8016AA70(void);
bool fn_8016AA78(void);
bool fn_8016AA80(void);
bool fn_8016AA88(void);
}

/* Jungle stage callbacks, defined in Game/EggBalloonColi.cpp (names inferred, matching
 * BASwitch::OnStage*). */
namespace EggBalloon {
bool OnStageFinish();
bool OnStageStartOver();
bool OnStageResume();
bool OnStageInitialize();
} // namespace EggBalloon

/* Circuit, eWorld and BossLast stage callbacks, defined in Game/fn_80286D4C.cpp (names inferred
 * from the stage table and the step messages of the North American Xbox release at
 * 0x2367C0-0x236A40). */
bool OnBossLastStageFinish();
bool OnBossLastStageStartOver();
bool OnBossLastStageResume();
bool OnBossLastStageInitialize();
bool OnEWorldStageFinish();
bool OnEWorldStageStartOver();
bool OnEWorldStageResume();
bool OnEWorldStageInitialize();
bool OnCircuitStageFinish();
bool OnCircuitStageStartOver();
bool OnCircuitStageResume();
bool OnCircuitStageInitialize();

/* The class through which the stage table is read (placeholder name after its accessor, USA
 * (GUPE8P) 0x800B74B4; it has no RTTI). It is empty by inference: the accessor constructs nothing
 * and no function reads the object. The names of the methods are inferred from their bodies, which
 * are in Game/fn_80176BE4.cpp with the table. */
class UnkObject_800B74B4 : public Sonicteam::System::Singleton<UnkObject_800B74B4> {
  public:
    /* The record at index, which is not checked. Inferred inline function: its callers read the
     * index, call Instance and take the record's address without using the object, and several of
     * them then compare that address with null. */
    const UnkRecord_80176C3C *GetRecord(int index) {
        return &s_records[index];
    }
    /* The record whose field_0x0 is number, or null when there is none; -1 stands for
     * g_gameState.currentStage.stageId (0x80176C3C). */
    const UnkRecord_80176C3C *FindRecord(int number);
    /* The index (0 to 0x3A) of the record whose field_0x0 is number, or -1 when there is none
     * (0x80176C04). */
    int FindIndex(int number);
    /* field_0x1C[entry][1] of the record at index; neither is checked (0x80176BE4). */
    s32 GetMission(int index, int entry);

    /* The table, at 0x804C4A18 in the USA release (name inferred). */
    static const UnkRecord_80176C3C s_records[0x3B];
};
CHECK_SIZEOF(UnkObject_800B74B4, 0x1);

#endif
