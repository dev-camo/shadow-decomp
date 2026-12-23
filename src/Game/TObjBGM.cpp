/* Game/TObjBGM.cpp (file name inferred from TObjBGM, the class whose functions come first in the
 * file; type names from RTTI): the BGM tasks (TObjBGM), which stream ADX files through CRI ADXT
 * handles, the voice tasks (TObjSERIF), which play files of the voice AFS archive, and the
 * functions that create and drive two of each. Names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/TObjBGM.h"
#include "CRI/adx.h"
#include "CRI/adx_f.h"
#include "CRI/adx_t.h"
#include "Game/Task.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "layout_check.h"
#include <cstring>

/* The sizes of the ADXT work areas that fn_801D83AC allocates and the constructors pass to
 * ADXT_Create (names inferred). */
#define BGM_WORK_SIZE 0x389E4
#define SERIF_WORK_SIZE 0x17124

/* The object a BGM task can play a list of files from through the ADXT seamless-loop entries
 * (placeholder name; nothing in this file allocates one: the BGM constructor clears the pointer).
 * fn_801D69B4 accepts the indices 0 through 8, so the list has at least nine names; its size is
 * not known. */
struct UnkBgmList_801D6914 {
    void fn_801D6914();
    void fn_801D69B4();

    /* The names of the inline members below are inferred. The North American Xbox release has a
     * copy of UpdateSampleCount (0x25C530).
     *
     * Matching workaround: the destructor and Reset are inferred inline members, of which no copy
     * is known. fn_801D6A4C uses the one, TObjBGM's fn_801D7128 the other, and both stay calls in
     * this file (USA (GUPE8P) 0x801D7334 and 0x801D7238), as fn_801D6914 and fn_801D69B4 do, which
     * use UpdateSampleCount: the compiler leaves functions of their size only if they contain a
     * call that could be expanded as well. Revisit when a release with copies turns up. */
    ~UnkBgmList_801D6914() {}

    void Reset() {
        ADXT_ResetEntry(field_0x8);
        field_0x0 = -1;
    }

    void UpdateSampleCount() {
        field_0x4 = ADXT_GetNumSmpl(field_0x8);
    }

    /* 0x00 */ s8 field_0x0;  /* the index of the entered name, -1 for none */
    /* 0x01 */ s8 field_0x1;  /* the index of the next name */
    /* 0x04 */ s32 field_0x4; /* ADXT_GetNumSmpl's last result */
    /* 0x08 */ ADXT field_0x8;
    /* 0x0C */ Char8 field_0xC[9][0x20];
};

/* Deletes list unless it is null (behaviour from its body; whether it was a member is unknown). */
extern "C" void fn_801D6A4C(UnkBgmList_801D6914 *list);

/* TObjSERIF (class name from RTTI): plays files of the voice archive on an ADXT handle with one
 * channel. */
class TObjSERIF : public Task {
  public:
    TObjSERIF(Task *parent, s8 index, void *work, void *arg4);
    virtual ~TObjSERIF();
    virtual void Update(float dt);
    void fn_801D6BC0();

    /* Matching workaround: Play and Stop are inferred inline members. Stop repeats in five
     * places. Calling both through s_serif[index] in fn_801D7A50 preserves the second lookup
     * after ADXT_Pause and reuses r30 for the task. Writing Play out there changes seven
     * instructions. Revisit when the original voice task interface is known. */
    void Play(int fid, int priority, int id) {
        field_0x2C = fid;
        field_0x2A = priority;
        field_0x30 = id;
        ADXT_StartAfs(m_adxt, 0, field_0x2C);
        field_0x29 = 1;
    }

    void Stop() {
        ADXT_Stop(m_adxt);
        ADXT_Pause(m_adxt, 0);
        field_0x2C = -1;
        field_0x30 = -1;
        field_0x2A = -1;
        field_0x29 = 0;
        field_0x2B &= ~1;
    }

    static const char *s_name;

