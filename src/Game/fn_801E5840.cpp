/* The second part of the game-data code (USA (GUPE8P) 0x801E5840 to 0x801E7094; the original
 * file name is unknown): UnkObject_801E59B8, which creates the next GameSystem, the start-up
 * function fn_801E59C4 that calls the game's singleton accessors, and the out-of-line copies
 * of the accessors, destructors and container functions that fn_801E59C4 is the first in the link
 * to use.
 *
 * Game/fn_801E4F70.cpp ends at 0x801E5840. Nothing in the bytes separates or joins the two: that
 * unit has .rodata, .data and .sdata2 only and this one .bss and .sbss only, and both follow the
 * same emission order. They are kept as two units until evidence decides.
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. The out-of-line copies come after fn_801E59C4 in the reverse order of their
 * first call, each followed by the destructor it registers. */
#include "Game/Advertise.h"
#include "Game/BulletManagerTask.h"
#include "Game/DeltaMorphAnimManagerTask.h"
#include "Game/EffectManagerPJS.h"
#include "Game/FrameEffectPool.h"
#include "Game/GetTaskGroup.h"
#include "Game/LightColli.h"
#include "Game/PathCtrl.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerManage.h"
#include "Game/RangeTriangle.h"
#include "Game/Singleton.h"
#include "Game/StageAction.h"
#include "Game/StageSequenceManager.h"
#include "Game/StageTitleTask.h"
#include "Game/TFogSet.h"
#include "Game/TGameDefaultParam.h"
#include "Game/TPjsCsd.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/TargetManageTask.h"
#include "Game/Target.h"
#include "Game/Task.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkCharCommandManager_8009978C.h"
#include "Game/UnkCharInfoTable_800DDF20.h"
#include "Game/UnkFileIndex_801E2878.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkFollowerManager_80099954.h"
#include "Game/UnkHandleTable_80045E58.h"
#include "Game/UnkItemDisplay_8009B6A0.h"
#include "Game/UnkNodePool_8005A91C.h"
#include "Game/UnkObject_80014534.h"
#include "Game/UnkPackList_801702E4.h"
#include "Game/UnkGameTime_801E45A4.h"
#include "Game/Render.h"
#include "Game/UnkLock_800379E4.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkManager_80013BC4.h"
#include "Game/UnkManager_80014B90.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_8006F754.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkManager_80117578.h"
#include "Game/UnkManager_80170D8C.h"
#include "Game/UnkManager_801D3140.h"
#include "Game/UnkMessageData_80049E1C.h"
#include "Game/TCsdSystem.h"
#include "Game/TOneFileAsyncManager.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkObject_801E29CC.h"
#include "Game/UnkObject_801E59B8.h"
#include "Game/UnkObject_802B585C.h"
#include "Game/UnkObject_802B7534.h"
#include "Game/UnkObject_802BE4C0.h"
#include "Game/UnkObject_802BF214.h"
#include "Game/UnkObject_802E4908.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include "Game/UnkPtrList_80028B30.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "Game/UnkRegistry_8010A458.h"
#include "Game/UnkRegistry_801DE414.h"
#include "Game/UnkRenderManager_800289B0.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/UnkSoundList_801D3CC8.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkString_8004F888.h"
#include "Game/UnkSwitchCounter_801660A0.h"
#include "Game/UnkVertexFormats_800144C8.h"
#include "Game/CollisionResultPool.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/WaitInitialize.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_801A1FA0.h"
#include "Game/fn_801B982C.h"
#include "Game/fn_802C8308.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include <map>
#include <set>
#include <vector>
#include "layout_check.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The objects below are reached only through Singleton accessors that this file is the first to
 * use. Their own functions are in files without source yet, so only what this file needs is
 * represented: the constructor (named after its address), the members that have destructors and
 * the size of the static object. The class names are placeholders. */

/* The constructor (0x800C18AC) clears the word at 0x4 and the byte at 0x8. */
class UnkObject_800C18AC {
  public:
    UnkObject_800C18AC();

