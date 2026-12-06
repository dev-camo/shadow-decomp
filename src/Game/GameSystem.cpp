/* GameSystem (class name from RTTI; file name inferred from it): the base of the game's modes,
 * the set-up and shutdown of the game's systems (fn_801E2234 and fn_801E21E4) and the frame step
 * with its frame timing (fn_801E1EB8 and fn_801E1BD4). */
#include "Game/GameSystem.h"
#include <cstring>
#include "Game/AudioLoopManagerTask.h"
#include "Game/AudioManagerTask.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/DeltaMorphAnimManagerTask.h"
#include "Game/EffectManagerPJS.h"
#include "Game/EffectSystemUSA.h"
#include "Game/PJSLauncher.h"
#include "Game/Singleton.h"
#include "Game/TGameDefaultParam.h"
#include "Game/TMovieManager.h"
#include "Game/TPauseManager.h"
#include "Game/Task.h"
#include "Game/TextureUVAnimManagerTask.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkLayer_8004DFB0.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkObject_8003F8D4.h"
#include "Game/UnkRegistry_8010A458.h"
#include "Game/UnkRegistry_801DE414.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkTaskGroup_801D0A78.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80051A94.h"
#include "Game/fn_80305BE8.h"
#include "Game/fn_804157E8_motion_control.h"
#include "CRI/mwsfd.h"
#include "layout_check.h"
#include "rw/rpuvanim.h"
#include "rw/rt2d.h"
#include "rw/rwcore.h"
#include <dolphin/card.h>

/* The tasks that fn_801E2234 creates (class names from RTTI). Only their Task base and the
 * constructors that fn_801E2234 calls are represented; the sizes are the ones it allocates. */
class GamePeripheralTask : public Task {
  public:
    GamePeripheralTask(Task *parent);
};
CHECK_SIZEOF(GamePeripheralTask, 0x28);

class TDestroyManager : public Task {
  public:
    TDestroyManager(Task *parent);

    /* 0x28 */ u8 field_0x28[0x38 - 0x28];
};
CHECK_SIZEOF(TDestroyManager, 0x38);

class NowLoading : public Task {
  public:
    NowLoading(Task *parent);

    /* 0x28 */ u8 field_0x28[0x38 - 0x28];
};
CHECK_SIZEOF(NowLoading, 0x38);

class ResourceManagerTask : public Task {
  public:
    ResourceManagerTask(Task *parent);
};
CHECK_SIZEOF(ResourceManagerTask, 0x28);

namespace SonicteamUSA {
namespace System {

/* Its constructor takes the task of layer 0 as its own parent. */
class DebugDisp : public Task {
  public:
    DebugDisp();

    /* 0x28 */ u8 field_0x28[0x38 - 0x28];
};
CHECK_SIZEOF(DebugDisp, 0x38);

} // namespace System
} // namespace SonicteamUSA

/* An 8-byte object (placeholder name, after its constructor, which clears the first word).
 * fn_801E5860 and fn_801E590C create the next GameSystem from it; fn_801E590C takes the kind of
 * GameSystem to create (parameter meaning inferred from its switch). */
class UnkObject_801E59B8 {
  public:
    UnkObject_801E59B8();

    /* 0x0 */ s32 field_0x0;
    /* 0x4 */ u8 field_0x4[0x8 - 0x4];
};
CHECK_SIZEOF(UnkObject_801E59B8, 0x8);

/* A 0x10-byte object (placeholder name, after its constructor): a 0x400-byte array allocated by
 * the constructor and released by the destructor, a word that the constructor clears and a
 * thread queue that fn_8035947C wakes up. */
class UnkObject_80359424 {
  public:
    UnkObject_80359424();
    ~UnkObject_80359424();

    /* 0x0 */ u8 field_0x0[0x10];
};
CHECK_SIZEOF(UnkObject_80359424, 0x10);

/* The object that fn_802BE410 works on (placeholder name, after its constructor). In USA
 * (GUPE8P) it holds a Chao::CSD::CProject, so it has a destructor; in Japan (GUPJ8P) and PAL
 * (GUPP8P) the constructor only stores a float at 0x4 and clears the word at 0x8, and the object
 * is 0xC bytes with no destructor. */
class UnkObject_802BE4C0 {
  public:
    UnkObject_802BE4C0();

    /* 0x0 */ u8 field_0x0[0x4];
    /* 0x4 */ float field_0x4;
#if defined(VERSION_GUPE8P)
    /* 0x8 */ Chao::CSD::CProject field_0x8;
#else
    /* 0x8 */ u32 field_0x8;
#endif
};
#if defined(VERSION_GUPE8P)
CHECK_SIZEOF(UnkObject_802BE4C0, 0x54);
#else
CHECK_SIZEOF(UnkObject_802BE4C0, 0xC);
#endif

