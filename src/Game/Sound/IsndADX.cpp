/* IsndADX.cpp (file name inferred from the class): the game's streams (IsndADX), with the
 * tasks that play ADX files (TObjBGM) and files of the voice archive (TObjSERIF) through CRI ADXT
 * handles, and the list of files that a TObjBGM plays without a gap (BGM_SEAMLESSPLAY).
 *
 * TObjBGM and TObjSERIF have RTTI. The name BGM_SEAMLESSPLAY and the names of the functions of all
 * three are from an unstripped PS2 binary of Sonic Heroes, which has the same functions in the same
 * order; there the tasks' Update is called Exec. These functions have no copy in this game, because
 * every call is expanded: Pause, Release, ReqFadeOut, SetCrossOut, ReqCrossIn, ClearFileName,
 * ClearMainFileName, GetFileName, GetMainFileName and CheckEndTime of TObjBGM, Play, Stop, Pause
 * and Release of TObjSERIF, and SetNextNumber, Stop, GetTotalSampleNum and the destructor of
 * BGM_SEAMLESSPLAY. The North American Xbox release has copies of SetCrossOut (0x25C3D0),
 * ReqFadeOut (0x25C3A0), CheckEndTime (0x25C400) and GetTotalSampleNum (0x25C530). The names of the
 * members and of the constants are inferred.
 *
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Sound/IsndADX.h"
#include "CRI/adx.h"
#include "CRI/adx_f.h"
#include "CRI/adx_t.h"
#include "Game/System/Task.h"
#include "Game/System/AllocateMemory.h"
#include "Game/GameState/GameState.h"
#include "Game/Common/TaskManager.h"
#include "layout_check.h"
#include <cstring>

/* The sizes of the ADXT work areas that Initialize allocates and the constructors pass to
 * ADXT_Create. */
#define BGM_WORK_SIZE 0x389E4
#define SERIF_WORK_SIZE 0x17124

/* The lowest output volume of an ADXT handle, in tenths of a decibel. */
#define ADXT_MUTE_VOLUME -999

/* The list of files that a TObjBGM plays without a gap through the ADXT seamless-loop entries.
 * Nothing in this game creates one. */
class BGM_SEAMLESSPLAY {
  public:
    ~BGM_SEAMLESSPLAY();
    /* Deletes the list. */
    void End();
    /* Makes number the next file, unless it is outside 0 to 8. */
    void SetNextNumber(s8 number);
    /* Starts the current file, or the next one when there is none. */
    void Play();
    void Stop();
    /* Enters the next file when the current one is about to end. */
    void CheckSeamlessPlay();
    int GetTotalSampleNum();

    /* 0x00 */ s8 m_currentNumber; /* the index of the entered name, -1 for none */
    /* 0x01 */ s8 m_nextNumber;
    /* 0x04 */ s32 m_totalSampleNum; /* GetTotalSampleNum's last result */
    /* 0x08 */ ADXT m_adxt;
    /* Eight names, because Sonic Heroes allocates 0x10C bytes for the list. Original behaviour:
     * SetNextNumber accepts the index 8 as well. */
    /* 0x0C */ Char8 m_fileNames[8][0x20];
};
CHECK_SIZEOF(BGM_SEAMLESSPLAY, 0x10C);

/* Plays files of the voice archive on an ADXT handle with one channel. */
class TObjSERIF : public Task {
  public:
    enum State { STATE_STOP = 0, STATE_PLAY = 1 };
    enum Flag { FLAG_PAUSE = 0x1 };

    TObjSERIF(Task *parent, s8 index, void *work, void *arg4);
    virtual ~TObjSERIF();
    virtual void Update(float dt);

    void ResetParameter();
    void Play(int fid, s8 level, int id);
    void Stop();
    void Pause();
    void Release();

    static const char *s_name;

    /* 0x28 */ s8 m_index; /* its index in IsndADX::SerifTask */
    /* 0x29 */ s8 m_state;
    /* The priority of the playing file, -1 when stopped. A plain char, which GetSerifHandle
     * converts to signed char for GetIsLevelGreater: with s8 here it has one instruction more. */
    /* 0x2A */ char m_level;
    /* 0x2B */ u8 m_flags;
    /* 0x2C */ s32 m_fid;    /* the playing file's index in the voice archive, -1 when stopped */
    /* 0x30 */ s32 m_id;     /* the id given to IsndADX::Serif_Play, -1 when stopped */
    /* 0x34 */ s32 m_status; /* ADXT_GetStat's last result */
    /* 0x38 */ s32 m_volume; /* the output volume */
    /* 0x3C */ ADXT m_adxt;
    /* 0x40 */ void *m_work;
    /* 0x44 */ void *field_0x44; /* the constructor's last argument; not read here (type unknown) */
};
CHECK_SIZEOF(TObjSERIF, 0x48);