    /* 0x28 */ s8 field_0x28;  /* its index in s_serif */
    /* 0x29 */ s8 field_0x29;  /* 0 idle, 1 playing */
    /* 0x2A */ s8 field_0x2A;  /* the priority of the playing file, -1 when stopped */
    /* 0x2B */ u8 field_0x2B;  /* bit 0: paused by fn_801D7CB8 */
    /* 0x2C */ s32 field_0x2C; /* the playing file's index in the voice archive, -1 when stopped */
    /* 0x30 */ s32 field_0x30; /* the id fn_801D7A50 was given, -1 when stopped */
    /* 0x34 */ s32 field_0x34; /* ADXT_GetStat's last result */
    /* 0x38 */ s32 field_0x38; /* the output volume */
    /* 0x3C */ ADXT m_adxt;
    /* 0x40 */ void *m_work;
    /* 0x44 */ void *field_0x44; /* the constructor's last argument; not read here (type unknown) */
};
CHECK_SIZEOF(TObjSERIF, 0x48);

/* TObjBGM (class name from RTTI): streams ADX files on an ADXT handle with two channels, fading the
 * output volume in and out. */
class TObjBGM : public Task {
  public:
    TObjBGM(Task *parent, s8 index, void *work);
    virtual ~TObjBGM();
    virtual void Update(float dt);

    /* Mute active playback immediately (name inferred; the North American Xbox release has a copy
     * of the function, 0x25C3D0). The same switch runs in fn_801D76A0 and inside case 1 of
     * fn_801D7088, which tests the state a second time. */
    void Silence() {
        switch (field_0x29) {
        case 1:
        case 2:
        case 3:
        case 5:
            ADXT_SetOutVol(m_adxt, -999);
            field_0x38 = -999;
            field_0x29 = 6;
            break;
        }
    }
    /* Fades playback out and stops it then (name inferred; the North American Xbox release has a
     * copy of the function, 0x25C3A0). */
    void FadeOut() {
        switch (field_0x29) {
        case 2:
        case 3:
        case 5:
        case 6:
            field_0x29 = 4;
            break;
        }
    }
    /* The play time of m_fileName from s_loopTimes in hundredths of a second, 0 for a file that is
     * not in the table (name inferred; the North American Xbox release has a copy of the function,
     * 0x25C400). */
    s32 GetLoopTime();

    void fn_801D7088();
    void fn_801D7128();
    /* Stores name as the file name the next fn_801D71EC plays and returns true; returns false
     * without touching it when name is null, so the previously stored name stays in use (and
     * fn_801D71EC starts nothing when it is empty). A non-null name must be a terminated string of
     * at most 31 characters: after clearing the 0x20-byte m_fileName, the strcpy at USA
     * 0x801D71D0 copies it there. */
    bool fn_801D7194(const char *name);
    /* Empties m_fileName. Matching workaround: an inferred inline member (name inferred), like
     * those of the list: fn_801D7194, which uses it, stays a call in this file (USA 0x801D7604, for
     * example). Revisit when a release with a copy turns up. */
    void ClearFileName() {
        memset(m_fileName, 0, sizeof(m_fileName));
    }
    void fn_801D71EC();
    void fn_801D7394();

    static const char *s_name;

    /* 0x28 */ s8 field_0x28; /* its index in s_bgm */
    /* 0x29 */ s8 field_0x29; /* the state Update switches on (0 through 6) */
    /* Tested for 1 and 2 (2: play from field_0x4C); only fn_801D7394 writes it, storing 0. */
    /* 0x2A */ s8 field_0x2A;
    /* 0x2B */ u8 field_0x2B; /* bit 0: paused by fn_801D7CB8 */
    /* 0x2C */ s8 field_0x2C; /* a countdown that Update decrements in states 1 and 6 */
    /* 0x30 */ s32 field_0x30;
    /* 0x34 */ s32 field_0x34; /* the target volume */
    /* 0x38 */ s32 field_0x38; /* the output volume */
    /* 0x3C */ s32 field_0x3C; /* ADXT_GetStat's last result */
    /* A play time in hundredths of a second from s_loopTimes, 0 for none. */
    /* 0x40 */ s32 field_0x40;
    /* 0x44 */ ADXT m_adxt;
    /* 0x48 */ void *m_work;
    /* 0x4C */ UnkBgmList_801D6914 *field_0x4C; /* only cleared in this file */
    /* 0x50 */ Char8 m_fileName[0x20];
    /* 0x70 */ Char8 field_0x70[0x20]; /* only cleared in this file (fn_801D7394) */
};
CHECK_SIZEOF(TObjBGM, 0x90);

/* A file name with a play time of seconds * 100 + hundredths (type and member names inferred). */
struct BgmTime {
    /* 0x0 */ const char *fileName;
    /* 0x4 */ s16 seconds;
    /* 0x6 */ s16 hundredths;
};
CHECK_SIZEOF(BgmTime, 0x8);