/* The names of the game's files and the index that fn_801E2718 searches them with (USA (GUPE8P)
 * .data 0x8053E530, .sdata2 0x805F6498 and .bss 0x80583AF8; names and defining file unknown).
 * lbl_8053E530 holds g_unk805F6498 upper-case paths with their first letters in ascending
 * order. Once UnkFileIndex_801E2878 is constructed, lbl_80583AF8[n] is the index of the first
 * path that starts with the letter 'A' + n or a later one, and lbl_80583AF8[26] is the number of
 * paths. */
extern const char *lbl_8053E530[];
extern const int g_unk805F6498;
extern int lbl_80583AF8[27];

extern "C" {
void fn_800436FC(void);
void fn_8003723C(void);
void fn_8003727C(Task *task, bool arg1);
void fn_80044148(void);
void fn_8004414C(Task *task, Task *level);
void fn_80045220(UnkFileManager_800371D8 *manager, Task *task);
void fn_80045A00(void);
void fn_8004EA40(void);
void fn_8004EA88(int *arg0);
void fn_800AD3A8(int arg0);
void fn_800CBB10(UnkGlobal_8057D6A0 *global);
void fn_80170234(void);
void *fn_80177F38(void);
void fn_801E59C4(void);
void fn_801E5860(UnkObject_801E59B8 *object);
void fn_801E590C(UnkObject_801E59B8 *object, int kind);
/* fn_80203A10 and fn_80336FF8 take the start of a record inside lbl_8057D6A0 whose type is not
 * recovered, so the parameter stays opaque (fn_801E1BD4 is the only caller in this build).
 * fn_80203A10's record starts at field_0xC and reaches its offset 0x20 (global 0xC-0x2F): it stores
 * its count in the first word, raises it to at least 1 and stores the products of its time and the
 * floats at record 0x10 and 0x18 in the floats at 0xC, 0x14, 0x1C and 0x20. fn_80336FF8's record
 * starts at field_0x88 and reaches its offset 0x18 (global 0x88-0xA3): it adds 1 to the first word
 * and, when its flag is false, to the next two as well, and updates the floats at record 0xC to
 * 0x18 (behaviour from their bodies). The global declares those members one by one. */
void fn_80203A10(void *record, int count, float time);
void fn_802BE410(UnkObject_802BE4C0 *object);
void fn_802BEBE0(int arg0);
void fn_802E59A0(UnkManager_80117514 *manager);
void fn_8032BB78(bool arg0);
void fn_80336FF8(void *record, u8 flag);
void fn_80349F24(UnkObject_80051734 *object);
void fn_80349F28(UnkObject_80051734 *object);
void fn_8034B4F4(void *object);
void fn_803563C0(void);
void fn_8035947C(UnkObject_80359424 *object);
void fn_8042A5E0(Effect::System::EffectSystem *system);

void fn_801E1BD4(void);
bool fn_801E1EB8(void);
bool fn_801E21E4(void);
bool fn_801E2234(void);
}

/* The task of layer 0, stored by fn_801E2234 (USA (GUPE8P) .sbss 0x805EE190; name and defining
 * file unknown). */
extern Task *lbl_805EE190;
/* A copy of the unclamped frame time, stored by fn_801E1EB8 (USA (GUPE8P) .sbss 0x805EE1A8; name
 * and defining file unknown). */
extern float lbl_805EE1A8;
/* The task system's flag that fn_801EB358 clears and fn_801EB364 sets (Game/Task.h). */
extern u8 lbl_805EE1DC;

GameSystem *g_unk805EF9A8;
/* Whether the current GameSystem's UnkSlot1 has returned true (name inferred). */
static u8 l_started;
/* The time of the last frame in seconds: a whole number of frame periods, or l_fixedFrameTime
 * when that is above 0, limited to the range from one period to field_0x34 of lbl_8057D6A0
 * periods (name inferred). */
static float l_frameTime;
/* The time between the last two frames in seconds, as measured (name inferred). */
static float l_measuredFrameTime;
/* A frame time in seconds that replaces the measured ones while it is above 0; the constructor
 * of GameSystem stores 0 (name inferred). */
static float l_fixedFrameTime;

/* Definitions are in reverse address order for MWCC's -inline deferred emission. */

GameSystem::GameSystem() {
    g_unk805EF9A8 = this;
    l_started = false;
    l_fixedFrameTime = 0.0f;
}

GameSystem::~GameSystem() {
    g_unk805EF9A8 = 0;
    l_started = false;
}

