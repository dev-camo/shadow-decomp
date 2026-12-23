/* Game/ActStageController.cpp (file name inferred from its class, whose type name is
 * AudioController::ActStageController): the task that starts the stage's song, the functions that
 * play and end the jingles, and the state they share. Names marked "(name inferred)" are not
 * original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/ActStageController.h"
#include "Game/Task.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_80177CF8.h"
#include "layout_check.h"
#include <cstdio>
#include <cstring>

namespace AudioController {

/* Has no members of its own: the song's file name and the flags are file statics, which the
 * functions after it (declared in Game/ActStageController.h) also use. */
class ActStageController : public Task {
  public:
    ActStageController(Task *parent, int stage);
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

/* The jingles of fn_801D3838 and fn_801D3888, by index, each with a "_j" and an "_e" file name;
 * the last three have one file for both (name inferred). */
static const char *s_jingleFiles[6][2] = {
    {"sng_jin_cblast_j.adx", "sng_jin_cblast_e.adx"},
    {"sng_jin_cctrl_j.adx", "sng_jin_cctrl_e.adx"},
    {"sng_jin_ccslow_j.adx", "sng_jin_ccslow_e.adx"},
    {"sng_jin_awakedark.adx", "sng_jin_awakedark.adx"},
    {"sng_jin_awakehero.adx", "sng_jin_awakehero.adx"},
    {"sng_jin_invincible.adx", "sng_jin_invincible.adx"},
};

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

/* The stage number the controller was created for (name inferred). */
static int s_stage;
/* Set once Update has started the song (name inferred). */
static bool s_songStarted;
/* Bit 0 is set by fn_801D3950 and cleared when Update starts the song (Update tests it only to pick
 * between two identical calls); bit 1, set by fn_801D3928, keeps Update from starting the song. The
 * constructor and the destructor clear both (placeholder name). */
static UnkBitFlags_80014E04 s_flags;
/* The song's file name; "" before the first construction, when the file check failed, and after
 * destruction (name inferred). */
static char s_songFile[0x40];

/* Picks the stage's song: the file s_stageSongs gives for the index of the stage's record (an index
 * of -1, no record, matches no entry), otherwise "sng_stg%04d.adx" with the stage number. The name
 * is then set to "" when the file manager's function at 0x4 returns false for it. */
ActStageController::ActStageController(Task *parent, int stage) : Task(parent) {
    m_name = s_name;
    s_stage = stage;
    s_songStarted = false;
    s_flags.Clear();

    int recordIndex = UnkObject_800B74B4::Instance()->FindIndex(s_stage);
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
        sprintf(s_songFile, "sng_stg%04d.adx", s_stage);
    }

    UnkFileManager_800371D8 *manager = UnkFileManager_800371D8::Instance();
    if (!manager->m_exists(s_songFile)) {
        strcpy(s_songFile, "");
    }
}

ActStageController::~ActStageController() {
    s_stage = 0;
    s_songStarted = false;
    strcpy(s_songFile, "");
    s_flags.Clear();
}

/* Starts the song once: only when lbl_8057D6A0.field_0xA8.field_0x18 is 0, flag 1 is clear, the
 * song has not started, the file name is not "" and fn_80177CF8 returns non-zero. */
void ActStageController::Update(float) {
    if (lbl_8057D6A0.field_0xA8.field_0x18 != 0) {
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
    if (!fn_80177CF8()) {
        return;
    }

    /* Original behaviour: whether flag 0 is set or not, both branches make the same call. */
    if (s_flags.Test(0)) {
        fn_801D524C(UnkSoundManagerSingleton_80053164::Instance(), s_songFile);
    } else {
        fn_801D524C(UnkSoundManagerSingleton_80053164::Instance(), s_songFile);
    }
    s_songStarted = true;
    s_flags.Reset(0);
}

extern "C" {

void fn_801D3980(Task *parent, int stage) {
    new ActStageController(parent, stage);
}

void fn_801D3950(void) {
    s_songStarted = false;
    s_flags.Set(0);
}

void fn_801D3928(void) {
    s_flags.Set(1);
}

void fn_801D3888(int index) {
    if (index < 0 || index >= 6) {
        return;
    }

    const char *file;
    if (lbl_8057D6A0.field_0x38.area == AREA_JP) {
        file = s_jingleFiles[index][0];
    } else {
        file = s_jingleFiles[index][1];
    }
    if (index == 3 || index == 4) {
        fn_801D524C(UnkSoundManagerSingleton_80053164::Instance(), file);
    } else {
        fn_801D5138(UnkSoundManagerSingleton_80053164::Instance(), file);
    }
}

void fn_801D3838(int index) {
    if (index < 0 || index >= 6) {
        return;
    }

    if (index == 3 || index == 4) {
        fn_801D3950();
    } else {
        fn_801D5118(UnkSoundManagerSingleton_80053164::Instance());
    }
}
}
