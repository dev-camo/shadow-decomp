#ifndef GAME_TGAMEDEFAULTPARAM_H
#define GAME_TGAMEDEFAULTPARAM_H

#include <cstring>
#include <dolphin/types.h>
#include "rw/rwcore.h"
#include "Game/Callback.h"
#include "Game/Singleton.h"
#include "Game/BuildSettings.h"
#include "Game/MissionType.h"
#include "Game/StageId.h"
#include "Game/Geometry.h"
#include "boost/function.hpp"
#include "layout_check.h"

class TGameDefaultParam;

/* One player's start settings (placeholder name, after the copy of the implicit constructor at USA
 * (GUPE8P) 0x801E1A68). PLAYER supplies the position and rotation. SavePoints::Reset copies the
 * position with Vector3::operator= and the rotation with three float loads and stores. The
 * remaining fields follow the STARTSPD and STARTDEMO keys. */
struct UnkStart_801E1A68 {
    /* 0x00 */ Vector3 position;
    /* 0x0C */ Angle3 rotation;
    /* 0x18 */ RwV3d speed;
    /* 0x24 */ bool startDemo;
};
CHECK_SIZEOF(UnkStart_801E1A68, 0x28);

/* One of the three 0x1C-byte elements at 0x50 of UnkRecord_801E1A24, one for each Mission::Type
 * (placeholder name). The RANK_H, RANK_N and RANK_D keys fill field_0x0, the scores that
 * ResultTask's ShowRank compares the total with, and the GOALEVENTPOS_H, _N and _D keys the
 * position, which PjsEventCenter::Update copies. */
struct UnkPoint_800CBAA4 {
    /* 0x00 */ s32 field_0x0[4];
    /* 0x10 */ RwV3d position;
};
CHECK_SIZEOF(UnkPoint_800CBAA4, 0x1C);

/* The parameters of one stage, a record of 0xC0 bytes at 0x10 of TGameDefaultParam (placeholder
 * name, after the function that its constructor fn_801E0910 passes to __construct_array for the
 * records): the values that a "[name]" section of the parameter file sets for the stage of that
 * name (StageInfo::name). PjsEventCenter::Update takes the current stage's record. */
struct UnkRecord_801E1A24 {
    /* 0x00 */ UnkStart_801E1A68 starts[2];
    /* PjsEventCenter::Update takes the element of the cleared mission or
     * Mission::Type::Normal's. */
    /* 0x50 */ UnkPoint_800CBAA4 field_0x50[3];
    /* MIPMAPK: a tenth of the value read; Reset sets it to g_defaultMipmapK. */
    /* 0xA4 */ float field_0xA4;
    /* GOALEVENTPOS_X */
    /* 0xA8 */ RwV3d field_0xA8;
    /* START2P */
    /* 0xB4 */ RwV3d field_0xB4;
};
CHECK_SIZEOF(UnkRecord_801E1A24, 0xC0);

/* The handler of a parameter key (typedef name inferred). */
typedef boost::function1<void, TGameDefaultParam *const &> GameParamHandler;

/* A parameter key and its handler (placeholder name, after its constructor). */
struct UnkKey_801E19AC {
    /* 0x0 */ const char *m_name;
    /* 0x4 */ CallbackSlot<void, TGameDefaultParam *const &> m_handler;
};
CHECK_SIZEOF(UnkKey_801E19AC, 0x10);

/* TGameDefaultParam (class name from the boost::bind type name that its constructor's function
 * objects record): the reader of the game's parameter files.
 *
 * LoadFile reads the file line by line. A line that starts with '[' selects the record of the stage
 * of that name ("[ALL]" selects none); any other line that does not start with '#' and contains one
 * of the 27 key names calls that key's handler, which reads the text after the line's first ':'.
 * The handlers that set a stage record do nothing when no record is selected, and CHECKSIZE only
 * works when none is. Method names are inferred from the implementations and registered key
 * strings; each handler's comment in Game/fn_801DED34.cpp gives its key. The handlers' parameter is
 * the object itself (the function objects pass it) and is not read. */