/* The index of the game's file names by first letter (placeholder name, after the function that
 * constructs the only one). The object is empty: the constructor fills lbl_80583AF8. */
class UnkFileIndex_801E2878 {
  public:
    UnkFileIndex_801E2878() {
        memset(lbl_80583AF8, 0xFF, sizeof(lbl_80583AF8));

        for (int i = g_unk805F6498 - 1; i >= 0; i--) {
            char letter = lbl_8053E530[i][0];

            if (letter >= 'A' && letter <= 'Z') {
                lbl_80583AF8[letter - 'A'] = i;
            }
        }

        lbl_80583AF8[26] = g_unk805F6498;

        /* A letter that no path starts with takes the next letter's index. */
        for (int i = 25; i >= 0; i--) {
            if (lbl_80583AF8[i] < 0) {
                lbl_80583AF8[i] = lbl_80583AF8[i + 1];
            }
        }
    }
};

/* Returns whether path is one of the game's files. It copies at most 0x80 characters of path
 * into a 0x80-byte buffer, with lower-case letters made upper-case and '\\' replaced by '/', and
 * compares the copy with the paths of lbl_8053E530 that start with the same letter. Original
 * behaviour: a path of 0x80 characters or more leaves the copy without a terminator for strcmp.
 * For a path that starts below 'A' it searches the paths before lbl_80583AF8[1], and it does not
 * check that the first character is at most 'Z'. fn_801E2234 installs it in the file manager
 * (fn_800371D8). */
extern "C" inline bool fn_801E2718(const char *path) {
    char name[0x80];
    for (int i = 0; i < 0x80; i++) {
        if (path[i] >= 'a' && path[i] <= 'z') {
            name[i] = path[i] - 0x20;
        } else if (path[i] == '\\') {
            name[i] = '/';
        } else {
            name[i] = path[i];
        }

        if (name[i] == '\0') {
            break;
        }
    }

    int first;
    int last;

    if (name[0] < 'A') {
        first = 0;
        last = lbl_80583AF8[1];
    } else {
        first = lbl_80583AF8[name[0] - 'A'];
        last = lbl_80583AF8[name[0] - 'A' + 1];
    }

    if (first == -1) {
        return false;
    }

    for (int i = first; i < last; i++) {
        if (strcmp(lbl_8053E530[i], name) == 0) {
            return true;
        }
    }

    return false;
}

/* Stores the current video mode's size, depth, refresh rate and flag bits in lbl_8057D6A0 (see
 * the members' comments); does nothing when there is no current mode. The helper and its name are
 * inferred: fn_801E2234 and fn_801E1EB8 both contain this code, and writing it out in each gives
 * the same bytes. */
static inline void UpdateVideoMode() {
    UnkGlobal_8057D6A0 *global = &lbl_8057D6A0;
    int mode = fn_80485E70();

    if (mode >= 0) {
        RwVideoMode info;

        fn_80485DE4(&info, mode);
        global->field_0x44 = info.width;
        global->field_0x48 = info.height;
        global->field_0x4C = info.depth;
        global->field_0x50 = info.refRate;

        if (info.refRate == 0) {
            if (fn_80305BE8()) {
                global->field_0x50 = 50;
            } else {
                global->field_0x50 = 60;
            }
        }

        global->field_0x54 = info.flags & 0x1;
        global->field_0x56 = (info.flags & 0x300) != 0;
        global->field_0x57 = (info.flags >> 2) & 0x1;
    }
}