/* Streams ADX files on an ADXT handle with two channels, fading the output volume in and out. */
class TObjBGM : public Task {
  public:
    enum State {
        STATE_STOP = 0,
        STATE_START = 1, /* waits m_waitCount frames, then plays */
        STATE_PLAY = 2,
        STATE_FADE_IN = 3,  /* nothing sets it */
        STATE_FADE_OUT = 4, /* stops at the end */
        STATE_CROSS_IN = 5, /* fades in while the other task fades out */
        STATE_CROSS_OUT = 6 /* fades out and keeps the handle running */
    };
    enum Flag { FLAG_PAUSE = 0x1 };

    TObjBGM(Task *parent, s8 index, void *work);
    virtual ~TObjBGM();
    virtual void Update(float dt);

    void ResetParameter();
    /* Starts m_fileName, unless it is empty. */
    void Play();
    /* Stores name as the file name that the next Play starts and returns true; returns false
     * without touching it when name is null. A non-null name must be a terminated string of at most
     * 31 characters: after clearing the 0x20-byte m_fileName, the strcpy at USA (GUPE8P) 0x801D71D0
     * copies it there. */
    bool SetFileName(const char *name);
    void ClearFileName();
    void ClearMainFileName();
    void Stop();
    void Pause();
    void Release();
    /* Fades the file out and stops it then. */
    void ReqFadeOut();
    /* Fades the file out without stopping it, or mutes it when it is still starting. */
    void ReqCrossOut();
    /* Mutes the file at once. */
    void SetCrossOut();
    /* Fades the file in again after ReqCrossOut. */
    void ReqCrossIn();
    /* Return the file names, or null when they are empty. */
    const char *GetFileName();
    const char *GetMainFileName();
    /* Returns the play time of m_fileName from Adx_EndTimeTblList in hundredths of a second, 0 for
     * a file that is not in the table. */
    s32 CheckEndTime();

    static const char *s_name;

    /* 0x28 */ s8 m_index; /* its index in IsndADX::BGMTask */
    /* 0x29 */ s8 m_state;
    /* IsndADX::special_mode for this task; only ResetParameter sets it, to 0. */
    /* 0x2A */ s8 m_specialMode;
    /* 0x2B */ u8 m_flags;
    /* 0x2C */ s8 m_waitCount;
    /* 0x30 */ s32 field_0x30;
    /* 0x34 */ s32 m_targetVolume;
    /* 0x38 */ s32 m_volume;  /* the output volume */
    /* 0x3C */ s32 m_status;  /* ADXT_GetStat's last result */
    /* 0x40 */ s32 m_endTime; /* CheckEndTime's result for the file */
    /* 0x44 */ ADXT m_adxt;
    /* 0x48 */ void *m_work;
    /* 0x4C */ BGM_SEAMLESSPLAY *m_seamless; /* only cleared in this game */
    /* 0x50 */ Char8 m_fileName[0x20];
    /* 0x70 */ Char8 m_mainFileName[0x20]; /* only cleared in this game */
};
CHECK_SIZEOF(TObjBGM, 0x90);

/* A file name with a play time of seconds * 100 + hundredths (type and member names inferred). */
struct ADXEndTime {
    /* 0x0 */ const char *fileName;
    /* 0x4 */ s16 seconds;
    /* 0x6 */ s16 hundredths;
};
CHECK_SIZEOF(ADXEndTime, 0x8);

/* Ended by a negative seconds value. */
ADXEndTime Adx_EndTimeTblList[] = {
    {"sng_speedup.adx", 12, 90},
    {"sng_invncbl.adx", 20, 0},
    {"", -1, -1},
};

TObjBGM *IsndADX::BGMTask[2] = {0, 0};
void *IsndADX::BGMWork[2] = {0, 0};
TObjSERIF *IsndADX::SerifTask[2] = {0, 0};
void *IsndADX::SerifWork[2] = {0, 0};
Language IsndADX::local_speach = LANGUAGE_COUNT;
static const char *s_voiceFileJ = "PRS_VOICE_J.afs";
static const char *s_voiceFileE = "PRS_VOICE_E.afs";