/* Ended by a negative seconds value (name inferred). */
static BgmTime s_loopTimes[] = {
    {"sng_speedup.adx", 12, 90},
    {"sng_invncbl.adx", 20, 0},
    {"", -1, -1},
};

/* The tasks and their ADXT work areas (names inferred). */
static TObjBGM *s_bgm[2] = {0, 0};
static void *s_bgmWork[2] = {0, 0};
static TObjSERIF *s_serif[2] = {0, 0};
static void *s_serifWork[2] = {0, 0};
/* The value of lbl_8057D6A0.field_0x58.field_0x4 at fn_801D80AC's last successful load of the
 * voice archive; 6 initially and after a failed load, fn_801D83AC or fn_801D830C (name
 * inferred). */
static s32 s_loadedVoiceArchive = 6;
static const char *s_voiceFileJ = "PRS_VOICE_J.afs";
static const char *s_voiceFileE = "PRS_VOICE_E.afs";

const char *TObjBGM::s_name = "TObjBGM";
const char *TObjSERIF::s_name = "TObjSERIF";

/* The partition information of the voice archive (name inferred). */
static u8 s_voicePartition[0x2420];
/* Only fn_801D80AC writes them, storing 0 (placeholder names). */
static s8 lbl_805EF978;
static s8 lbl_805EF979;