class TGameDefaultParam : public Sonicteam::System::Singleton<TGameDefaultParam> {
  public:
    TGameDefaultParam();
    ~TGameDefaultParam();

    bool LoadFile(const char *path);
    void Reset();
    void RegisterHandler(int index, const char *name, const GameParamHandler &function);
    char *ParseLine();
    /* Returns the first ':' of the current line, or null. Matching workaround: an inferred inline
     * member (name inferred). ReadInts stays a call in all 13 functions of its file that use it
     * (USA (GUPE8P) 0x801DEF74, for example), as the compiler leaves a function of this size only
     * if it contains a call that could be expanded as well. Revisit when a release with a
     * copy turns up. */
    const char *FindColon() const {
        return strstr(field_0x2E04, ":");
    }
    bool ReadInts(int *values, int count);
    const char *ParseInt(int *value, const char *text);

    void HandleRom(TGameDefaultParam *param);
    void HandleDebugWho(TGameDefaultParam *param);
    void HandlePlayer(TGameDefaultParam *param);
    void HandlePreDvdList(TGameDefaultParam *param);
    void HandleHeapInfo(TGameDefaultParam *param);
    void HandleLogFile(TGameDefaultParam *param);
    void HandleLogReport(TGameDefaultParam *param);
    void HandleStartSpd(TGameDefaultParam *param);
    void HandleStartDemo(TGameDefaultParam *param);
    void HandleLanguage(TGameDefaultParam *param);
    void HandleSpeech(TGameDefaultParam *param);
    void ReadRankScores(Mission::Type::Id missionType, int unused);
    void HandleRankH(TGameDefaultParam *param);
    void HandleRankN(TGameDefaultParam *param);
    void HandleRankD(TGameDefaultParam *param);
    void ReadGoalEventPos(Mission::Type::Id missionType, int unused);
    void HandleGoalEventPosH(TGameDefaultParam *param);
    void HandleGoalEventPosN(TGameDefaultParam *param);
    void HandleGoalEventPosD(TGameDefaultParam *param);
    void HandleGoalEventPosX(TGameDefaultParam *param);
    void HandleStart2P(TGameDefaultParam *param);
    void ReadMissionCount(Mission::Type::Id missionType, int key);
    void HandleMissionCountH(TGameDefaultParam *param);
    void HandleMissionCountN(TGameDefaultParam *param);
    void HandleMissionCountD(TGameDefaultParam *param);
    void HandleMissionCountHard(TGameDefaultParam *param);
    void HandleCheckSize(TGameDefaultParam *param);
    void HandleMipmapK(TGameDefaultParam *param);
    void HandleRegion(TGameDefaultParam *param);
    void HandleArea(TGameDefaultParam *param);

    /* ROM, REGION and AREA (member names from the keys). */
    /* 0x0000 */ RomKind m_rom;
    /* 0x0004 */ VideoRegion m_region;
    /* 0x0008 */ SalesArea m_area;
    /* PREDVDLIST, HEAPINFO, LOGFILE and CHECKSIZE: set by a value of 0 or 1 (bool inferred). */
    /* 0x000C */ bool field_0xC;
    /* 0x000D */ bool field_0xD;
    /* 0x000E */ bool field_0xE;
    /* 0x000F */ bool field_0xF;
    /* 0x0010 */ UnkRecord_801E1A24 field_0x10[Stage::Count];
    /* The Stage::Id of the selected record, -1 for none. The original has an integer: the PS2
     * release (SLUS-21261) stores a word (0x2CA91C and 0x2CA9BC). */
    /* 0x2C50 */ s32 field_0x2C50;
    /* 0x2C54 */ UnkKey_801E19AC field_0x2C54[27];
    /* The current line of the file while LoadFile reads it. */
    /* 0x2E04 */ char *field_0x2E04;
};
/* The static object's .bss space is 0x2E0C bytes (it is followed by a 32-byte aligned object);
 * the declared members end at 0x2E08. */
CHECK_SIZEOF(TGameDefaultParam, 0x2E08);

#endif