const char *TObjBGM::s_name = "TObjBGM";
const char *TObjSERIF::s_name = "TObjSERIF";

/* The partition information of the voice archive (name inferred). */
static u8 s_voicePartition[0x2420];
s8 IsndADX::special_mode;
s8 IsndADX::now_current;

void IsndADX::Initialize() {
    ADXGC_SetupDvdFs(0);
    ADXM_SetupThrd(0);
    ADXT_Init();
    for (int i = 0; i < 2; i++) {
        BGMWork[i] = AllocateMemory(BGM_WORK_SIZE, HEAP_ETC);
    }
    for (int i = 0; i < 2; i++) {
        SerifWork[i] = AllocateMemory(SERIF_WORK_SIZE, HEAP_ETC);
    }
    local_speach = LANGUAGE_COUNT;
}

void IsndADX::Finalize() {
    for (u8 i = 0; i < 2; i++) {
        if (BGMWork[i]) {
            FreeMemory(BGMWork[i]);
            BGMWork[i] = 0;
        }
    }
    for (u8 i = 0; i < 2; i++) {
        if (SerifWork[i]) {
            FreeMemory(SerifWork[i]);
            SerifWork[i] = 0;
        }
    }
    local_speach = LANGUAGE_COUNT;
    ADXT_Finish();
}

void IsndADX::ExecMain() {
    ADXM_ExecMain();
}