extern "C" {

void fn_801D83AC(void) {
    ADXGC_SetupDvdFs(0);
    ADXM_SetupThrd(0);
    ADXT_Init();
    for (int i = 0; i < 2; i++) {
        s_bgmWork[i] = fn_80049B90(BGM_WORK_SIZE, 2);
    }
    for (int i = 0; i < 2; i++) {
        s_serifWork[i] = fn_80049B90(SERIF_WORK_SIZE, 2);
    }
    s_loadedVoiceArchive = 6;
}

void fn_801D830C(void) {
    for (u8 i = 0; i < 2; i++) {
        if (s_bgmWork[i]) {
            fn_80049B34(s_bgmWork[i]);
            s_bgmWork[i] = 0;
        }
    }
    for (u8 i = 0; i < 2; i++) {
        if (s_serifWork[i]) {
            fn_80049B34(s_serifWork[i]);
            s_serifWork[i] = 0;
        }
    }
    s_loadedVoiceArchive = 6;
    ADXT_Finish();
}

void fn_801D82EC(void) {
    ADXM_ExecMain();
}

void fn_801D80AC(void) {
    /* Both flags are always 0 after this, so the paths that test lbl_805EF978 for 1 (fn_801D7E10,
     * fn_801D7DA0, fn_801D7B28, fn_801D76A0, fn_801D75B0, fn_801D756C) never run. */
    lbl_805EF978 = 0;
    lbl_805EF979 = 0;
    if (s_loadedVoiceArchive != lbl_8057D6A0.field_0x58.field_0x4) {
        if (lbl_8057D6A0.field_0x38.area == AREA_JP) {
            ADXF_LoadPartitionNw(0, s_voiceFileJ, 0, s_voicePartition);
        } else {
            ADXF_LoadPartitionNw(0, s_voiceFileE, 0, s_voicePartition);
        }
        /* Busy-waits for the load; any other status keeps it waiting. */
        for (;;) {
            Sint32 stat = ADXF_GetPtStat(0);
            if (stat == ADXF_STAT_READEND) {
                s_loadedVoiceArchive = lbl_8057D6A0.field_0x58.field_0x4;
                break;
            }
            if (stat == ADXF_STAT_ERROR) {
                s_loadedVoiceArchive = 6;
                break;
            }
        }
    }
    for (s8 i = 0; i < 2; i++) {
        if (s_bgm[i]) {
            delete s_bgm[i];
            s_bgm[i] = 0;
        }
        if (s_bgmWork[i]) {
            /* The task is constructed only when operator new succeeds. On failure s_bgm[i] is null
             * and is passed to fn_8004EAC0 without a test (0x801D81D8, unlike the voice loop
             * below); fn_8004EAC0 returns true for null, so the null pointer and the work area are
             * kept.
             * When fn_8004EAC0 returns false (the constructor sets flag 0x01 when ADXT_Create
             * fails), the pointer is cleared without deleting the task, and the work area the task
             * still holds is freed. */
            s_bgm[i] =
                new TObjBGM(UnkTaskManager_8001C4F8::Instance()->GetLayer(1), i, s_bgmWork[i]);
            if (!fn_8004EAC0(s_bgm[i])) {
                s_bgm[i] = 0;
                fn_80049B34(s_bgmWork[i]);
                s_bgmWork[i] = 0;
            }
        }
    }
    for (s8 i = 0; i < 2; i++) {
        if (s_serif[i]) {
            delete s_serif[i];
            s_serif[i] = 0;
        }
        if (s_serifWork[i]) {
            /* Here a null task (failed operator new) and a false fn_8004EAC0 both clear the pointer
             * and free the work area; a task that exists is not deleted. */
            s_serif[i] = new TObjSERIF(UnkTaskManager_8001C4F8::Instance()->GetLayer(1), i,
                                       s_serifWork[i], 0);
            if (!s_serif[i] || !fn_8004EAC0(s_serif[i])) {
                s_serif[i] = 0;
                fn_80049B34(s_serifWork[i]);
                s_serifWork[i] = 0;
            }
        }
    }
}

void fn_801D7FF0(void) {
    for (u8 i = 0; i < 2; i++) {
        if (s_bgm[i]) {
            delete s_bgm[i];
            s_bgm[i] = 0;
        }
    }
    for (u8 i = 0; i < 2; i++) {
        if (s_serif[i]) {
            delete s_serif[i];
            s_serif[i] = 0;
        }
    }
}

void fn_801D7F74(void) {
    for (int i = 0; i < 2; i++) {
        if (s_bgm[i]) {
            s_bgm[i]->fn_801D7394();
        }
    }
    for (int i = 0; i < 2; i++) {
        if (s_serif[i]) {
            s_serif[i]->fn_801D6BC0();
        }
    }
}

void fn_801D7F2C(const char *name) {
    TObjBGM *bgm = s_bgm[0];
    if (bgm) {
        bgm->fn_801D7194(name);
        bgm->fn_801D71EC();
    }
}

const char *fn_801D7ED8(void) {
    TObjBGM *bgm = s_bgm[0];
    if (bgm) {
        if (strlen(bgm->m_fileName) == 0) {
            return 0;
        }
        return bgm->m_fileName;
    }
    return 0;
}

void fn_801D7EAC(void) {
    if (s_bgm[0]) {
        s_bgm[0]->fn_801D7128();
    }
}

void fn_801D7E10(const char *name) {
    TObjBGM *other = s_bgm[0];
    TObjBGM *bgm = s_bgm[1];
    if (bgm) {
        if (lbl_805EF978 == 1) {
            if (other) {
                other->fn_801D7128();
            }
            bgm->fn_801D7128();
            bgm->fn_801D7194(name);
            bgm->fn_801D71EC();
        } else {
            bgm->fn_801D7194(name);
            bgm->fn_801D71EC();
            if (other) {
                other->fn_801D7088();
            }
        }
    }
}

void fn_801D7DA0(void) {
    TObjBGM *bgm = s_bgm[1];
    TObjBGM *other = s_bgm[0];
    if (bgm) {
        if (lbl_805EF978 == 1) {
            bgm->fn_801D7128();
        } else {
            bgm->fn_801D7128();
            if (other) {
                switch (other->field_0x29) {
                case 6:
                    other->field_0x29 = 5;
                    break;
                }
            }
        }
    }
}

void fn_801D7CB8(void) {
    u8 i;
    for (i = 0; i < 2; i++) {
        if (s_bgm[i]) {
            TObjBGM *bgm = s_bgm[i];
            switch (bgm->field_0x29) {
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
                ADXT_Pause(bgm->m_adxt, 1);
                bgm->field_0x2B |= 1;
                break;
            case 1:
                bgm->field_0x2B |= 1;
                break;
            }
        }
    }
    for (i = 0; i < 2; i++) {
        if (s_serif[i]) {
            TObjSERIF *serif = s_serif[i];
            switch (serif->field_0x29) {
            case 1:
                ADXT_Pause(serif->m_adxt, 1);
                serif->field_0x2B |= 1;
                break;
            }
        }
    }
}

void fn_801D7BE0(void) {
    for (u8 i = 0; i < 2; i++) {
        if (s_bgm[i]) {
            TObjBGM *bgm = s_bgm[i];
            switch (bgm->field_0x29) {
            case 2:
            case 3:
            case 4:
            case 5:
            case 6:
                ADXT_Pause(bgm->m_adxt, 0);
                break;
            }
            bgm->field_0x2B &= ~1;
        }
    }
    for (u8 i = 0; i < 2; i++) {
        TObjSERIF *serif = s_serif[i];
        if (serif) {
            switch (serif->field_0x29) {
            case 1:
                ADXT_Pause(serif->m_adxt, 0);
                serif->field_0x2B &= ~1;
                break;
            }
        }
    }
}

void fn_801D7B28(void) {
    if (lbl_805EF978 != 1) {
        TObjBGM *bgm = s_bgm[0];
        if (bgm && s_bgm[1]) {
            switch (bgm->field_0x29) {
            case 6:
                bgm->field_0x29 = 5;
                break;
            }
            s_bgm[1]->FadeOut();
        }
    } else {
        if (s_bgm[0] && s_bgm[1]) {
            s_bgm[1]->fn_801D7128();
            fn_801D76A0();
        }
    }
}

int fn_801D7B0C(void) {
    if (s_bgm[0] == 0) {
        return -1;
    } else {
        return s_bgm[0]->field_0x3C;
    }
}

int fn_801D7A50(int fid, int priority, int id) {
    int index = fn_801D78C4(id, priority);
    if (index >= 0) {
        s_serif[index]->Stop();
        s_serif[index]->Play(fid, priority, id);
        return index;
    }
    return -1;
}

/* Compare the playing voice with a proposed replacement (name inferred). Priority 3
 * cannot be interrupted, and a nonpositive priority always gives way. */
static inline bool CanReplace(s8 playing, s8 priority) {
    if (playing == 3) {
        return false;
    }
    if (playing <= 0) {
        return true;
    }
    return playing < priority;
}

/* Matching workaround: the two scans share the task pointer. Separate loop locals swap
 * r7 and r8 in the first scan. The const priority bytes keep the sign extensions, and only
 * the second scan compares the results with true. Plain conditions there lose two words.
 * Revisit when the original priority comparison is known. */
int fn_801D78C4(int id, s8 priority) {
    TObjSERIF *serif;
    if (id >= 0) {
        for (int i = 0; i < 2; i++) {
            serif = s_serif[i];
            if (serif && serif->field_0x30 == id) {
                const s8 playing = serif->field_0x2A;
                if (CanReplace(playing, priority)) {
                    return i;
                }
                return -1;
            }
        }
    }
    int found = -1;
    for (int i = 0; i < 2; i++) {
        serif = s_serif[i];
        if (serif) {
            if (serif->field_0x29 != 1) {
                return i;
            }
            const s8 playing = serif->field_0x2A;
            if (CanReplace(playing, priority) == true) {
                if (found < 0) {
                    found = i;
                } else {
                    const s8 other = s_serif[found]->field_0x2A;
                    if (CanReplace(playing, other) == true) {
                        found = i;
                    }
                }
            }
        }
    }
    return found;
}

void fn_801D7830(int fid) {
    TObjSERIF *serif;
    for (int i = 0; i < 2; i++) {
        serif = s_serif[i];
        if (serif && fid == serif->field_0x2C) {
            serif->Stop();
        }
    }
}

void fn_801D77AC(void) {
    TObjSERIF *serif;
    for (int i = 0; i < 2; i++) {
        serif = s_serif[i];
        if (serif) {
            serif->Stop();
        }
    }
}

void fn_801D76A0(void) {
    if (lbl_805EF978 == 1) {
        /* lbl_805EF979 is not range-checked (0x801D76BC-0x801D76CC; valid indices 0 and 1). */
        s8 index = lbl_805EF979;
        TObjBGM *bgm = s_bgm[index];
        TObjBGM *other = s_bgm[~index & 1];
        if (bgm) {
            bgm->fn_801D7128();
            bgm->fn_801D7194(strlen(bgm->field_0x70) == 0 ? 0 : bgm->field_0x70);
            bgm->fn_801D71EC();
        }
        if (other) {
            other->fn_801D7128();
            other->fn_801D7194(strlen(other->field_0x70) == 0 ? 0 : other->field_0x70);
            other->fn_801D71EC();
            other->Silence();
        }
    }
}

void fn_801D763C(int mono) {
    TObjBGM *bgm = s_bgm[0];
    fn_801D7EAC();
    fn_801D7DA0();
    fn_801D77AC();
    switch (mono) {
    case 1:
        ADXT_SetOutputMono(1);
        break;
    default:
        ADXT_SetOutputMono(0);
        break;
    }
    if (bgm) {
        fn_801D80AC();
    }
}

void fn_801D75B0(const char *name) {
    TObjBGM *bgm = s_bgm[1];
    TObjBGM *other = s_bgm[0];
    if (bgm) {
        if (lbl_805EF978 == 1) {
            if (other) {
                other->fn_801D7128();
            }
            bgm->fn_801D7128();
            bgm->fn_801D7194(name);
            bgm->fn_801D71EC();
        } else {
            bgm->fn_801D7194(name);
            bgm->fn_801D71EC();
        }
    }
}

void fn_801D756C(void) {
    TObjBGM *bgm = s_bgm[1];
    if (bgm) {
        /* Original behaviour: both branches stop the task. */
        if (lbl_805EF978 == 1) {
            bgm->fn_801D7128();
        } else {
            bgm->fn_801D7128();
        }
    }
}

void fn_801D7544(int volume) {
    if (s_bgm[0]) {
        s_bgm[0]->field_0x34 = volume;
    }
    if (s_bgm[1]) {
        s_bgm[1]->field_0x34 = volume;
    }
}

void fn_801D7500(void) {
    int volume = -100;
    if (lbl_8057D6A0.field_0x78.mode == 1) {
        volume = -150;
    }
    if (s_bgm[0]) {
        s_bgm[0]->field_0x34 = volume;
    }
    if (s_bgm[1]) {
        s_bgm[1]->field_0x34 = volume;
    }
}
}

