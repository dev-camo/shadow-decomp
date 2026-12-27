/* Game/ActStageController.cpp (file name inferred from its class, whose type name is
 * AudioController::ActStageController): the task that starts the stage's song, and the functions
 * that create it and set its flags. Names marked "(name inferred)" are not original. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/ActStageController.h"
#include "Game/Task.h"
#include "Game/BitSet.h"
#include "Game/FileManager.h"
#include "Game/GameState.h"
#include "Game/StageInfoTable.h"
#include "Game/AudioManager.h"
#include "Game/StageManager.h"
#include "layout_check.h"
#include <cstdio>
#include <cstring>

namespace AudioController {

/* Has no members of its own: the song's file name and the flags are file statics, which the
 * functions after it (declared in Game/ActStageController.h) also use. */
class ActStageController : public Task {
  public:
    ActStageController(Task *parent, int stageNumber);
    virtual ~ActStageController();
    virtual void Update(float dt);

    static const char *s_name;
};
CHECK_SIZEOF(ActStageController, 0x28);

} // namespace AudioController

using AudioController::ActStageController;

/* A song file for a record of the stage table (type and member names inferred). */
struct StageSong {
    /* 0x0 */ int recordIndex; /* the index FindIndex returns */
    /* 0x4 */ const char *file;
};
CHECK_SIZEOF(StageSong, 0x8);

/* The songs that replace "sng_stg%04d.adx" for the stages whose record index is listed, ended by a
 * record index of -1 (name inferred). */
static StageSong s_stageSongs[] = {
    {0x20, "sng_stg0210.adx"},
    {0x1F, "sng_stg0310.adx"},
    {0x22, "sng_stg0310.adx"},
    {0x29, "sng_stg0610.adx"},
    {0x2A, "sng_stg0610.adx"},
    {0x26, "sng_stg0611.adx"},
    {0x2B, "sng_stg0611.adx"},
    {0x27, "sng_stg0612.adx"},
    {0x28, "sng_stg0612.adx"},
    {0x2D, "sng_stg0800.adx"},
    {0x2E, "sng_stg0800.adx"},
    {0x2F, "sng_stg0800.adx"},
    {-1, ""},
};

const char *ActStageController::s_name = "ActStageController";

/* The number of the stage the controller was created for (name inferred). */
static int s_stageNumber;
/* Set once Update has started the song (name inferred). */
static bool s_songStarted;
/* Bit 0 is set by fn_801D3950 and cleared when Update starts the song (Update tests it only to pick
 * between two identical calls); bit 1, set by fn_801D3928, keeps Update from starting the song. The
 * constructor and the destructor clear both (placeholder name). */
static BitSet32 s_flags;
/* The song's file name; "" before the first construction, when the file check failed, and after
 * destruction (name inferred). */
static char s_songFile[0x40];

/* Picks the stage's song: the file s_stageSongs gives for the index of the stage's record (an index
 * of -1, no record, matches no entry), otherwise "sng_stg%04d.adx" with the stage number. The name
 * is then set to "" when the file manager's m_exists returns false for it. */
ActStageController::ActStageController(Task *parent, int stageNumber) : Task(parent) {
    m_name = s_name;
    s_stageNumber = stageNumber;
    s_songStarted = false;
    s_flags.Clear();

    int recordIndex = StageInfoTable::Instance()->FindIndex(s_stageNumber);
    const char *file = 0;
    for (int i = 0; s_stageSongs[i].recordIndex != -1; i++) {
        if (recordIndex == s_stageSongs[i].recordIndex) {
            file = s_stageSongs[i].file;
            break;
        }
    }
    if (file != 0) {
        strcpy(s_songFile, file);
    } else {
        sprintf(s_songFile, "sng_stg%04d.adx", s_stageNumber);
    }

    FileManager *manager = FileManager::Instance();
    if (!manager->m_exists(s_songFile)) {
        strcpy(s_songFile, "");
    }
}

ActStageController::~ActStageController() {
    s_stageNumber = 0;
    s_songStarted = false;
    strcpy(s_songFile, "");
    s_flags.Clear();
}

/* Starts the song once: only when g_gameState.currentStage.isStartEventPending is 0, flag 1 is
 * clear, the song has not started, the file name is not "" and the stage is ready to be played
 * (IsStageInitialized). */
void ActStageController::Update(float) {
    if (g_gameState.currentStage.isStartEventPending) {
        return;
    }
    if (s_flags.Test(1)) {
        return;
    }
    if (s_songStarted) {
        return;
    }
    if (strcmp(s_songFile, "") == 0) {
        return;
    }
    if (!IsStageInitialized()) {
        return;
    }

    /* Original behaviour: whether flag 0 is set or not, both branches make the same call. */
    if (s_flags.Test(0)) {
        AudioManager::Instance()->PlayBGM(s_songFile);
    } else {
        AudioManager::Instance()->PlayBGM(s_songFile);
    }
    s_songStarted = true;
    s_flags.Reset(0);
}

extern "C" {

void fn_801D3980(Task *parent, int stageNumber) {
    new ActStageController(parent, stageNumber);
}

void fn_801D3950(void) {
    s_songStarted = false;
    s_flags.Set(0);
}

void fn_801D3928(void) {
    s_flags.Set(1);
}
}