void IsndADX::CreateTask() {
    special_mode = 0;
    now_current = 0;
    if (local_speach != g_gameState.languageSettings.voiceLanguage) {
        if (g_gameState.buildSettings.area == AREA_JP) {
            ADXF_LoadPartitionNw(0, s_voiceFileJ, 0, s_voicePartition);
        } else {
            ADXF_LoadPartitionNw(0, s_voiceFileE, 0, s_voicePartition);
        }
        /* Busy-waits for the load; any other status keeps it waiting. */
        for (;;) {
            Sint32 stat = ADXF_GetPtStat(0);
            if (stat == ADXF_STAT_READEND) {
                local_speach = g_gameState.languageSettings.voiceLanguage;
                break;
            }
            if (stat == ADXF_STAT_ERROR) {
                local_speach = LANGUAGE_COUNT;
                break;
            }
        }
    }
    for (s8 i = 0; i < 2; i++) {
        if (BGMTask[i]) {
            delete BGMTask[i];
            BGMTask[i] = 0;
        }
        if (BGMWork[i]) {
            BGMTask[i] =
                new TObjBGM(TaskManager::Instance()->GetTaskRoot(TaskRoot::Audio), i, BGMWork[i]);
            /* A task that could not be allocated counts as alive, so the null pointer and the work
             * area stay. A task that has finished already is one whose constructor could not create
             * its player (ADXT_Create): the pointer is cleared without deleting the task, and the
             * work area that the task still holds is freed. */
            //! @bug The original calls IsAlive without testing the pointer (USA (GUPE8P)
            //! 0x801D81D8), unlike the loop below. The function tests its own object and returns
            //! true for a null pointer, but such a call is undefined; portable builds test the
            //! pointer first.
#ifdef SHADOW_MATCHING
            if (!BGMTask[i]->IsAlive()) {
#else
            if (BGMTask[i] && !BGMTask[i]->IsAlive()) {
#endif
                BGMTask[i] = 0;
                FreeMemory(BGMWork[i]);
                BGMWork[i] = 0;
            }
        }
    }
    for (s8 i = 0; i < 2; i++) {
        if (SerifTask[i]) {
            delete SerifTask[i];
            SerifTask[i] = 0;
        }
        if (SerifWork[i]) {
            /* Here a null task (failed operator new) and a finished one both clear the pointer and
             * free the work area; a task that exists is not deleted. */
            SerifTask[i] = new TObjSERIF(TaskManager::Instance()->GetTaskRoot(TaskRoot::Audio), i,
                                         SerifWork[i], 0);
            if (!SerifTask[i] || !SerifTask[i]->IsAlive()) {
                SerifTask[i] = 0;
                FreeMemory(SerifWork[i]);
                SerifWork[i] = 0;
            }
        }
    }
}

void IsndADX::DestroyTask() {
    for (u8 i = 0; i < 2; i++) {
        if (BGMTask[i]) {
            delete BGMTask[i];
            BGMTask[i] = 0;
        }
    }
    for (u8 i = 0; i < 2; i++) {
        if (SerifTask[i]) {
            delete SerifTask[i];
            SerifTask[i] = 0;
        }
    }
}

void IsndADX::Reset() {
    for (int i = 0; i < 2; i++) {
        if (BGMTask[i]) {
            BGMTask[i]->ResetParameter();
        }
    }
    for (int i = 0; i < 2; i++) {
        if (SerifTask[i]) {
            SerifTask[i]->ResetParameter();
        }
    }
}

void IsndADX::BGM_Play(const char *name) {
    TObjBGM *bgm = BGMTask[0];
    if (bgm) {
        bgm->SetFileName(name);
        bgm->Play();
    }
}

const char *IsndADX::BGM_GetFileName() {
    TObjBGM *bgm = BGMTask[0];
    if (bgm) {
        return bgm->GetFileName();
    }
    return 0;
}

void IsndADX::BGM_Stop() {
    if (BGMTask[0]) {
        BGMTask[0]->Stop();
    }
}

void IsndADX::Jingle_Play(const char *name) {
    TObjBGM *bgm = BGMTask[0];
    TObjBGM *jingle = BGMTask[1];
    if (jingle) {
        if (special_mode == 1) {
            if (bgm) {
                bgm->Stop();
            }
            jingle->Stop();
            jingle->SetFileName(name);
            jingle->Play();
        } else {
            jingle->SetFileName(name);
            jingle->Play();
            if (bgm) {
                bgm->ReqCrossOut();
            }
        }
    }
}

void IsndADX::Jingle_Stop() {
    TObjBGM *jingle = BGMTask[1];
    TObjBGM *bgm = BGMTask[0];
    if (jingle) {
        if (special_mode == 1) {
            jingle->Stop();
        } else {
            jingle->Stop();
            if (bgm) {
                bgm->ReqCrossIn();
            }
        }
    }
}

void IsndADX::ALL_Pause() {
    u8 i;
    for (i = 0; i < 2; i++) {
        if (BGMTask[i]) {
            BGMTask[i]->Pause();
        }
    }
    for (i = 0; i < 2; i++) {
        if (SerifTask[i]) {
            SerifTask[i]->Pause();
        }
    }
}

void IsndADX::ALL_Release() {
    for (u8 i = 0; i < 2; i++) {
        if (BGMTask[i]) {
            BGMTask[i]->Release();
        }
    }
    for (u8 i = 0; i < 2; i++) {
        if (SerifTask[i]) {
            SerifTask[i]->Release();
        }
    }
}

void IsndADX::BGM_ReqCrossIn() {
    if (special_mode != 1) {
        if (BGMTask[0] && BGMTask[1]) {
            BGMTask[0]->ReqCrossIn();
            BGMTask[1]->ReqFadeOut();
        }
    } else {
        if (BGMTask[0] && BGMTask[1]) {
            BGMTask[1]->Stop();
            BGM_SetMainPlay_Cross();
        }
    }
}

int IsndADX::BGM_GetStatus() {
    if (BGMTask[0] == 0) {
        return -1;
    } else {
        return BGMTask[0]->m_status;
    }
}

int IsndADX::Serif_Play(int fid, s8 level, int id) {
    int index = GetSerifHandle(id, level);
    if (index >= 0) {
        SerifTask[index]->Stop();
        SerifTask[index]->Play(fid, level, id);
        return index;
    }
    return -1;
}

int IsndADX::GetSerifHandle(int id, int level) {
    TObjSERIF *serif;
    if (id >= 0) {
        for (int i = 0; i < 2; i++) {
            serif = SerifTask[i];
            if (serif && serif->m_id == id) {
                if (GetIsLevelGreater(level, serif->m_level)) {
                    return i;
                }
                return -1;
            }
        }
    }
    int found = -1;
    for (int i = 0; i < 2; i++) {
        serif = SerifTask[i];
        if (serif) {
            if (serif->m_state != TObjSERIF::STATE_PLAY) {
                return i;
            }
            if (GetIsLevelGreater(level, serif->m_level) == true) {
                if (found < 0) {
                    found = i;
                } else if (GetIsLevelGreater(SerifTask[found]->m_level, serif->m_level) == true) {
                    found = i;
                }
            }
        }
    }
    return found;
}

bool IsndADX::GetIsLevelGreater(s8 level, s8 playing) {
    if (playing == 3) {
        return false;
    }
    if (playing <= 0) {
        return true;
    }
    return playing < level;
}

void IsndADX::Serif_StopFile(int fid) {
    for (int i = 0; i < 2; i++) {
        if (SerifTask[i] && fid == SerifTask[i]->m_fid) {
            SerifTask[i]->Stop();
        }
    }
}

void IsndADX::Serif_AllStop() {
    for (int i = 0; i < 2; i++) {
        if (SerifTask[i]) {
            SerifTask[i]->Stop();
        }
    }
}

void IsndADX::BGM_SetMainPlay_Cross() {
    if (special_mode == 1) {
        /* now_current is not range-checked (0x801D76BC-0x801D76CC; valid indices 0 and 1). */
        s8 index = now_current;
        TObjBGM *current = BGMTask[index];
        TObjBGM *other = BGMTask[~index & 1];
        if (current) {
            current->Stop();
            current->SetFileName(current->GetMainFileName());
            current->Play();
        }
        if (other) {
            other->Stop();
            other->SetFileName(other->GetMainFileName());
            other->Play();
            other->SetCrossOut();
        }
    }
}

void IsndADX::ChangeSoundMode(int mode) {
    TObjBGM *bgm = BGMTask[0];
    BGM_Stop();
    Jingle_Stop();
    Serif_AllStop();
    switch (mode) {
    case SOUND_MODE_MONO:
        ADXT_SetOutputMono(1);
        break;
    default:
        ADXT_SetOutputMono(0);
        break;
    }
    if (bgm) {
        CreateTask();
    }
}

void IsndADX::SubBGM_Play(const char *name) {
    TObjBGM *sub = BGMTask[1];
    TObjBGM *bgm = BGMTask[0];
    if (sub) {
        if (special_mode == 1) {
            if (bgm) {
                bgm->Stop();
            }
            sub->Stop();
            sub->SetFileName(name);
            sub->Play();
        } else {
            sub->SetFileName(name);
            sub->Play();
        }
    }
}

void IsndADX::SubBGM_Stop() {
    TObjBGM *sub = BGMTask[1];
    if (sub) {
        /* Original behaviour: both branches stop the task. */
        if (special_mode == 1) {
            sub->Stop();
        } else {
            sub->Stop();
        }
    }
}

void IsndADX::BGM_SetVolume(int volume) {
    if (BGMTask[0]) {
        BGMTask[0]->m_targetVolume = volume;
    }
    if (BGMTask[1]) {
        BGMTask[1]->m_targetVolume = volume;
    }
}

void IsndADX::BGM_ResetVolume() {
    int volume = -100;
    if (g_gameState.soundMode.mode == SOUND_MODE_MONO) {
        volume = -150;
    }
    if (BGMTask[0]) {
        BGMTask[0]->m_targetVolume = volume;
    }
    if (BGMTask[1]) {
        BGMTask[1]->m_targetVolume = volume;
    }
}

TObjBGM::TObjBGM(Task *parent, s8 index, void *work) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    m_work = work;
    m_seamless = 0;
    m_adxt = ADXT_Create(2, m_work, BGM_WORK_SIZE);
    /* On failure the task only finishes, which CreateTask finds out with IsAlive: m_index and the
     * state that ResetParameter sets stay unset. */
    if (!m_adxt) {
        Finish();
        return;
    }
    m_index = index;
    ResetParameter();
}