    /* 0x0 */ u8 field_0x0[0x4];
    /* 0x4 */ u32 field_0x4;
    /* 0x8 */ u8 field_0x8;
    /* 0x9 */ u8 field_0x9[0x10 - 0x9];
};
CHECK_SIZEOF(UnkObject_800C18AC, 0x10);

/* No constructor: the static object is zero-filled storage (placeholder name after its
 * accessor). */
class UnkObject_801E5C8C {
  public:
    /* 0x0 */ u8 field_0x0[0x8];
};
CHECK_SIZEOF(UnkObject_801E5C8C, 0x8);

class UnkGadgetOwner_800C9CD0;

/* The key and value types of UnkObject_8025BEEC's second and third containers (placeholder names
 * after the containers' __destroy copies). The destructors do not depend on them; their 4-byte
 * sizes are inferred from the node sizes 0x14 and 0x10 of the allocation copies at 0x8025CECC and
 * 0x8025D07C, which are assumed to belong to these containers. The first container is
 * std::multimap<u8, UnkGadgetOwner_800C9CD0 *> (shared with UnkOwnerSet_80260E48::~UnkOwnerSet_80260E48). */
struct UnkKey_801E6DBC {
    /* 0x0 */ u8 field_0x0[0x4];
};
CHECK_SIZEOF(UnkKey_801E6DBC, 0x4);

struct UnkValue_801E6DBC {
    /* 0x0 */ u8 field_0x0[0x4];
};
CHECK_SIZEOF(UnkValue_801E6DBC, 0x4);

struct UnkKey_801E6EE0 {
    /* 0x0 */ u8 field_0x0[0x4];
};
CHECK_SIZEOF(UnkKey_801E6EE0, 0x4);

/* The constructor (0x8025BEEC) constructs the three containers and clears the word at 0x2C. The
 * third container is 0xC bytes (the word at 0x2C follows it), so it is a set, not a map. */
class UnkObject_8025BEEC {
  public:
    UnkObject_8025BEEC();

    /* 0x00 */ std::multimap<u8, UnkGadgetOwner_800C9CD0 *> field_0x0;
    /* 0x10 */ std::map<UnkKey_801E6DBC, UnkValue_801E6DBC> field_0x10;
    /* 0x20 */ std::set<UnkKey_801E6EE0> field_0x20;
    /* 0x2C */ u32 field_0x2C;
};
CHECK_SIZEOF(UnkObject_8025BEEC, 0x30);

/* No constructor: the static object is zero-filled storage (placeholder name after its
 * accessor). */
class UnkObject_801E6488 {
  public:
    /* 0x0 */ u8 field_0x0[0x30];
};
CHECK_SIZEOF(UnkObject_801E6488, 0x30);

/* The constructor (0x8001C5C8) clears the word at 0x4 and the byte at 0x8. */
class UnkObject_8001C5C8 {
  public:
    UnkObject_8001C5C8();

    /* 0x0 */ u8 field_0x0[0x4];
    /* 0x4 */ u32 field_0x4;
    /* 0x8 */ u8 field_0x8;
    /* 0x9 */ u8 field_0x9[0xC - 0x9];
};
CHECK_SIZEOF(UnkObject_8001C5C8, 0xC);

/* An empty class: the static object is one byte without a constructor (placeholder name after
 * its accessor). */
class UnkObject_801E68A4 {};
CHECK_SIZEOF(UnkObject_801E68A4, 0x1);

extern "C" {
/* Functions of files without source yet that fn_801E59C4 calls; whether they return anything is
 * not known (fn_801E59C4 uses no result). */
void fn_80170234(void);
void fn_802BEB90(void);
}

/* The accessor of UnkBuildDate_801E4700 reads a pointer that this file defines as ordinary data:
 * it comes first in the file's .sbss (0x805EFA00), before the function-local statics, while the
 * pointers that Singleton's template definition provides come after them (0x805EFA44 on). */
template <>
UnkBuildDate_801E4700
    *Singleton<UnkBuildDate_801E4700, CreateStatic<UnkBuildDate_801E4700> >::s_instance = 0;