TObjBGM::TObjBGM(Task *parent, s8 index, void *work) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    m_work = work;
    field_0x4C = 0;
    m_adxt = ADXT_Create(2, m_work, BGM_WORK_SIZE);
    /* On failure the task only sets flag 0x01 (which fn_8004EAC0 tests): field_0x28 and the
     * state that fn_801D7394 sets stay unset. */
    if (m_adxt == 0) {
        Finish();
        return;
    }
    field_0x28 = index;
    fn_801D7394();
}

void TObjBGM::fn_801D7394() {
    fn_801D7128();
    if (field_0x4C) {
        fn_801D6A4C(field_0x4C);
        field_0x4C = 0;
    }
    field_0x29 = 0;
    field_0x2A = 0;
    field_0x2B = 0;
    field_0x2C = 0;
    field_0x30 = 0;
    field_0x40 = 0;
    if (lbl_8057D6A0.field_0x78.mode == 1) {
        field_0x34 = -150;
        field_0x38 = -150;
    } else {
        field_0x34 = -100;
        field_0x38 = -100;
    }
    field_0x3C = -1;
    ClearFileName();
    memset(field_0x70, 0, sizeof(field_0x70));
    ADXT_SetOutVol(m_adxt, field_0x38);
}

TObjBGM::~TObjBGM() {
    fn_801D7128();
    if (field_0x4C) {
        fn_801D6A4C(field_0x4C);
    }
    if (m_adxt) {
        ADXT_Destroy(m_adxt);
    }
    /* field_0x28 is not range-checked (0x801D7348-0x801D7364; valid indices 0 and 1). The
     * constructor sets it only when ADXT_Create succeeded, and fn_801D7128 above is called on the
     * handle without a null test. */
    s_bgm[field_0x28] = 0;
}