void TObjBGM::ResetParameter() {
    Stop();
    if (m_seamless) {
        m_seamless->End();
        m_seamless = 0;
    }
    m_state = STATE_STOP;
    m_specialMode = 0;
    m_flags = 0;
    m_waitCount = 0;
    field_0x30 = 0;
    m_endTime = 0;
    if (g_gameState.soundMode.mode == SOUND_MODE_MONO) {
        m_targetVolume = -150;
        m_volume = -150;
    } else {
        m_targetVolume = -100;
        m_volume = -100;
    }
    m_status = -1;
    ClearFileName();
    ClearMainFileName();
    ADXT_SetOutVol(m_adxt, m_volume);
}

TObjBGM::~TObjBGM() {
    Stop();
    if (m_seamless) {
        m_seamless->End();
    }
    if (m_adxt) {
        ADXT_Destroy(m_adxt);
    }
    /* m_index is not range-checked (0x801D7348-0x801D7364; valid indices 0 and 1). The constructor
     * sets it only when ADXT_Create succeeded, and Stop above is called on the handle without a
     * null test. */
    IsndADX::BGMTask[m_index] = 0;
}

void TObjBGM::Play() {
    if (m_specialMode != 2 && strlen(m_fileName) == 0) {
        return;
    }
    switch (m_status) {
    case ADXT_STAT_STOP:
    case ADXT_STAT_PLAYEND:
        break;
    default:
        Stop();
        break;
    }
    m_state = STATE_START;
    m_waitCount = 2;
    m_endTime = CheckEndTime();
    ADXT adxt = m_adxt;
    ADXT_SetOutVol(adxt, m_targetVolume);
    ADXT_Pause(adxt, 1);
    if (m_specialMode == 2 && m_seamless) {
        m_seamless->Play();
    } else {
        ADXT_StartFname(adxt, m_fileName);
    }
    m_volume = m_targetVolume;
}