/* Matching workaround: placeholder for the 4 bytes of .sbss after that pointer (0x805EFA04),
 * which nothing in the game references and nothing names; it keeps the function-local statics
 * at their offsets. Revisit when the storage is identified. */
u32 lbl_805EFA04;

extern "C" void fn_801E59C4(void) {
    fn_80074194();
    fn_8006F754();
    UnkManagerSingleton_800522A8::Instance();
    fn_8006D6A8();
    fn_800C9B84();
    UnkResourceManager_800122D4::Instance();
    UnkPtrListPoolSingleton_80028B30::Instance();
    UnkAttackListPoolSingleton::Instance();
    UnkProbeHitPool::Instance();
    SonicteamUSA::System::Collision::UnkResultPool::Instance();
    UnkResultListPool::Instance();
    RangeTrianglePool::Instance();
    fn_80109D64();
    Singleton<UnkManager_80117578, CreateStatic<UnkManager_80117578> >::Instance();
    Singleton<UnkObject_801E68A4, CreateStatic<UnkObject_801E68A4> >::Instance();
    Singleton<UnkObject_80208D4C, CreateStatic<UnkObject_80208D4C> >::Instance();
    fn_80170D8C();
    fn_8016A4C8();
    UnkCarResources::Instance();
    UnkRenderManagerSingleton_800289B0::Instance();
    Singleton<UnkLightColliManager_801EEA70,
              CreateStatic<UnkLightColliManager_801EEA70> >::Instance();
    UnkManagerSingleton_80013BC4::Instance();
    fn_802E05A8();
    ProbeWorldSingleton::Instance();
    UnkProbeHitPool::Instance();
    SonicteamUSA::System::Collision::UnkResultPool::Instance();
    UnkResultListPool::Instance();
    Singleton<UnkObject_8001C5C8, CreateStatic<UnkObject_8001C5C8> >::Instance();
    fn_8001B494();
    RangeTrianglePool::Instance();
    UnkLockSingleton::Instance();
    UnkObjectSingleton_80014534::Instance();
    UnkManagerSingleton_80044254::Instance();
    fn_800371D8();
    UnkHandleListPoolSingleton_80045AD0::Instance();
    UnkHandleTableSingleton_80045A00::Instance();
    UnkManagerSingleton_80014B90::Instance();
    fn_8003A840();
    TOneFileAsyncManagerSingleton::Instance();
    Singleton<UnkObject_801E6488, CreateStatic<UnkObject_801E6488> >::Instance();
    UnkManager_80009548::Instance();
    fn_8000DCC0();
    UnkVertexFormatsSingleton_800144C8::Instance();
    fn_80170234();
    TCsdSystem::Instance();
    Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance();
    Singleton<UnkObject_8025BEEC, CreateStatic<UnkObject_8025BEEC> >::Instance();
    Singleton<UnkCharCommandManager_8009978C,
              CreateStatic<UnkCharCommandManager_8009978C> >::Instance();
    SwitchCounterSingleton::Instance();
    Singleton<UnkCharCommandManager_8009978C,
              CreateStatic<UnkCharCommandManager_8009978C> >::Instance();
    CharInfoTableSingleton::Instance();
    Singleton<UnkObject_801E68A4, CreateStatic<UnkObject_801E68A4> >::Instance();
    Singleton<UnkObject_801DDE9C, CreateStatic<UnkObject_801DDE9C> >::Instance();
    fn_80130B2C();
    Singleton<UnkFileIndex_801E2878, CreateStatic<UnkFileIndex_801E2878> >::Instance();
    fn_800CBAA4();
    UnkObjectSingleton_80051734::Instance();
    Singleton<UnkObject_801E29CC, CreateStatic<UnkObject_801E29CC> >::Instance();
    fn_80109D64();
    Singleton<UnkBuildDate_801E4700, CreateStatic<UnkBuildDate_801E4700> >::Instance();
    fn_80046178();
    fn_800BB74C();
    Singleton<UnkObject_801E59B8, CreateStatic<UnkObject_801E59B8> >::Instance();
    UnkTargetManagerSingleton_80060058::Instance();
    fn_8001C4F8();
    fn_8010A458();
    Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance();
    Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance();
    Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance();
    Singleton<UnkHolder_802C8390, CreateStatic<UnkHolder_802C8390> >::Instance();
    Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance();
    Singleton<UnkObject_801E5C8C, CreateStatic<UnkObject_801E5C8C> >::Instance();
    Singleton<UnkSoundList_801D3CC8, CreateStatic<UnkSoundList_801D3CC8> >::Instance();
    UnkSoundManagerSingleton_80053164::Instance();
    GetTaskGroup();
    UnkFollowerManagerSingleton_80099954::Instance();
    Singleton<UnkObject_800C18AC, CreateStatic<UnkObject_800C18AC> >::Instance();
    WorldSingleton::Instance();
    Singleton<Effect::PJS::EffectManagerPJS,
              CreateStatic<Effect::PJS::EffectManagerPJS> >::Instance();
    Singleton<Unk801A2AF4, CreateStatic<Unk801A2AF4> >::Instance();
    Singleton<UnkManager_80117578, CreateStatic<UnkManager_80117578> >::Instance();
    Singleton<UnkObject_80208D4C, CreateStatic<UnkObject_80208D4C> >::Instance();
    Singleton<UnkObject_800A26E0, CreateStatic<UnkObject_800A26E0> >::Instance();
    Singleton<UnkObject_802E4908, CreateStatic<UnkObject_802E4908> >::Instance();
    Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance();
    fn_800C9B84();
    fn_80074470();
    fn_800B74B4();
    fn_80079808();
    fn_80178678();
    fn_801723E0();
    Singleton<UnkManager_801D3140, CreateStatic<UnkManager_801D3140> >::Instance();
    Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance();
    Singleton<UnkFrameEffectPool_803284B4, CreateStatic<UnkFrameEffectPool_803284B4> >::Instance();
    fn_80170D8C();
    UnkItemDisplaySingleton_8009B6A0::Instance();
    fn_8016A4C8();
    SwitchCounterSingleton::Instance();
    Singleton<UnkLightColliManager_801EEA70,
              CreateStatic<UnkLightColliManager_801EEA70> >::Instance();
    Singleton<UnkObject_8025BEEC, CreateStatic<UnkObject_8025BEEC> >::Instance();
    fn_8006D6A8();
    Singleton<UnkObject_802BE4C0, CreateStatic<UnkObject_802BE4C0> >::Instance();
    UnkCarResources::Instance();
    UnkManagerSingleton_800522A8::Instance();
}