/* Sets up the game's systems, tasks and singletons once at start-up and returns true. */
bool fn_801E2234(void) {
    UpdateVideoMode();
    Sonicteam::System::Singleton<UnkObject_80359424,
                                 Sonicteam::System::CreateStatic<UnkObject_80359424> >::Instance();

    int arg = 0x70000;

    fn_8004EA88(&arg);
    fn_80045A00();
    fn_8001C4F8();
    fn_80046178();
    fn_802E59A0(Sonicteam::System::Singleton<
                UnkManager_80117514,
                Sonicteam::System::CreateStatic<UnkManager_80117514> >::Instance());
    fn_80045220(fn_800371D8(), fn_801EB304(fn_8001C4F8(), 0));
    fn_800CBAA4()->fn_801E0258();
    fn_800CBAA4()->fn_801E0194("nukkoro.inf");
    fn_800CBAA4()->fn_801E0194("nukkoro2.inf");
    Sonicteam::System::Singleton<
        UnkFileIndex_801E2878, Sonicteam::System::CreateStatic<UnkFileIndex_801E2878> >::Instance();

    UnkFileManager_800371D8 *file_manager = fn_800371D8();

    file_manager->field_0x4 = fn_801E2718;
    fn_800CBB10(&lbl_8057D6A0);
    lbl_805EE190 = fn_801EB304(fn_8001C4F8(), 0);
    fn_80349F28(fn_80051734());
    new GamePeripheralTask(fn_801EB304(fn_8001C4F8(), 0));
    fn_803563C0();
    fn_8034B4F4(fn_80177F38());
    fn_801D0AD8();
    fn_801D6858(fn_80053164());
    new AudioManagerTask(fn_801EB304(fn_8001C4F8(), 1));
    new AudioLoopManagerTask(fn_801EB304(fn_8001C4F8(), 1));
    new TDestroyManager(fn_801EB304(fn_8001C4F8(), 0));
    fn_801D6644(fn_80053164());
    fn_801D656C(fn_80053164());

    if (lbl_8057D6A0.field_0x50 == 50) {
        fn_8003727C(fn_801EB304(fn_8001C4F8(), 3), true);
    } else {
        fn_8003727C(fn_801EB304(fn_8001C4F8(), 3), false);
    }

    fn_801E590C(
        Sonicteam::System::Singleton<
            UnkObject_801E59B8, Sonicteam::System::CreateStatic<UnkObject_801E59B8> >::Instance(),
        1);
    fn_8003F8D4();
    fn_802BE410(
        Sonicteam::System::Singleton<
            UnkObject_802BE4C0, Sonicteam::System::CreateStatic<UnkObject_802BE4C0> >::Instance());
    new NowLoading(fn_801EB304(fn_8001C4F8(), 0));
    fn_802BEBE0(-1);
    fn_801E3F24();
    fn_80170234();

    UnkResourceManager_800122D4 *resource_manager = fn_800122D4();

    resource_manager->field_0x14 = 0x17;
    new ResourceManagerTask(fn_801EB304(fn_8001C4F8(), 0));
    new SonicteamUSA::System::DebugDisp;
    fn_8003A840();
    fn_8004414C(fn_801EB304(fn_8001C4F8(), 0), fn_80046178()->m_levels[15]);
    fn_8010A458();
    new TextureUVAnimManagerTask(fn_801EB304(fn_8001C4F8(), 0));
    fn_80130B2C();
    fn_801DDEF0();
    fn_800AD3A8(14);
    fn_801D2DE8(0);
    fn_8042A5E0(new Effect::PJS::EffectSystemPJS);
    Sonicteam::System::Singleton<
        Effect::PJS::EffectManagerPJS,
        Sonicteam::System::CreateStatic<Effect::PJS::EffectManagerPJS> >::Instance();
    fn_80474258(fn_8000DCC0()->field_0x0);
    fn_801E59C4();
    CARDInit();
#if !defined(VERSION_GUPE8P)
    /* Japan (GUPJ8P) and PAL (GUPP8P) only: adds 0x100 new entries to the list of UV animation
     * dictionaries. */
    fn_8047DEA0(lbl_8056D748.dictionaries, 0x100, rwMEMHINTDUR_EVENT | lbl_8056D748.dictChunkType);
#endif
    return true;
}

/* Shuts the game's systems down and returns true. */
bool fn_801E21E4(void) {
    fn_804743AC();
    fn_8003723C();
    fn_80044148();
    fn_801D654C(fn_80053164());
    fn_801D658C(fn_80053164());
    fn_801D6760(fn_80053164());
    fn_80349F24(fn_80051734());
    fn_8004EA40();
    return true;
}

/* Runs one frame and returns true, or false while the current GameSystem's UnkSlot1 still returns
 * false. Until UnkSlot1 has returned true, a call only tries it again and, on success, updates
 * the tasks. Afterwards each call measures the frame time, updates the tasks and the pause
 * manager and asks UnkSlot2 whether the GameSystem has ended; when it has, the GameSystem is
 * deleted, the tasks are updated three more times and fn_801E5860 creates the next one.
 *
 * g_unk805EF9A8 is used without a null test, so a live current GameSystem must exist before the
 * first call (fn_801E2234 has fn_801E590C create it).
 *
 * Original behaviour: when UnkSlot3 returns false, the function loops forever. */