inline s32 TObjBGM::GetLoopTime() {
    for (BgmTime *entry = s_loopTimes; entry->seconds >= 0; entry++) {
        if (strcmp(entry->fileName, m_fileName) == 0) {
            return entry->seconds * 100 + entry->hundredths;
        }
    }
    return 0;
}

void TObjBGM::fn_801D71EC() {
    if (field_0x2A != 2 && strlen(m_fileName) == 0) {
        return;
    }
    switch (field_0x3C) {
    case ADXT_STAT_STOP:
    case ADXT_STAT_PLAYEND:
        break;
    default:
        fn_801D7128();
        break;
    }
    field_0x29 = 1;
    field_0x2C = 2;
    field_0x40 = GetLoopTime();
    ADXT adxt = m_adxt;
    ADXT_SetOutVol(adxt, field_0x34);
    ADXT_Pause(adxt, 1);
    if (field_0x2A == 2 && field_0x4C) {
        field_0x4C->fn_801D69B4();
    } else {
        ADXT_StartFname(adxt, m_fileName);
    }
    field_0x38 = field_0x34;
}

bool TObjBGM::fn_801D7194(const char *name) {
    if (!name) {
        return false;
    }
    ClearFileName();
    strcpy(m_fileName, name);
    return true;
}

void TObjBGM::fn_801D7128() {
    ADXT_Stop(m_adxt);
    ADXT_Pause(m_adxt, 0);
    if (field_0x4C) {
        field_0x4C->Reset();
    }
    field_0x29 = 0;
    field_0x2B &= ~1;
}