UnkObject_801E59B8::UnkObject_801E59B8() {
    field_0x0 = 0;
}

void UnkObject_801E59B8::fn_801E590C(int kind) {
    fn_802BEB90();

    switch (kind) {
    case 1:
        new WaitInitialize;
        break;
    case 4:
        new Advertise;
        break;
    case 5:
        new StageSequence::Manager;
        break;
    case 13:
        break;
    }

    field_0x0 = 0;
}

void UnkObject_801E59B8::fn_801E5860() {
    int kind = field_0x0;

    fn_802BEB90();

    switch (kind) {
    case 1:
        new WaitInitialize;
        break;
    case 4:
        new Advertise;
        break;
    case 5:
        new StageSequence::Manager;
        break;
    case 13:
        break;
    }

    field_0x0 = 0;
}

void UnkObject_801E59B8::fn_801E5858(int kind) {
    field_0x0 = kind;
}

int UnkObject_801E59B8::fn_801E5850(int arg) {
    return 4;
}

int UnkObject_801E59B8::fn_801E5840() {
    field_0x0 = 4;
    return field_0x0;
}

/* Matching workaround: the five tree cleanups at USA (GUPE8P) 0x801E6948-0x801E7004 expand one
 * recursive level (252 or 240 bytes, 112 or 104 without automatic inlining). Enable it only for
 * deferred templates to keep the UnkObject_801E59B8 accessor at 80 bytes as at 0x801E2128.
 * File-wide automatic inlining gives 52. Revisit when the original MSL settings are known. */
#pragma auto_inline on