bool fn_801E1EB8(void) {
    fn_8032BB78(lbl_8057D6A0.field_0x82 == 0);
    lbl_8057D6A0.field_0x82 = 1;

    if (!l_started) {
        if (!g_unk805EF9A8->UnkSlot1()) {
            return false;
        }

        fn_801EB370(fn_8001C4F8(), l_frameTime);
        l_started = true;
        return true;
    }

    UpdateVideoMode();
    fn_8035947C(
        Sonicteam::System::Singleton<
            UnkObject_80359424, Sonicteam::System::CreateStatic<UnkObject_80359424> >::Instance());
    fn_801E1BD4();
    lbl_805EE1A8 = l_measuredFrameTime;
    Chao::CSD::fn_803649F8(l_frameTime);

    int frames = lbl_8057D6A0.field_0xC;

    if (frames > lbl_8057D6A0.field_0x34) {
        frames = lbl_8057D6A0.field_0x34;
    }

    fn_804157E8(60.0f / static_cast<float>(lbl_8057D6A0.field_0x50) * static_cast<float>(frames));
    fn_801EB370(fn_8001C4F8(), l_frameTime);
    fn_801E3EC4(lbl_805EF9F4);

    if (g_unk805EF9A8->UnkSlot2()) {
        if (!g_unk805EF9A8->UnkSlot3()) {
            for (;;) {
            }
        }

        delete g_unk805EF9A8;
        g_unk805EF9A8 = 0;
        fn_801EB370(fn_8001C4F8(), l_frameTime);
        fn_801EB370(fn_8001C4F8(), l_frameTime);
        fn_801EB370(fn_8001C4F8(), l_frameTime);
        fn_800436FC();
        fn_801E5860(Sonicteam::System::Singleton<
                    UnkObject_801E59B8,
                    Sonicteam::System::CreateStatic<UnkObject_801E59B8> >::Instance());

        TPauseManager *pause = fn_800BADE8();

        fn_801E2F28(pause);
        fn_801E2EDC(pause);
        pause->field_0x30 = 0;
        return true;
    }

    return true;
}

/* Returns time rounded up to a whole number of periods. The helper and its name are inferred:
 * fn_801E1BD4 contains this code three times, and writing it out gives the same bytes. */
static inline u64 RoundUpToPeriod(u64 time, int period) {
    return (time + period - 1) / period * period;
}

/* Measures the frame time. The frame period in microseconds is 1000000 divided by the refresh
 * rate (field_0x50 of lbl_8057D6A0), truncated. Unless field_0x14 is set, the function first
 * waits until field_0x10 periods separate the current time, rounded up to a period, from the
 * previous frame's time rounded up the same way. It stores that difference in l_frameTime and the
 * time since the previous call in l_measuredFrameTime, both in seconds, and replaces both with
 * l_fixedFrameTime when that is above 0. l_frameTime is then limited to the range from one period
 * to field_0x34 periods and passed to fn_80203A10 with the number of periods of the difference.
 * The first call takes the current time as the previous frame's time. field_0x50 must hold a
 * valid refresh rate before the first call (above 0 and small enough to give a period of at least
 * 1): the period is computed from 1 / field_0x50 and then used as an integer divisor, and
 * UpdateVideoMode leaves field_0x50 as it is when there is no current video mode. */
void fn_801E1BD4(void) {
    /* Set until the first call has taken the current time as the previous frame's. */
    static bool first = true;
    static u64 last_time;
    u64 now;

    int period =
        static_cast<int>(1000000.0f * (1.0f / static_cast<float>(lbl_8057D6A0.field_0x50)));
    float min_time = 0.000001f * static_cast<float>(period);
    float max_time = min_time * static_cast<float>(lbl_8057D6A0.field_0x34);

    if (first) {
        last_time = fn_80051A94();
        first = false;
    }

    u64 start = RoundUpToPeriod(last_time, period);
    now = fn_80051A94();
    u64 elapsed = RoundUpToPeriod(now, period) - start;

    if (lbl_805EE0B0 != 0) {
        fn_8040305C();
    }

    if (!lbl_8057D6A0.field_0x14) {
        while (elapsed < lbl_8057D6A0.field_0x10 * period) {
            now = fn_80051A94();
            elapsed = RoundUpToPeriod(now, period) - start;
        }
    }

    l_frameTime = 0.000001f * static_cast<float>(elapsed);
    l_measuredFrameTime = 0.000001f * static_cast<float>(now - last_time);
    last_time = now;

    if (l_fixedFrameTime > 0.0f) {
        l_frameTime = l_fixedFrameTime;
        l_measuredFrameTime = l_fixedFrameTime;
    }

    if (l_frameTime > max_time) {
        l_frameTime = max_time;
    } else if (l_frameTime < min_time) {
        l_frameTime = min_time;
    }

    fn_80203A10(&lbl_8057D6A0.field_0xC, elapsed / period, l_frameTime);
    fn_80336FF8(&lbl_8057D6A0.field_0x88, lbl_805EE1DC);
}