void TObjBGM::fn_801D7088() {
    switch (field_0x29) {
    case 1:
        Silence();
        break;
    case 2:
    case 3:
    case 5:
        field_0x29 = 6;
        break;
    }
}

/* States: 0 stopped, 1 starting (waits field_0x2C frames, then resumes), 2 playing, 3 and 5
 * fading in to the target volume, 4 fading out and stopping, 6 fading out without stopping. In
 * states 3 to 6 field_0x38 receives the volume read before each step, and the final value when the
 * fade ends. */
void TObjBGM::Update(float) {
    ADXT adxt = m_adxt;
    switch (field_0x29) {
    case 0:
        break;
    case 1:
        if (!(field_0x2B & 1)) {
            if (field_0x2C-- <= 0) {
                ADXT_Pause(adxt, 0);
                if (field_0x2A == 2) {
                    if (field_0x4C) {
                        field_0x4C->UpdateSampleCount();
                    }
                }
                field_0x29 = 2;
            }
        }
        field_0x3C = ADXT_GetStat(m_adxt);
        if (field_0x3C == ADXT_STAT_ERROR) {
            fn_801D7128();
            ADXT_ClearErrCode(m_adxt);
        }
        break;
    case 2:
        if (field_0x2B & 1) {
            break;
        }
        if (field_0x40 > 0 && ADXT_GetTimeReal(adxt) >= field_0x40 && field_0x28 == 1) {
            if (field_0x2A == 1) {
                fn_801D7128();
                fn_801D76A0();
            } else {
                fn_801D7B28();
            }
        }
        if (field_0x2A == 2 && field_0x4C) {
            field_0x4C->fn_801D6914();
        }
        if (field_0x3C == ADXT_STAT_STOP || field_0x3C == ADXT_STAT_PLAYEND) {
            field_0x29 = 0;
            if (field_0x28 == 1) {
                if (field_0x2A == 1) {
                    fn_801D76A0();
                } else {
                    fn_801D7B28();
                }
            }
        }
        break;
    case 3:
        if (!(field_0x2B & 1)) {
            s32 volume = ADXT_GetOutVol(adxt);
            if (volume + 8 <= field_0x34) {
                ADXT_SetOutVol(adxt, volume + 8);
                field_0x38 = volume;
            } else {
                ADXT_SetOutVol(adxt, field_0x34);
                field_0x38 = field_0x34;
                field_0x29 = 2;
            }
        }
        break;
    case 5:
        if (!(field_0x2B & 1)) {
            if (field_0x2A == 2 && field_0x4C) {
                field_0x4C->fn_801D6914();
            }
            s32 volume = ADXT_GetOutVol(adxt);
            /* Original behaviour: tests a step of 8 but steps by 16. */
            if (volume + 8 <= field_0x34) {
                ADXT_SetOutVol(adxt, volume + 16);
                field_0x38 = volume;
            } else {
                ADXT_SetOutVol(adxt, field_0x34);
                field_0x38 = field_0x34;
                field_0x29 = 2;
            }
        }
        break;
    case 4:
        if (!(field_0x2B & 1)) {
            if (field_0x2A == 2 && field_0x4C) {
                field_0x4C->fn_801D6914();
            }
            s32 volume = ADXT_GetOutVol(m_adxt);
            /* Original behaviour: tests volume + 8 against the floor, not volume - 8. */
            if (volume + 8 > -999) {
                ADXT_SetOutVol(adxt, volume - 8);
                field_0x38 = volume;
            } else {
                ADXT_SetOutVol(adxt, -999);
                field_0x38 = -999;
                fn_801D7128();
            }
        }
        break;
    case 6:
        if (!(field_0x2B & 1)) {
            if (field_0x2A == 2 && field_0x4C) {
                field_0x4C->fn_801D6914();
            }
            /* Original behaviour: tests the paused bit again, and tests the counter both before
             * and after the decrement (0x801D6FF4 and 0x801D7010). */
            if (field_0x2A == 1 && !(field_0x2B & 1) && field_0x2C >= 0) {
                if (field_0x2C-- <= 0 && field_0x2C <= 0) {
                    ADXT_Pause(adxt, 0);
                    field_0x2C = -1;
                }
            }
            s32 volume = ADXT_GetOutVol(m_adxt);
            /* Original behaviour: tests a step of 8 but steps by 5; at the floor the state stays
             * 6 and the handle's volume is left as it is. */
            if (volume + 8 > -999) {
                ADXT_SetOutVol(adxt, volume - 5);
                field_0x38 = volume;
            } else {
                field_0x38 = -999;
            }
        }
        break;
    }
    field_0x3C = ADXT_GetStat(m_adxt);
    field_0x30 = 0;
}

