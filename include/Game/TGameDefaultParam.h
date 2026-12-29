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

/* One player's settings for the start of a stage (name inferred): PLAYER gives the position and the
 * rotation, STARTSPD the speed, and STARTDEMO whether a demo is played back. SavePoints::Reset
 * copies the position with Vector3::operator= and the rotation with three float loads and
 * stores. */
struct StartParam {
    /* 0x00 */ Vector3 position;
    /* 0x0C */ Angle3 rotation;
    /* 0x18 */ RwV3d speed;
    /* 0x24 */ bool startDemo;
};
CHECK_SIZEOF(StartParam, 0x28);

/* A stage's settings for one Mission::Type (name inferred). RANK_H, RANK_N and RANK_D give the
 * scores for the ranks A to D, for a boss the times in seconds, which ResultTask's ShowRank
 * compares the total with. GOALEVENTPOS_H, _N and _D give the place of the event at the goal, which
 * PjsEventCenter::Update copies. */
struct MissionParam {
    /* 0x00 */ s32 rankScores[4];
    /* 0x10 */ RwV3d goalEventPosition;
};
CHECK_SIZEOF(MissionParam, 0x1C);

/* The parameters of one stage: the values that a "[name]" section of the parameter files sets for
 * the stage of that name (StageInfo::name). The type's name is inferred; the first line of
 * nukkoro2.inf calls its contents stage parameters. */
struct StageParam {
    /* 0x00 */ StartParam starts[2];
    /* One for each Mission::Type. */
    /* 0x50 */ MissionParam missions[3];
    /* MIPMAPK: the file has ten times the value; Reset sets it to g_defaultMipmapK. */
    /* 0xA4 */ float mipmapK;
    /* GOALEVENTPOS_X: the place of the event at the goal in the hard mode. */
    /* 0xA8 */ RwV3d hardGoalEventPosition;
    /* START2P: the place of the events that present the two players of a battle. */
    /* 0xB4 */ RwV3d start2PPosition;
};
CHECK_SIZEOF(StageParam, 0xC0);

/* The handler of a parameter key (typedef name inferred). */
typedef boost::function1<void, TGameDefaultParam *const &> GameParamHandler;

/* The text of a parameter key and its handler (name inferred). */
struct GameParamKey {
    /* 0x0 */ const char *m_name;
    /* 0x4 */ CallbackSlot<void, TGameDefaultParam *const &> m_handler;
};
CHECK_SIZEOF(GameParamKey, 0x10);

/* TGameDefaultParam (class name from the boost::bind type name that its constructor's function
 * objects record): the reader of the game's parameter files.
 *
 * LoadFile reads the file line by line. A line that starts with '[' selects the record of the stage
 * of that name ("[ALL]" selects none); any other line that does not start with '#' and contains one
 * of the 27 key names calls that key's handler, which reads the text after the line's first ':'.
 * The handlers that set a stage record do nothing when no record is selected, and CHECKSIZE only
 * works when none is. Method names are inferred from the implementations and registered key
 * strings; each handler's comment in Game/TGameDefaultParam.cpp gives its key. The comments at the
 * start of nukkoro.inf, one of the two files on the disc, explain most keys, and the names of the
 * members follow them. The handlers' parameter is the object itself (the function objects pass it)
 * and is not read. */
class TGameDefaultParam : public Sonicteam::System::Singleton<TGameDefaultParam> {
  public:
    /* The keys in the order of their registration, with the names that the file uses. */
    enum Key {
        KEY_ROM,
        KEY_DEBUGWHO,
        KEY_PLAYER,
        KEY_PREDVDLIST,
        KEY_HEAPINFO,
        KEY_LOGFILE,
        KEY_LOGREPORT,
        KEY_STARTSPD,
        KEY_STARTDEMO,
        KEY_LANGUAGE,
        KEY_SPEECH,
        KEY_RANK_H,
        KEY_RANK_N,
        KEY_RANK_D,
        KEY_GOALEVENTPOS_H,
        KEY_GOALEVENTPOS_N,
        KEY_GOALEVENTPOS_D,
        KEY_GOALEVENTPOS_X,
        KEY_START2P,
        KEY_MISSIONCOUNT_H,
        KEY_MISSIONCOUNT_N,
        KEY_MISSIONCOUNT_D,
        KEY_CHECKSIZE,
        KEY_MIPMAPK,
        KEY_REGION,
        KEY_AREA,
        KEY_MISSIONCOUNT_HARD,
        KEY_COUNT
    };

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
        return strstr(m_line, ":");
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
    /* PREDVDLIST, HEAPINFO, LOGFILE and CHECKSIZE: use the file list that was prepared in advance,
     * show the heap information by default, write the log to the disc image and check the size of
     * what is loaded. A value of 0 or 1 sets them (bool inferred); nothing reads them. */
    /* 0x000C */ bool m_usePreDvdList;
    /* 0x000D */ bool m_showHeapInfo;
    /* 0x000E */ bool m_writeLogFile;
    /* 0x000F */ bool m_checkSize;
    /* 0x0010 */ StageParam m_stages[Stage::Count];
    /* The Stage::Id of the selected record, -1 for none. The original has an integer: the PS2
     * release (SLUS-21261) stores a word (0x2CA91C and 0x2CA9BC). */
    /* 0x2C50 */ s32 m_stage;
    /* 0x2C54 */ GameParamKey m_keys[KEY_COUNT];
    /* The current line of the file while LoadFile reads it. */
    /* 0x2E04 */ char *m_line;
};
/* The static object's .bss space is 0x2E0C bytes (it is followed by a 32-byte aligned object);
 * the declared members end at 0x2E08. */
CHECK_SIZEOF(TGameDefaultParam, 0x2E08);

#endif
