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

/* The song of a stage (type and member names inferred). */
struct StageSong {
    /* 0x0 */ Stage::Id stage;
    /* 0x4 */ const char *file;
};
CHECK_SIZEOF(StageSong, 0x8);

/* The songs that replace "sng_stg%04d.adx" for some of the stages, ended by Stage::None (name
 * inferred). */
static StageSong s_stageSongs[] = {
    {Stage::BossBK2, "sng_stg0210.adx"},
    {Stage::BossEggMeka2, "sng_stg0310.adx"},
    {Stage::BossEggMeka3, "sng_stg0310.adx"},
    {Stage::BossBlack_0616, "sng_stg0610.adx"},
    {Stage::BossBlack_0617, "sng_stg0610.adx"},
    {Stage::BossSonic_0613, "sng_stg0611.adx"},
    {Stage::BossSonic_0618, "sng_stg0611.adx"},
    {Stage::BossEggmanRobbo_0614, "sng_stg0612.adx"},
    {Stage::BossEggmanRobbo_0615, "sng_stg0612.adx"},
    {Stage::GUN2P_0800, "sng_stg0800.adx"},
    {Stage::GUN2P_0801, "sng_stg0800.adx"},
    {Stage::GUN2P_0802, "sng_stg0800.adx"},
    {Stage::None, ""},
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

/* Picks the stage's song: the file that s_stageSongs gives for the stage (a number that no stage
 * has gives Stage::None, which matches no entry), otherwise "sng_stg%04d.adx" with the stage's
 * number. The name is then set to "" when the file manager's m_exists returns false for it. */
ActStageController::ActStageController(Task *parent, int stageNumber) : Task(parent) {
    m_name = s_name;
    s_stageNumber = stageNumber;
    s_songStarted = false;
    s_flags.Clear();

    Stage::Id stage = StageInfoTable::Instance()->FindStage(s_stageNumber);
    const char *file = 0;
    for (int i = 0; s_stageSongs[i].stage != Stage::None; i++) {
        if (stage == s_stageSongs[i].stage) {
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