TObjSERIF::TObjSERIF(Task *parent, s8 index, void *work, void *arg4) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
    m_work = work;
    field_0x44 = arg4;
    m_adxt = ADXT_Create(1, m_work, SERIF_WORK_SIZE);
    /* On failure the task only sets flag 0x01 (which fn_8004EAC0 tests): field_0x28 and the
     * state that fn_801D6BC0 sets stay unset. */
    if (m_adxt == 0) {
        Finish();
        return;
    }
    field_0x28 = index;
    fn_801D6BC0();
}

void TObjSERIF::fn_801D6BC0() {
    Stop();
    field_0x29 = 0;
    field_0x2A = -1;
    field_0x2C = -1;
    field_0x30 = -1;
    field_0x34 = -1;
    field_0x38 = -40;
    field_0x2B = 0;
    ADXT_SetOutVol(m_adxt, field_0x38);
}

TObjSERIF::~TObjSERIF() {
    Stop();
    if (m_adxt) {
        ADXT_Destroy(m_adxt);
    }
    /* field_0x28 is not range-checked (0x801D6B74-0x801D6B90; valid indices 0 and 1). The
     * constructor sets it only when ADXT_Create succeeded, and ADXT_Stop above is called on the
     * handle without a null test. */
    s_serif[field_0x28] = 0;
}

void TObjSERIF::Update(float) {
    switch (field_0x29) {
    case 0:
        field_0x34 = ADXT_GetStat(m_adxt);
        break;
    case 1:
        field_0x34 = ADXT_GetStat(m_adxt);
        if (field_0x34 == ADXT_STAT_STOP || field_0x34 == ADXT_STAT_PLAYEND) {
            field_0x2C = -1;
            field_0x30 = -1;
            field_0x2A = -1;
            field_0x29 = 0;
        }
        break;
    }
}

void fn_801D6A4C(UnkBgmList_801D6914 *list) {
    delete list;
}

void UnkBgmList_801D6914::fn_801D69B4() {
    s8 next = field_0x1;
    if (next >= 0 && next <= 8) {
        if (field_0x0 < 0) {
            field_0x0 = next;
        }
        /* Original behaviour: stores field_0x1 back unchanged. */
        field_0x1 = next;
    }
    /* field_0x0 is only tested for a negative value here: an index set elsewhere must be at most
     * 8. */
    if (field_0x0 >= 0) {
        ADXT_EntryFname(field_0x8, field_0xC[field_0x0]);
        ADXT_SetSeamlessLp(field_0x8, 0);
        ADXT_StartSeamless(field_0x8);
        UpdateSampleCount();
    }
}

void UnkBgmList_801D6914::fn_801D6914() {
    if (ADXT_GetNumFiles(field_0x8) == 0) {
        Sint32 decoded = ADXT_GetDecNumSmpl(field_0x8);
        UpdateSampleCount();
        if (field_0x4 - decoded < 32000) {
            if (field_0x0 != field_0x1) {
                field_0x0 = field_0x1;
            }
            /* Only the lower bound is tested (0x801D697C-0x801D6994): field_0x1 must hold a valid
             * index (fn_801D69B4 accepts 0 through 8). */
            if (field_0x0 >= 0) {
                ADXT_EntryFname(field_0x8, field_0xC[field_0x0]);
            }
        }
    }
}