bool TObjBGM::SetFileName(const char *name) {
    if (!name) {
        return false;
    }
    ClearFileName();
    strcpy(m_fileName, name);
    return true;
}

void TObjBGM::ClearFileName() {
    memset(m_fileName, 0, sizeof(m_fileName));
}

void TObjBGM::ClearMainFileName() {
    memset(m_mainFileName, 0, sizeof(m_mainFileName));
}

void TObjBGM::Stop() {
    ADXT_Stop(m_adxt);
    ADXT_Pause(m_adxt, 0);
    if (m_seamless) {
        m_seamless->Stop();
    }
    m_state = STATE_STOP;
    m_flags &= ~FLAG_PAUSE;
}

void TObjBGM::Pause() {
    switch (m_state) {
    case STATE_PLAY:
    case STATE_FADE_IN:
    case STATE_FADE_OUT:
    case STATE_CROSS_IN:
    case STATE_CROSS_OUT:
        ADXT_Pause(m_adxt, 1);
        m_flags |= FLAG_PAUSE;
        break;
    case STATE_START:
        m_flags |= FLAG_PAUSE;
        break;
    }
}

void TObjBGM::Release() {
    switch (m_state) {
    case STATE_PLAY:
    case STATE_FADE_IN:
    case STATE_FADE_OUT:
    case STATE_CROSS_IN:
    case STATE_CROSS_OUT:
        ADXT_Pause(m_adxt, 0);
        break;
    }
    m_flags &= ~FLAG_PAUSE;
}

void TObjBGM::ReqFadeOut() {
    switch (m_state) {
    case STATE_PLAY:
    case STATE_FADE_IN:
    case STATE_CROSS_IN:
    case STATE_CROSS_OUT:
        m_state = STATE_FADE_OUT;
        break;
    }
}

void TObjBGM::ReqCrossOut() {
    switch (m_state) {
    case STATE_START:
        SetCrossOut();
        break;
    case STATE_PLAY:
    case STATE_FADE_IN:
    case STATE_CROSS_IN:
        m_state = STATE_CROSS_OUT;
        break;
    }
}

void TObjBGM::SetCrossOut() {
    switch (m_state) {
    case STATE_START:
    case STATE_PLAY:
    case STATE_FADE_IN:
    case STATE_CROSS_IN:
        ADXT_SetOutVol(m_adxt, ADXT_MUTE_VOLUME);
        m_volume = ADXT_MUTE_VOLUME;
        m_state = STATE_CROSS_OUT;
        break;
    }
}

void TObjBGM::ReqCrossIn() {
    switch (m_state) {
    case STATE_CROSS_OUT:
        m_state = STATE_CROSS_IN;
        break;
    }
}

const char *TObjBGM::GetFileName() {
    if (strlen(m_fileName) == 0) {
        return 0;
    }
    return m_fileName;
}

const char *TObjBGM::GetMainFileName() {
    if (strlen(m_mainFileName) == 0) {
        return 0;
    }
    return m_mainFileName;
}

s32 TObjBGM::CheckEndTime() {
    for (ADXEndTime *entry = Adx_EndTimeTblList; entry->seconds >= 0; entry++) {
        if (strcmp(entry->fileName, m_fileName) == 0) {
            return entry->seconds * 100 + entry->hundredths;
        }
    }
    return 0;
}

/* In the fading states m_volume receives the volume read before each step, and the final value when
 * the fade ends. */
void TObjBGM::Update(float) {
    ADXT adxt = m_adxt;
    switch (m_state) {
    case STATE_STOP:
        break;
    case STATE_START:
        if (!(m_flags & FLAG_PAUSE)) {
            if (m_waitCount-- <= 0) {
                ADXT_Pause(adxt, 0);
                if (m_specialMode == 2) {
                    if (m_seamless) {
                        m_seamless->GetTotalSampleNum();
                    }
                }
                m_state = STATE_PLAY;
            }
        }
        m_status = ADXT_GetStat(m_adxt);
        if (m_status == ADXT_STAT_ERROR) {
            Stop();
            ADXT_ClearErrCode(m_adxt);
        }
        break;
    case STATE_PLAY:
        if (m_flags & FLAG_PAUSE) {
            break;
        }
        if (m_endTime > 0 && ADXT_GetTimeReal(adxt) >= m_endTime && m_index == 1) {
            if (m_specialMode == 1) {
                Stop();
                IsndADX::BGM_SetMainPlay_Cross();
            } else {
                IsndADX::BGM_ReqCrossIn();
            }
        }
        if (m_specialMode == 2 && m_seamless) {
            m_seamless->CheckSeamlessPlay();
        }
        if (m_status == ADXT_STAT_STOP || m_status == ADXT_STAT_PLAYEND) {
            m_state = STATE_STOP;
            if (m_index == 1) {
                if (m_specialMode == 1) {
                    IsndADX::BGM_SetMainPlay_Cross();
                } else {
                    IsndADX::BGM_ReqCrossIn();
                }
            }
        }
        break;
    case STATE_FADE_IN:
        if (!(m_flags & FLAG_PAUSE)) {
            s32 volume = ADXT_GetOutVol(adxt);
            if (volume + 8 <= m_targetVolume) {
                ADXT_SetOutVol(adxt, volume + 8);
                m_volume = volume;
            } else {
                ADXT_SetOutVol(adxt, m_targetVolume);
                m_volume = m_targetVolume;
                m_state = STATE_PLAY;
            }
        }
        break;
    case STATE_CROSS_IN:
        if (!(m_flags & FLAG_PAUSE)) {
            if (m_specialMode == 2 && m_seamless) {
                m_seamless->CheckSeamlessPlay();
            }
            s32 volume = ADXT_GetOutVol(adxt);
            /* Original behaviour: tests a step of 8 but steps by 16. */
            if (volume + 8 <= m_targetVolume) {
                ADXT_SetOutVol(adxt, volume + 16);
                m_volume = volume;
            } else {
                ADXT_SetOutVol(adxt, m_targetVolume);
                m_volume = m_targetVolume;
                m_state = STATE_PLAY;
            }
        }
        break;
    case STATE_FADE_OUT:
        if (!(m_flags & FLAG_PAUSE)) {
            if (m_specialMode == 2 && m_seamless) {
                m_seamless->CheckSeamlessPlay();
            }
            s32 volume = ADXT_GetOutVol(m_adxt);
            /* Original behaviour: tests volume + 8 against the floor, not volume - 8. */
            if (volume + 8 > ADXT_MUTE_VOLUME) {
                ADXT_SetOutVol(adxt, volume - 8);
                m_volume = volume;
            } else {
                ADXT_SetOutVol(adxt, ADXT_MUTE_VOLUME);
                m_volume = ADXT_MUTE_VOLUME;
                Stop();
            }
        }
        break;
    case STATE_CROSS_OUT:
        if (!(m_flags & FLAG_PAUSE)) {
            if (m_specialMode == 2 && m_seamless) {
                m_seamless->CheckSeamlessPlay();
            }
            /* Original behaviour: tests the paused bit again, and tests the counter both before
             * and after the decrement (0x801D6FF4 and 0x801D7010). */
            if (m_specialMode == 1 && !(m_flags & FLAG_PAUSE) && m_waitCount >= 0) {
                if (m_waitCount-- <= 0 && m_waitCount <= 0) {
                    ADXT_Pause(adxt, 0);
                    m_waitCount = -1;
                }
            }
            s32 volume = ADXT_GetOutVol(m_adxt);
            /* Original behaviour: tests a step of 8 but steps by 5; at the floor the state stays
             * the same and the handle's volume is left as it is. */
            if (volume + 8 > ADXT_MUTE_VOLUME) {
                ADXT_SetOutVol(adxt, volume - 5);
                m_volume = volume;
            } else {
                m_volume = ADXT_MUTE_VOLUME;
            }
        }
        break;
    }
    m_status = ADXT_GetStat(m_adxt);
    field_0x30 = 0;
}

TObjSERIF::TObjSERIF(Task *parent, s8 index, void *work, void *arg4) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    m_work = work;
    field_0x44 = arg4;
    m_adxt = ADXT_Create(1, m_work, SERIF_WORK_SIZE);
    /* On failure the task only finishes, which CreateTask finds out with IsAlive: m_index and the
     * state that ResetParameter sets stay unset. */
    if (!m_adxt) {
        Finish();
        return;
    }
    m_index = index;
    ResetParameter();
}

void TObjSERIF::ResetParameter() {
    Stop();
    m_state = STATE_STOP;
    m_level = -1;
    m_fid = -1;
    m_id = -1;
    m_status = -1;
    m_volume = -40;
    m_flags = 0;
    ADXT_SetOutVol(m_adxt, m_volume);
}

TObjSERIF::~TObjSERIF() {
    Stop();
    if (m_adxt) {
        ADXT_Destroy(m_adxt);
    }
    /* m_index is not range-checked (0x801D6B74-0x801D6B90; valid indices 0 and 1). The constructor
     * sets it only when ADXT_Create succeeded, and ADXT_Stop above is called on the handle without
     * a null test. */
    IsndADX::SerifTask[m_index] = 0;
}

void TObjSERIF::Update(float) {
    switch (m_state) {
    case STATE_STOP:
        m_status = ADXT_GetStat(m_adxt);
        break;
    case STATE_PLAY:
        m_status = ADXT_GetStat(m_adxt);
        if (m_status == ADXT_STAT_STOP || m_status == ADXT_STAT_PLAYEND) {
            m_fid = -1;
            m_id = -1;
            m_level = -1;
            m_state = STATE_STOP;
        }
        break;
    }
}

void TObjSERIF::Play(int fid, s8 level, int id) {
    m_fid = fid;
    m_level = level;
    m_id = id;
    ADXT_StartAfs(m_adxt, 0, m_fid);
    m_state = STATE_PLAY;
}

void TObjSERIF::Stop() {
    ADXT_Stop(m_adxt);
    ADXT_Pause(m_adxt, 0);
    m_fid = -1;
    m_id = -1;
    m_level = -1;
    m_state = STATE_STOP;
    m_flags &= ~FLAG_PAUSE;
}

void TObjSERIF::Pause() {
    switch (m_state) {
    case STATE_PLAY:
        ADXT_Pause(m_adxt, 1);
        m_flags |= FLAG_PAUSE;
        break;
    }
}

void TObjSERIF::Release() {
    switch (m_state) {
    case STATE_PLAY:
        ADXT_Pause(m_adxt, 0);
        m_flags &= ~FLAG_PAUSE;
        break;
    }
}

BGM_SEAMLESSPLAY::~BGM_SEAMLESSPLAY() {}

void BGM_SEAMLESSPLAY::End() {
    delete this;
}

void BGM_SEAMLESSPLAY::SetNextNumber(s8 number) {
    if (number >= 0 && number <= 8) {
        if (m_currentNumber < 0) {
            m_currentNumber = number;
        }
        m_nextNumber = number;
    }
}

void BGM_SEAMLESSPLAY::Play() {
    /* Original behaviour: this stores m_nextNumber back unchanged. */
    SetNextNumber(m_nextNumber);
    /* m_currentNumber is only tested for a negative value here. */
    if (m_currentNumber >= 0) {
        ADXT_EntryFname(m_adxt, m_fileNames[m_currentNumber]);
        ADXT_SetSeamlessLp(m_adxt, 0);
        ADXT_StartSeamless(m_adxt);
        m_totalSampleNum = ADXT_GetNumSmpl(m_adxt);
    }
}

void BGM_SEAMLESSPLAY::Stop() {
    ADXT_ResetEntry(m_adxt);
    m_currentNumber = -1;
}

void BGM_SEAMLESSPLAY::CheckSeamlessPlay() {
    if (ADXT_GetNumFiles(m_adxt) == 0) {
        Sint32 decoded = ADXT_GetDecNumSmpl(m_adxt);
        GetTotalSampleNum();
        if (m_totalSampleNum - decoded < 32000) {
            if (m_currentNumber != m_nextNumber) {
                m_currentNumber = m_nextNumber;
            }
            /* Only the lower bound is tested (0x801D697C-0x801D6994). */
            if (m_currentNumber >= 0) {
                ADXT_EntryFname(m_adxt, m_fileNames[m_currentNumber]);
            }
        }
    }
}

int BGM_SEAMLESSPLAY::GetTotalSampleNum() {
    m_totalSampleNum = ADXT_GetNumSmpl(m_adxt);
    return m_totalSampleNum;
}
