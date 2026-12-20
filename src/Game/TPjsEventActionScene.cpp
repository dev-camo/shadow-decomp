/* TPjsEventActionScene (class name from RTTI): one scene of an event, with its file loading, and
 * the event's shared state. File name inferred from the class. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). Function names are placeholders
 * unless stated. */
#include "Game/TPjsEventActionScene.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/FrameEffectPool.h"
#include "Game/SetClumpWorld.h"
#include "Game/Singleton.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkMotionSystem_800151EC.h"
#include "Game/UnkPackList_801702E4.h"
#include "Game/UnkObject_80051734.h"
#include "Game/UnkObject_80014534.h"
#include "Game/UnkRasterCache_802E0514.h"
#include "Game/TTextureChange.h"
#include "Game/UnkArchive_8004CA28.h"
#include "Game/PjsEventCen.h"
#include "Game/UnkFile_8004CFB0.h"
#include "Game/fn_8004E85C.h"
#include "Game/TGameDefaultParam.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/PjsEventCt.h"
#include "Game/CameraModeUser.h"
#include "Game/AngleConversion.h"
#include "Game/UnkCameraResource_80011CE8.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80015B60.h"
#include "Game/fn_80015A7C.h"
#include "Game/fn_80038E84.h"
#include "Game/EffectElement.h"
#include "boost/weak_ptr.hpp"
#include "Game/fn_80037A80.h"
#include "Game/fn_8003815C.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/fn_80411714_resource_groups.h"
#include "Game/fn_804157E8_motion_control.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkManager_80170D8C.h"
#include "Game/UnkObject_800B74B4.h"
#include "rw/rpdmorph.h"
#include "rw/rpworld.h"
#include <cstdio>
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The event globals declared in TPjsEventActionManager.h and UnkManager_80170D8C.h, in their
 * USA (GUPE8P) address order. */
RwV3d lbl_80580218;
RwV3d lbl_80580224;
Fn8040Vector3 lbl_80580230;
int lbl_805EF2A0;
int lbl_805EF2A4;
float lbl_805EF2A8;
TPjsEventActionScene *lbl_805EF2AC[2];
/* Set while the event's frame value is being reset (meaning unknown; placeholder name). */
static u8 lbl_805EF2B4;
bool lbl_805EF2B5;
int lbl_805EF2B8;
bool lbl_805EF2BC;

/* The object fn_801723E0 returns and the pointer it caches. */
static UnkObject_801723E0 lbl_80580208;

static UnkObject_801723E0 *lbl_805EF294;

/* The lower bound the state values are clamped to (placeholder name). */
static s32 lbl_805E6808 = 0;

/* Longer names come before their prefixes (SOLDIERS before SOLDIER) because the lookup takes
 * the first name a file name contains. */
const UnkEventModel_804C39E0 lbl_804C39E0[0x38] = {
    {"BKBOSS!2C", 6, 1.0f},     {"BKBOSS!4C", 6, 1.0f},     {"BKGIANT", 6, 1.0f},
    {"BKSOLDIER", 6, 1.0f},     {"BKWINGL", 6, 1.0f},       {"BKWINGS", 6, 1.0f},
    {"SHADOW!ROBOT", 6, 1.0f},  {"SOLDIERS!GRIP", 6, 1.0f}, {"SOLDIERS", 6, 1.0f},
    {"SOLDIER!ARMED", 6, 1.0f}, {"SOLDIER!GRIP", 6, 1.0f},  {"SOLDIERO", 6, 1.0f},
    {"SOLDIER", 6, 1.0f},       {"AMYL", 6, 1.0f},          {"AMY", 6, 1.0f},
    {"BEE", 6, 1.0f},           {"BKLARVA", 6, 1.0f},       {"BLACKDOOMG", 13, 1.0f},
    {"BLACKDOOMN", 6, 1.0f},    {"DOOMSEYE", 6, 1.0f},      {"EFFSUPERSHADOW", 13, 1.0f},
    {"EGGMANGC", 6, 1.0f},      {"EGGMANL", 6, 1.0f},       {"EGGMAN", 6, 1.0f},
    {"ESPIOGC", 6, 1.0f},       {"ESPIO", 6, 1.0f},         {"EV!DAITORYO", 6, 1.0f},
    {"EV!GERALD", 6, 1.0f},     {"EV!MARIA", 6, 1.0f},      {"EV!OPERATOR!A", 6, 1.0f},
    {"EV!OPERATOR!B", 6, 1.0f}, {"EV!OPERATOR!C", 6, 1.0f}, {"EV!OPERATOR!D", 6, 1.0f},
    {"EV!OPERATOR!E", 6, 1.0f}, {"EV!OPERATOR!F", 6, 1.0f}, {"EV!OPERATOR!G", 6, 1.0f},
    {"EV!OPERATOR!H", 6, 1.0f}, {"EV!OPERATOR!O", 6, 1.0f}, {"EV!SIREIKAN1", 6, 1.0f},
    {"EV!SIREIKAN2", 6, 1.0f},  {"KNUCKLESL", 6, 1.0f},     {"KNUCKLES", 6, 1.0f},
    {"OMEGA", 6, 1.0f},         {"ROUGEL2", 6, 1.0f},       {"ROUGEL", 6, 1.0f},
    {"ROUGE", 6, 1.0f},         {"SUPERSHADOW", 6, 1.0f},   {"SUPERSHABE", 6, 1.0f},
    {"SHADOWL", 6, 1.0f},       {"SHADOW", 6, 1.0f},        {"SONICL", 6, 1.0f},
    {"SONIC", 6, 1.0f},         {"TAILSGC", 6, 1.0f},       {"TAILSL", 6, 1.0f},
    {"TAILS", 6, 1.0f},         {"VECTOR", 6, 1.0f},
};

const char *lbl_8052BA58[4] = {"", "CHEEK", "EYEL", "HEAD"};

const char *TPjsEventActionScene::s_name = "TPjsEventActionScene";

/* The manager passed in is not read. */
void fn_80172EE8(TPjsEventActionManager *manager) {
    lbl_805EF2A0 = -1;
    lbl_805EF2A4 = -1;
    lbl_805EF2A8 = 0.0f;
    memset(lbl_805EF2AC, 0, sizeof(lbl_805EF2AC));
    memset(&lbl_80580218, 0, sizeof(lbl_80580218));
    lbl_805EF2B4 = 0;
}

/* Not matching: the original also zero-extends the result (clrlwi) after the comparison. */
bool fn_80172EB8(const char *name) {
    return fn_80172E24(name) != -1;
}

int fn_80172E24(const char *name) {
    const char *shortName =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->SkipEbn(
            name);
    for (int i = 0; i < 0x38; i++) {
        if (strstr(name, lbl_804C39E0[i].name) != NULL) {
            return i;
        }
        if (strstr(shortName, lbl_804C39E0[i].name) != NULL) {
            return i;
        }
    }
    return -1;
}

int UnkSceneTableA_80170C58::fn_80172D90(const char *name) {
    const char *shortName =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->SkipEbn(
            name);
    for (int i = 1; i < 4; i++) {
        if (strstr(name, lbl_8052BA58[i]) != NULL) {
            return i;
        }
        if (strstr(shortName, lbl_8052BA58[i]) != NULL) {
            return i;
        }
    }
    return 0;
}

UnkSceneTableA_80170C58::UnkSceneTableA_80170C58() {
    memset(field_0x0, 0, sizeof(field_0x0));
    field_0xE00 = 0.0f;
    field_0xE04 = 0.0f;
}

UnkSceneTableA_80170C58::~UnkSceneTableA_80170C58() {
    fn_80172C98();
}

void UnkSceneTableA_80170C58::fn_80172C98() {
    for (int i = 0; i < 64; i++) {
        if (field_0x0[i].field_0x0[0] != 0) {
            delete field_0x0[i].field_0x34;
            field_0x0[i].field_0x34 = 0;
            field_0x0[i].field_0x0[0] = 0;
        }
    }
}

bool UnkSceneTableA_80170C58::fn_80172C30() {
    for (int i = 0; i < 64; i++) {
        if (field_0x0[i].field_0x34 != 0 && field_0x0[i].field_0x34->fn_8016FEC4()) {
            return true;
        }
    }
    return false;
}

/* Not matching: in the .MTN branch the original keeps the record and the slot in r30 and r31
 * and needs one instruction less (145 instructions against 144). */
bool UnkSceneTableA_80170C58::fn_801729F0(UnkFile_8004CFB0 *archive, int index) {
    const char *name = fn_8004CA28(archive, index)->name;
    if (HasExtension(name, ".DFF")) {
        UnkSceneActorA_80170C58 *record = fn_801726A0(name);
        record->field_0x34->fn_80170730(archive, index);
        record->field_0x34->field_0x0 = lbl_804C39E0[fn_80172E24(name)].worldIndex;
        record->field_0x34->field_0xE30 = lbl_804C39E0[fn_80172E24(name)].opacity;
    } else if (HasExtension(fn_8004CA28(archive, index)->name, ".MTN")) {
        UnkSceneActorA_80170C58 *record = fn_801726A0(name);
        int slot = fn_80329524(name);
        record->field_0x34->fn_80170540(archive, index, fn_80172868(name), slot);
    } else if (HasExtension(fn_8004CA28(archive, index)->name, ".BON")) {
        fn_801726A0(name)->field_0x34->fn_801703EC(archive, index);
    } else if (HasExtension(fn_8004CA28(archive, index)->name, ".DMA")) {
        fn_801726A0(name)->field_0x34->fn_8017061C(archive, index);
    } else {
        return false;
    }
    return true;
}

void UnkSceneTableA_80170C58::fn_80172930() {
    for (int i = 0; i < 64; i++) {
        if (field_0x0[i].field_0x0[0] != 0) {
            UnkActor_80170A9C *modelActor = FindModelActor(&field_0x0[i]);
            if (modelActor != 0) {
                field_0x0[i].field_0x34->fn_8016F7D0(modelActor, 0x1E);
            }
        }
    }
}

int UnkSceneTableA_80170C58::fn_80172868(const char *name) {
    char *copy;
    int number = 0;
    if (name != NULL) {
        size_t length = strlen(name);
        copy = static_cast<char *>(fn_80049B90(length + 1, 2));
        strcpy(copy, name);
        for (int i = length - 1; i != 0; i--) {
            if (copy[i] == '.') {
                copy[i] = '\0';
            }
        }
    } else {
        copy = NULL;
    }
    char *found = strstr(copy, lbl_805E6830[0]);
    if (found != NULL) {
        /* The digits follow the five characters of "CLONE". */
        number = (found[5] - '0') * 10 + found[6] - '0';
    }
    fn_80049B34(copy);
    return number;
}

UnkSceneActorA_80170C58 *UnkSceneTableA_80170C58::fn_801726A0(const char *fileName) {
    int freeIndex = -1;
    const char *name =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->SkipEbn(
            fileName);
    /* The actor name: the file name after its prefix, cut at the first '.' after the first
     * character and before "!LOCATOR", "CLONE" and "_CT". */
    char *actorName;
    if (name != NULL) {
        size_t length = strlen(name);
        actorName = static_cast<char *>(fn_80049B90(length + 1, 2));
        strcpy(actorName, name);
        for (int i = length - 1; i != 0; i--) {
            if (actorName[i] == '.') {
                actorName[i] = '\0';
            }
        }
    } else {
        actorName = NULL;
    }
    char *tag = strstr(actorName, "!LOCATOR");
    if (tag != NULL) {
        *tag = '\0';
    }
    tag = strstr(actorName, lbl_805E6830[0]);
    if (tag != NULL) {
        *tag = '\0';
    }
    tag = strstr(actorName, lbl_805ED3D0);
    if (tag != NULL) {
        *tag = '\0';
    }
    for (int i = 0; i < 64; i++) {
        if (field_0x0[i].field_0x0[0] == 0) {
            if (freeIndex < 0) {
                freeIndex = i;
            }
        } else if (strcmp(field_0x0[i].field_0x0, actorName) == 0) {
            fn_80049B34(actorName);
            return &field_0x0[i];
        }
    }
    if (freeIndex < 0) {
        fn_80049B34(actorName);
        return NULL;
    }
    strcpy(field_0x0[freeIndex].field_0x0, actorName);
    field_0x0[freeIndex].field_0x2C = fn_80172E24(actorName);
    field_0x0[freeIndex].field_0x30 = fn_80172D90(actorName);
    fn_80049B34(actorName);
    field_0x0[freeIndex].field_0x34 =
        new UnkActor_80170A9C(field_0x0[freeIndex].field_0x0, field_0xE08);
    return &field_0x0[freeIndex];
}

void UnkSceneTableA_80170C58::fn_8017262C(bool visible) {
    for (int i = 0; i < 64; i++) {
        if (field_0x0[i].field_0x0[0] != 0 && field_0x0[i].field_0x34 != 0) {
            if (visible) {
                field_0x0[i].field_0x34->fn_8016F88C();
            } else {
                field_0x0[i].field_0x34->fn_8016F7F4();
            }
        }
    }
}

void UnkSceneTableA_80170C58::fn_80172560(float time) {
    field_0xE00 = field_0xE04;
    field_0xE04 = time;
    /* Records with a zero field_0x30 update first. */
    for (int i = 0; i < 64; i++) {
        if (field_0x0[i].field_0x0[0] != 0 && field_0x0[i].field_0x34 != 0 &&
            field_0x0[i].field_0x30 == 0) {
            field_0x0[i].field_0x34->fn_8016FAAC(field_0xE00, field_0xE04);
        }
    }
    for (int i = 0; i < 64; i++) {
        if (field_0x0[i].field_0x0[0] != 0 && field_0x0[i].field_0x34 != 0 &&
            field_0x0[i].field_0x30 != 0) {
            field_0x0[i].field_0x34->fn_8016FAAC(field_0xE00, field_0xE04);
        }
    }
}

UnkSceneTableB_80170C58::UnkSceneTableB_80170C58() {
    memset(field_0x0, 0, sizeof(field_0x0));
    field_0x600 = 0.0f;
    field_0x604 = 0.0f;
}

UnkSceneTableB_80170C58::~UnkSceneTableB_80170C58() {
    fn_80172468();
}

void UnkSceneTableB_80170C58::fn_80172468() {
    for (int i = 0; i < 32; i++) {
        if (field_0x0[i].field_0x0[0] != 0) {
            delete field_0x0[i].field_0x2C;
            field_0x0[i].field_0x2C = 0;
            field_0x0[i].field_0x0[0] = 0;
        }
    }
}

bool UnkSceneTableB_80170C58::fn_80172400() {
    for (int i = 0; i < 32; i++) {
        if (field_0x0[i].field_0x2C != 0 && field_0x0[i].field_0x2C->fn_8016FEC4()) {
            return true;
        }
    }
    return false;
}

UnkObject_801723E0 *fn_801723E0(void) {
    if (lbl_805EF294 == 0) {
        lbl_805EF294 = &lbl_80580208;
    }
    return lbl_805EF294;
}

bool UnkSceneTableB_80170C58::fn_80172248(UnkFile_8004CFB0 *archive, int index) {
    const char *name = fn_8004CA28(archive, index)->name;
    if (HasExtension(name, ".DFF")) {
        fn_801720D8(name)->field_0x2C->fn_80170730(archive, index);
    } else if (HasExtension(fn_8004CA28(archive, index)->name, ".MTN")) {
        UnkSceneActorB_80170C58 *record = fn_801720D8(name);
        record->field_0x2C->fn_80170540(archive, index, 0, fn_80329524(name));
    } else if (HasExtension(fn_8004CA28(archive, index)->name, ".BON")) {
        fn_801720D8(name)->field_0x2C->fn_801703EC(archive, index);
    } else {
        fn_80174250(fn_801723E0(), "[%s]...ヘンなデータがオブジェクトとして読まれてる可能性あり",
                    name);
        return false;
    }
    return true;
}

UnkSceneActorB_80170C58 *UnkSceneTableB_80170C58::fn_801720D8(const char *fileName) {
    int freeIndex = -1;
    const char *name =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->SkipEbn(
            fileName);
    /* The actor name: the file name after its prefix, cut at the first '.' after the first
     * character and before "_CT". */
    char *actorName;
    if (name != NULL) {
        size_t length = strlen(name);
        actorName = static_cast<char *>(fn_80049B90(length + 1, 2));
        strcpy(actorName, name);
        for (int i = length - 1; i != 0; i--) {
            if (actorName[i] == '.') {
                actorName[i] = '\0';
            }
        }
    } else {
        actorName = NULL;
    }
    char *tag = strstr(actorName, lbl_805ED3D0);
    if (tag != NULL) {
        *tag = '\0';
    }
    for (int i = 0; i < 32; i++) {
        if (field_0x0[i].field_0x0[0] == 0) {
            if (freeIndex < 0) {
                freeIndex = i;
            }
        } else if (strcmp(field_0x0[i].field_0x0, actorName) == 0) {
            fn_80049B34(actorName);
            return &field_0x0[i];
        }
    }
    if (freeIndex < 0) {
        fn_80049B34(actorName);
        return NULL;
    }
    strcpy(field_0x0[freeIndex].field_0x0, actorName);
    fn_80049B34(actorName);
    field_0x0[freeIndex].field_0x2C =
        new UnkActor_80170A9C(field_0x0[freeIndex].field_0x0, field_0x608);
    return &field_0x0[freeIndex];
}

/* Not matching (this function and fn_8017262C): the original calls fn_8016F7F4 here, but the
 * auto_inline that the destructor's expansion of it needs also expands it in these callers. */
void UnkSceneTableB_80170C58::fn_80172064(bool visible) {
    for (int i = 0; i < 32; i++) {
        if (field_0x0[i].field_0x0[0] != 0 && field_0x0[i].field_0x2C != 0) {
            if (visible) {
                field_0x0[i].field_0x2C->fn_8016F88C();
            } else {
                field_0x0[i].field_0x2C->fn_8016F7F4();
            }
        }
    }
}

void UnkSceneTableB_80170C58::fn_80171FE0(float time) {
    if (time < 0.0f) {
        time = 0.0f;
    }
    field_0x600 = field_0x604;
    field_0x604 = time;
    for (int i = 0; i < 32; i++) {
        if (field_0x0[i].field_0x0[0] != 0 && field_0x0[i].field_0x2C != 0) {
            field_0x0[i].field_0x2C->fn_8016FAAC(field_0x600, field_0x604);
        }
    }
}

UnkSceneTrack_80171B38::UnkSceneTrack_80171B38()
    : field_0x0(0), field_0x4(0), field_0x8(-1.0f), field_0xC(false), field_0xD(false) {
    field_0xE[0] = '\0';
}

UnkSceneTrack_80171B38::~UnkSceneTrack_80171B38() {
    fn_80171ECC();
}

void UnkSceneTrack_80171B38::fn_80171ECC() {
    if (field_0x4 != 0) {
        fn_801CEAD4(field_0x50);
        fn_80009618(field_0x58);
        fn_80049B34(field_0x4);
        field_0x4 = 0;
    }
}

/* Not matching: the original calls an out-of-line copy of HasExtension here, placed right after
 * this function (see Game/UnkArchive_8004CA28.h); this form expands it. */
bool UnkSceneTrack_80171B38::fn_80171DEC(UnkFile_8004CFB0 *archive, int index) {
    if (HasExtension(fn_8004CA28(archive, index)->name, lbl_805F4C60)) {
        strcpy(field_0xE, fn_8004CA28(archive, index)->name);
        fn_8004C358(archive, index, fn_80171B54, this);
        return true;
    }
    return false;
}

bool UnkSceneTrack_80171B38::fn_80171DDC() {
    return field_0x0 == 0;
}

void UnkSceneTrack_80171B38::fn_80171DB8(float time) {
    field_0x8 = time;
    fn_80171BA0();
}

void UnkSceneTrack_80171B38::fn_80171BA0() {
    if (field_0x8 < -1.0f) {
        return;
    }
    if (!field_0xD) {
        field_0x58 = fn_80009704(0, 0);
        field_0x50 = fn_801CED24(field_0x58, 0, 0, 0, 0, 0, 1);
        field_0xD = true;
    }
    /* Matching workaround: the original constructs the offset with a call to the vector's
     * out-of-line constructor, which this compiler emits for a vector built in the arguments of an
     * inline call that is a statement of its own (see Fn8040Vector3); ApplyMotion is that inferred
     * inline function. */
    ApplyMotion(Fn8040Vector3(lbl_80580218.x, lbl_80580218.y, lbl_80580218.z));
    /* Not matching: the original calls the out-of-line copies of the pair's constructor
     * (0x80171D6C) and of the shared pointer's operator-> before fn_8000D968; this form expands
     * both. */
    fn_8000D968(&field_0x58->m_points,
                Fn8040Vector2(fn_8000AB90(lbl_805E6838[0]), fn_8000AB90(lbl_805E6838[1])));
    float step = 1.0f / static_cast<float>(lbl_8057D6A0.field_0x50);
    field_0x8 -= step;
    if (fn_80011B7C(field_0x0, &field_0x8, &step)) {
        field_0xC = true;
    }
}

void fn_80171B54(void *data, void *user) {
    UnkSceneTrack_80171B38 *track = static_cast<UnkSceneTrack_80171B38 *>(user);
    track->field_0x4 = data;
    if (fn_80010648(track->field_0x4) != 0) {
        track->field_0x0 = static_cast<const UnkCameraMotion_80012510 *>(
            fn_80011CE8(static_cast<UnkCameraResource_80011CE8 *>(track->field_0x4), 2));
    }
}

float UnkSceneTrack_80171B38::fn_80171B38() {
    if (field_0x0 != 0) {
        return field_0x0->field_0x8;
    }
    return -1.0f;
}

TPjsEventActionScene::TPjsEventActionScene(Task *parent, int scene)
    : Task(parent), field_0x28(scene), field_0x2C(0.0f), field_0x30(0.0f), field_0x34(0.0f),
      field_0x38(0.0f), field_0x3C(1.0f), field_0x60(1), field_0x64(0), field_0x69(false),
      field_0x6C(0), field_0x70(0), field_0x74(0), field_0x1C58(0) {
    m_name = s_name;
    field_0x68 = true;
    field_0x234.field_0xE08 = this;
    field_0x1040.field_0x608 = this;
    //! @bug The owner of the third actor table (field_0x164C.field_0x608) is never set, and the
    //! table's constructor leaves it unset. fn_80171378 loads "ASOBI" entries into that table,
    //! whose fn_801720D8 passes the owner to each new actor, and fn_8017066C reads
    //! owner->field_0x1C58 once the actor's model has loaded. Builds without SHADOW_MATCHING set
    //! it like the other two tables.
#ifndef SHADOW_MATCHING
    field_0x164C.field_0x608 = this;
#endif
}

TPjsEventActionScene::~TPjsEventActionScene() {
    field_0x180.fn_80171ECC();
    fn_8022890C(&field_0x1E0);
    field_0x234.fn_80172C98();
    field_0x1040.fn_80172468();
    field_0x164C.fn_80172468();
    fn_801716EC();
    fn_8005001C();
}

bool TPjsEventActionScene::fn_801717BC() {
    if (field_0x60 != 1) {
        return false;
    }
    char sceneLetter = field_0x28 + 'A';
    void *buffer = 0;
    char nextPath[0x40];
    sprintf(nextPath, "event\\event%04d_scene%c.one", lbl_805EF2A0, sceneLetter + 1);
    sprintf(field_0x40, "event\\event%04d_scene%c.one", lbl_805EF2A0, sceneLetter);
    UnkFileManager_800371D8 *files = fn_800371D8();
    if (files->m_exists(nextPath)) {
        /* Size the buffer for the larger of this archive and the next scene's. */
        if (field_0x6C == 0) {
            s32 size = fn_800371D8()->GetFileSize(field_0x40);
            s32 nextSize = fn_800371D8()->GetFileSize(nextPath);
            if (size > nextSize) {
                field_0x6C = size;
            } else {
                printf("[%s]次シーンのサイズで確保\n", field_0x40);
                field_0x6C = nextSize;
            }
            field_0x6C = fn_8004E85C(field_0x6C, 0x20);
        }
        fn_80049B14(0x40);
        buffer = fn_80049B90(field_0x6C, 2);
        fn_80049AF4();
        if (buffer == 0) {
            field_0x70++;
            if (field_0x70 < 30) {
                printf("[%s]わお、マロックできない\n", field_0x40);
                return false;
            }
            buffer = fn_80049B90(field_0x6C, 1);
            if (buffer == 0) {
                return false;
            }
            printf("[%s]でも、がんばった\n", field_0x40);
        }
    }
    field_0x64 = new UnkFile_8004CFB0(0, 0);
    fn_8004CC6C(field_0x64, field_0x40, fn_801716E0, this, buffer, field_0x6C);
    field_0x60 = 2;
    return true;
}

void TPjsEventActionScene::fn_801716EC() {
    fn_801712F4(this, false);
    UnkManagerNode_80013BC4 *node = field_0x1C58;
    if (node != 0) {
        fn_8004FE00(UnkManagerSingleton_80013BC4::Instance(), node);
        field_0x1C58 = 0;
    }
    if (field_0x74 != 0) {
        fn_802E0600(field_0x74);
    }
    if (field_0x64 != 0) {
        delete field_0x64;
        field_0x64 = 0;
    }
}

void fn_801716E0(void *user) {
    static_cast<TPjsEventActionScene *>(user)->field_0x60 = 3;
}

bool TPjsEventActionScene::fn_801715C8() {
    if (field_0x60 != 3 || !fn_8004CAF8(field_0x64)) {
        field_0x60 = 8;
        return false;
    }
    bool hasTextures = false;
    int end = field_0x64->m_header->m_entryCount + 2;
    for (int i = 2; i < end; i++) {
        if (fn_80170F94(fn_8004CA28(field_0x64, i)->name)) {
            fn_8004BF40(field_0x64, i, fn_80171580, this);
            hasTextures = true;
        } else if (fn_80170DF8(fn_8004CA28(field_0x64, i)->name)) {
            fn_8004C358(field_0x64, i, fn_80171544, this);
        }
    }
    if (!hasTextures) {
        field_0x60 = 5;
        return true;
    }
    field_0x60 = 4;
    return true;
}

void fn_80171580(void *data, void *user) {
    RwTexDictionary *dictionary = static_cast<RwTexDictionary *>(data);
    TPjsEventActionScene *scene = static_cast<TPjsEventActionScene *>(user);
    scene->field_0x74 = dictionary;
    scene->field_0x60 = 5;
    if (dictionary != 0) {
        fn_80039618(Singleton<UnkObject_80014534, CreateStatic<UnkObject_80014534> >::Instance(),
                    dictionary, 6);
    }
}

void fn_80171544(void *data, void *user) {
    static_cast<TPjsEventActionScene *>(user)->field_0x1C58 =
        fn_8004FE88(UnkManagerSingleton_80013BC4::Instance(), data);
}

bool TPjsEventActionScene::fn_80171378() {
    if (field_0x60 != 5 || !fn_8004CAF8(field_0x64)) {
        field_0x60 = 8;
        return false;
    }
    int entryCount = field_0x64->m_header->m_entryCount;
    if (field_0x74 != 0) {
        fn_8048D0C4(field_0x74);
    }
    for (int i = 2; i < entryCount + 2; i++) {
        if (fn_80170F94(fn_8004CA28(field_0x64, i)->name)) {
            continue;
        }
        if (fn_80170F2C(fn_8004CA28(field_0x64, i)->name)) {
            field_0x180.fn_80171DEC(field_0x64, i);
        } else if (fn_80170E5C(fn_8004CA28(field_0x64, i)->name)) {
            field_0x78.Load(field_0x64, i);
        } else if (fn_80170EC4(fn_8004CA28(field_0x64, i)->name)) {
            fn_8022887C(&field_0x1E0, field_0x64, i);
        } else if (fn_80172EB8(fn_8004CA28(field_0x64, i)->name)) {
            field_0x234.fn_801729F0(field_0x64, i);
        } else {
            bool asobi = strstr(fn_8004CA28(field_0x64, i)->name, "ASOBI") != 0;
            if (asobi) {
                field_0x164C.fn_80172248(field_0x64, i);
            } else {
                field_0x1040.fn_80172248(field_0x64, i);
            }
        }
    }
    field_0x234.fn_80172930();
    field_0x60 = 6;
    return true;
}

/* Matching workaround: fn_801716EC expands this function inline while it also has its
 * out-of-line copy; auto_inline lets the compiler inline it (as for fn_8016F7F4). */
#pragma auto_inline on
void fn_801712F4(TPjsEventActionScene *scene, bool visible) {
    if (visible != scene->field_0x69) {
        scene->field_0x1040.fn_80172064(visible);
        scene->field_0x234.fn_8017262C(visible);
        if (scene->field_0x3C >= 0.0f) {
            scene->field_0x164C.fn_80172064(visible);
        } else {
            scene->field_0x164C.fn_80172064(false);
        }
        scene->field_0x69 = visible;
    }
}
#pragma auto_inline reset

void TPjsEventActionScene::Update(float dt) {
    if (field_0x60 == 7) {
        if (field_0x68) {
            return;
        }
        float previous = lbl_805EF2A8;
        if (lbl_805EF2B5) {
            lbl_805EF2A8 = 30.0f * dt + previous;
        } else {
            lbl_805EF2A8 = 60.0f * dt + previous;
        }
        /* Looping scenes go back one frame before the track's end. */
        if (lbl_805EF2BC && lbl_805EF2A8 >= field_0x180.fn_80171B38()) {
            lbl_805EF2A8 = field_0x180.fn_80171B38() - 1.0f;
        }
        field_0x34 = lbl_805EF2A8 - field_0x2C;
        if (field_0x34 < 0.0f) {
            field_0x34 = 0.0f;
        } else if ((Singleton<UnkObject_80051734, CreateStatic<UnkObject_80051734> >::Instance()
                        ->GetElement(0)
                        .field_0x8 &
                    1) == 1) {
            field_0x3C = field_0x34;
        }
        lbl_805E39A0 = lbl_805EF2A8;
        field_0x180.fn_80171DB8(lbl_805EF2A8 + dt);
        if (field_0x78.Update(lbl_805EF2A8)) {
            fn_80228844(&field_0x1E0, lbl_805EF2A8);
            field_0x234.fn_80172560(lbl_805EF2A8);
            field_0x1040.fn_80171FE0(lbl_805EF2A8);
            field_0x164C.fn_80171FE0(field_0x34 - field_0x3C);
            UnkManagerSingleton_80170D8C::Instance()->fn_80173CD4(field_0x28, lbl_805EF2A8,
                                                                  previous);
            Singleton<UnkFrameEffectPool_803284B4,
                      CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
                ->UpdateMatrices();
            field_0x38 = field_0x34;
        }
    } else {
        fn_80170FF8();
    }
}

bool fn_80171124(TPjsEventActionScene *scene) {
    if (scene->field_0x60 == 7) {
        if (scene->field_0x68) {
            return false;
        }
        if (scene->field_0x180.field_0xC) {
            return true;
        }
    }
    return false;
}

void TPjsEventActionScene::fn_80170FF8() {
    switch (field_0x60) {
    case 1:
        if (!lbl_805EF2B4 && fn_801717BC()) {
            lbl_805EF2B4 = 1;
        }
        break;
    case 3:
        fn_801715C8();
        break;
    case 5:
        fn_80171378();
        break;
    case 6:
        /* Wait until the .CEN file, both part tables, the track, the .SNN file, the actor table
         * and the script have loaded. */
        if (field_0x78.m_state == 1 || field_0x1040.fn_80172400() || field_0x180.fn_80171DDC() ||
            fn_80228874(&field_0x1E0) || field_0x234.fn_80172C30() ||
            UnkManagerSingleton_80170D8C::Instance()->field_0x4 == 1 ||
            field_0x164C.fn_80172400()) {
            break;
        }
        if (field_0x64 != 0) {
            if (field_0x64->field_0x54 != 0) {
                break;
            }
            delete field_0x64;
            field_0x64 = 0;
            lbl_805EF2B4 = 0;
        }
        field_0x60 = 7;
        field_0x30 = field_0x180.fn_80171B38();
        break;
    case 0:
    case 2:
    case 4:
    case 7:
        break;
    }
}

bool TPjsEventActionScene::fn_80170F94(const char *name) {
    if (HasExtension(name, ".TXD")) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::fn_80170F2C(const char *name) {
    if (HasExtension(name, lbl_805F4C60)) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::fn_80170EC4(const char *name) {
    if (HasExtension(name, UnkSnnExtension_805F6F80)) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::fn_80170E5C(const char *name) {
    if (HasExtension(name, lbl_805F9CA8)) {
        return true;
    }
    return false;
}

bool TPjsEventActionScene::fn_80170DF8(const char *name) {
    if (HasExtension(name, ".ADB")) {
        return true;
    }
    return false;
}

void fn_80170C58(TPjsEventActionScene *scene, int frameId, bool start, int effectId) {
    for (u32 i = 0; i < 64; i++) {
        if (scene->field_0x234.field_0x0[i].field_0x34 != 0) {
            UnkFrameRef_8016F67C found =
                scene->field_0x234.field_0x0[i].field_0x34->fn_8016F67C(frameId);
            if (found.frame != 0 && start) {
                const Fn8040Matrix34 &frameMatrix = fn_800635A4(&found.frame->modelling);
                Fn8040Matrix34 matrix;
                fn_8040C148(&matrix, &frameMatrix);
                fn_801D2B74(0, &matrix, effectId, 0);
            }
        }
    }
    for (u32 i = 0; i < 32; i++) {
        if (scene->field_0x1040.field_0x0[i].field_0x2C != 0) {
            UnkFrameRef_8016F67C found =
                scene->field_0x1040.field_0x0[i].field_0x2C->fn_8016F67C(frameId);
            if (found.frame != 0 && start) {
                const Fn8040Matrix34 &frameMatrix = fn_800635A4(&found.frame->modelling);
                Fn8040Matrix34 matrix;
                fn_8040C148(&matrix, &frameMatrix);
                fn_801D2B74(0, &matrix, effectId, 0);
            }
        }
    }
}

UnkActor_80170A9C::UnkActor_80170A9C(const char *name, TPjsEventActionScene *owner) {
    field_0x0 = 4;
    field_0xE24 = name;
    field_0xE28 = true;
    field_0xE2C = 0;
    field_0xE30 = 0.0f;
    field_0xE34 = owner;
    field_0xE38 = false;
    memset(&field_0x4, 0, 8);
    memset(&field_0xC, 0, sizeof(field_0xC));
    memset(&field_0x20, 0, sizeof(field_0x20));
    memset(&field_0xA4, 0, 0x10);
    memset(field_0xB4, 0, sizeof(field_0xB4));
    field_0x20.field_0x80 = -1;
    for (int i = 0; i < 20; i++) {
        field_0xB4[i].field_0xA8 = -1;
    }
    memset(field_0xE3C, 0, sizeof(field_0xE3C));
}

UnkActor_80170A9C::~UnkActor_80170A9C() {
    fn_8016F7F4();
    fn_8017079C();
    if (field_0x20.field_0x4 != 0) {
        delete field_0x20.field_0x4;
    }
    if (field_0x20.field_0x8 == 2) {
        /* As in fn_8017079C, a 12-step loop where only the first step finds the control. */
        for (int i = 0; i < 12; i++) {
            if (field_0x20.field_0x0 != 0) {
                fn_8041B884(field_0x20.field_0x0);
                field_0x20.field_0x0 = 0;
            }
        }
    }
    if (field_0x20.field_0x80 >= 0) {
        fn_804129D4(field_0x20.field_0x7C);
        field_0x20.field_0x80 = -1;
    }
    for (int i = 0; i < 12; i++) {
        if (field_0x20.field_0x4C[i] == 2 && field_0x20.field_0x1C[i] != 0) {
            fn_80049B34(field_0x20.field_0x1C[i]);
            field_0x20.field_0x1C[i] = 0;
        }
    }
    memset(&field_0x20, 0, sizeof(field_0x20));
    if (field_0xC.field_0x0 != 0) {
        fn_80442B98(field_0xC.field_0x0);
        field_0xC.field_0x4 = 0;
    }
    memset(&field_0xC, 0, sizeof(field_0xC));
    if (field_0x4 != 0) {
        RpWorld *world = fn_8046256C(field_0x4);
        if (world != 0) {
            fn_804623EC(world, field_0x4);
        }
        fn_80457468(field_0x4);
        field_0x8 = 0;
    }
    memset(&field_0x4, 0, 8);
    memset(&field_0xA4, 0, 0x10);
}

void UnkActor_80170A9C::fn_8017079C() {
    for (int i = 1; i < 20; i++) {
        if (field_0xB4[i].field_0x40 != 0) {
            delete field_0xB4[i].field_0x40;
        }
        /* The control is released inside a 12-step loop; only the first step finds it set. */
        for (int j = 0; j < 12; j++) {
            if (field_0xB4[i].field_0x3C != 0) {
                fn_8041B884(field_0xB4[i].field_0x3C);
                field_0xB4[i].field_0x3C = 0;
            }
        }
        if (field_0xB4[i].field_0xA8 >= 0) {
            fn_804129D4(field_0xB4[i].field_0xA4);
            field_0xB4[i].field_0xA8 = -1;
        }
        for (int j = 0; j < 12; j++) {
            if (field_0xB4[i].field_0x74[j] == 2 && field_0xB4[i].field_0x44[j] != 0) {
                fn_80049B34(field_0xB4[i].field_0x44[j]);
                field_0xB4[i].field_0x44[j] = 0;
            }
        }
        if (field_0xB4[i].field_0x8 != 0) {
            RpWorld *world = fn_8046256C(field_0xB4[i].field_0x8);
            if (world != 0) {
                fn_804623EC(world, field_0xB4[i].field_0x8);
            }
            fn_80457468(field_0xB4[i].field_0x8);
            field_0xB4[i].field_0xC = 0;
        }
    }
    memset(field_0xB4, 0, sizeof(field_0xB4));
}

int UnkActor_80170A9C::fn_80170730(UnkFile_8004CFB0 *archive, int index) {
    fn_8004BB24(archive, index, fn_8017066C, this);
    field_0x8 = 1;
    fn_8016F9E0(&field_0x0, fn_8004CA28(archive, index)->name);
    return 1;
}

void fn_8017066C(void *data, void *user) {
    RpClump *clump = static_cast<RpClump *>(data);
    UnkActor_80170A9C *actor = static_cast<UnkActor_80170A9C *>(user);
    actor->field_0x4 = clump;
    actor->field_0x8 = 2;
    actor->fn_8017000C();
    TPjsEventActionScene *owner = actor->field_0xE34;
    UnkManagerNode_80013BC4 *node = owner->field_0x1C58;
    if (node != 0) {
        fn_8004F9E8(UnkManagerSingleton_80013BC4::Instance(), clump, node, "Event", false, owner);
    }
    /* World 10 draws the clump with the actor's opacity (0 to 1) as its alpha. */
    switch (actor->field_0x0) {
    case 10:
        RwRGBA color;
        color.red = 255;
        color.green = 255;
        color.blue = 255;
        color.alpha = 255.0f * actor->field_0xE30;
        fn_80037B84(clump, &color);
        break;
    }
    fn_8003815C(clump);
}

int UnkActor_80170A9C::fn_8017061C(UnkFile_8004CFB0 *archive, int index) {
    fn_8004ADB0(archive, index, fn_801705EC, this);
    field_0xC.field_0x4 = 1;
    return 1;
}

void fn_801705EC(void *data, void *user) {
    UnkActor_80170A9C *actor = static_cast<UnkActor_80170A9C *>(user);
    actor->field_0xC.field_0x0 = static_cast<RpDMorphAnimation *>(data);
    actor->field_0xC.field_0x4 = 2;
    actor->fn_8017000C();
}

int UnkActor_80170A9C::fn_80170540(UnkFile_8004CFB0 *archive, int index, int part, int slot) {
    UnkPartLoad_80170540 *request =
        static_cast<UnkPartLoad_80170540 *>(fn_80049B90(sizeof(UnkPartLoad_80170540), 2));
    request->field_0x0 = &field_0xB4[part];
    request->field_0x4 = slot;
    field_0xB4[part].field_0x0 = this;
    field_0xB4[part].field_0x4 = part;
    fn_8004C358(archive, index, fn_80170440, request);
    field_0xB4[part].field_0xC = 1;
    field_0xB4[part].field_0x74[slot] = 1;
    strcpy(field_0xB4[part].field_0x10, fn_8004CA28(archive, index)->name);
    return 1;
}

void fn_80170440(void *data, void *user) {
    UnkPartLoad_80170540 *request = static_cast<UnkPartLoad_80170540 *>(user);
    UnkActorPart_80170A9C *part = request->field_0x0;
    UnkActor_80170A9C *actor = part->field_0x0;
    /* While the actor's motion is still loading, the call is also queued to run again from
     * fn_8016FAAC; the data is stored now as well (the original does not return here). */
    if (actor->field_0x20.field_0x18 != 2) {
        for (int i = 0; i < 32; i++) {
            if (actor->field_0xE3C[i].field_0x0 == 0) {
                actor->field_0xE3C[i].field_0x0 = data;
                actor->field_0xE3C[i].field_0x4 = user;
                actor->field_0xE3C[i].field_0x8 = fn_80170440;
                break;
            }
        }
    }
    if (part->field_0x4 == 0) {
        actor->field_0x20.field_0x1C[request->field_0x4] = data;
        actor->field_0x20.field_0x4C[request->field_0x4] = 2;
        actor->field_0xB4[0].field_0xC = 0;
        actor->field_0xB4[0].field_0x74[0] = 2;
    } else {
        actor->field_0xB4[part->field_0x4].field_0x44[request->field_0x4] = data;
        actor->field_0xB4[part->field_0x4].field_0x74[request->field_0x4] = 2;
    }
    //! @bug When the call was queued above, the queued entry still points to request, which is
    //! freed here, so the later replay from fn_8016FAAC reads freed memory.
    fn_80049B34(request);
    actor->fn_8017014C();
}

int UnkActor_80170A9C::fn_801703EC(UnkFile_8004CFB0 *archive, int index) {
    fn_8004C358(archive, index, fn_80170298, this);
    field_0x20.field_0x8 = 1;
    field_0x20.field_0x18 = 1;
    return 1;
}

UnkPackList_801702E4::~UnkPackList_801702E4() {}

void fn_80170298(void *data, void *user) {
    UnkActor_80170A9C *actor = static_cast<UnkActor_80170A9C *>(user);
    actor->field_0x20.field_0x10 = static_cast<PackEntry *>(data);
    actor->field_0x20.field_0x18 = 2;
    actor->field_0x20.field_0x14 =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->Add(
            actor->field_0x20.field_0x10);
    actor->fn_8017014C();
}

extern "C" UnkMotionSystem_800151EC *fn_80170234(void) {
    if (lbl_805EDFF8 == 0) {
        lbl_805EDFF8 = CreateStatic<UnkMotionSystem_800151EC>::Create();
    }
    return lbl_805EDFF8;
}

void UnkActor_80170A9C::fn_8017014C() {
    if (field_0x20.field_0x18 == 2) {
        fn_80170234()->fn_800150FC(1);
        if (field_0x20.field_0x0 == 0 && field_0x20.field_0x18 == 2) {
            field_0x20.field_0x0 = fn_8041B908(field_0x20.field_0x14, 1);
            stMtnControlWorkFlag(field_0x20.field_0x0, 0, 15, 0);
        }
        for (int i = 1; i < 20; i++) {
            if (field_0xB4[i].field_0x3C == 0 && field_0xB4[i].field_0x74[0] == 2) {
                field_0xB4[i].field_0x3C = fn_8041B908(field_0x20.field_0x14, 1);
                stMtnControlWorkFlag(field_0xB4[i].field_0x3C, 0, 15, 0);
            }
        }
        fn_80170234()->fn_800150FC(2);
    }
    fn_8017000C();
}

/* Starts animation on each atomic of clump when both are non-null.
 * Matching workaround: inferred inline helper (name and form inferred). At both uses the original
 * loads the animation before it tests the clump, as an inline call evaluates its arguments first;
 * revisit when the original name or another caller is found. */
inline void StartMorph(RpClump *clump, RpDMorphAnimation *animation) {
    if (clump != 0 && animation != 0) {
        fn_80456C54(clump, fn_8016F70C, animation);
    }
}

void UnkActor_80170A9C::fn_8017000C() {
    if (field_0x20.field_0x4 == 0 && field_0x8 == 2 && field_0x20.field_0x0 != 0) {
        field_0x20.field_0x4 = new Unk80015A7C(field_0x4, field_0x20.field_0x0);
    }
    if (!field_0xC.field_0xC && field_0x8 == 2 && field_0xC.field_0x4 == 2) {
        field_0xC.field_0x8 = fn_80038FEC(field_0x4, 0);
        StartMorph(field_0x4, field_0xC.field_0x0);
        field_0xC.field_0xC = true;
    }
    if (field_0x8 == 2) {
        for (int i = 1; i < 20; i++) {
            if (field_0xB4[i].field_0x3C != 0 && field_0xB4[i].field_0x40 == 0) {
                field_0xB4[i].field_0x8 = fn_80457090(field_0x4);
                field_0xB4[i].field_0x40 =
                    new Unk80015A7C(field_0xB4[i].field_0x8, field_0xB4[i].field_0x3C);
            }
        }
    }
}

bool UnkActor_80170A9C::fn_8016FEC4() {
    bool loading = false;
    for (int i = 0; i < 12; i++) {
        /* The second test is redundant; the original makes both comparisons. */
        if (field_0x20.field_0x4C[i] == 1 && field_0x20.field_0x4C[i] != 0) {
            loading = true;
        }
    }
    if (!loading) {
        field_0x20.field_0x8 = 2;
    }
    for (int i = 1; i < 20; i++) {
        int empty = 0;
        bool busy = false;
        for (int j = 0; j < 12; j++) {
            if (field_0xB4[i].field_0x74[j] == 0) {
                empty++;
            } else if (field_0xB4[i].field_0x74[j] == 1) {
                field_0x20.field_0x8 = 1;
                busy = true;
            }
        }
        if (field_0xB4[i].field_0x3C != 0 &&
            (field_0xB4[i].field_0x40 == 0 || field_0xB4[i].field_0x8 == 0)) {
            busy = true;
        }
        if (empty != 12 && !busy) {
            field_0xB4[i].field_0xC = 2;
        }
    }
    if (field_0x8 == 1 || field_0xC.field_0x4 == 1 || field_0x20.field_0x8 == 1) {
        return true;
    }
    for (int i = 0; i < 20; i++) {
        if (field_0xB4[i].field_0xC == 1) {
            return true;
        }
    }
    return false;
}

void UnkActor_80170A9C::fn_8016FAAC(float from, float to) {
    if (fn_8016FEC4()) {
        for (int i = 0; i < 32; i++) {
            if (field_0xE3C[i].field_0x0 != 0) {
                field_0xE3C[i].field_0x8(field_0xE3C[i].field_0x0, field_0xE3C[i].field_0x4);
                field_0xE3C[i].field_0x0 = 0;
                return;
            }
        }
        return;
    }

    /* Switch the main motion to the current event slot's, registering its data first. */
    if (field_0x20.field_0x0 != 0 && field_0x20.field_0x80 != lbl_805EF2B8) {
        if (field_0x20.field_0x1C[lbl_805EF2B8] != 0) {
            s32 motionId =
                fn_80412BFC(field_0x20.field_0x1C[lbl_805EF2B8], field_0xE24, fn_80049B34, 0);
            if (field_0x20.field_0x80 >= 0) {
                fn_804129D4(field_0x20.field_0x7C);
                field_0x20.field_0x80 = -1;
            }
            field_0x20.field_0x7C = motionId;
        }
        field_0x20.field_0x1C[lbl_805EF2B8] = 0;
        field_0x20.field_0x80 = lbl_805EF2B8;
        fn_804173A8(field_0x20.field_0x0, &lbl_80580230, 0, 0);
        fn_80417568(field_0x20.field_0x0, field_0x20.field_0x7C);
    }
    for (int i = 1; i < 20; i++) {
        if (field_0xB4[i].field_0x8 != 0 && field_0xB4[i].field_0x3C != 0 &&
            field_0xB4[i].field_0xA8 != lbl_805EF2B8) {
            if (field_0xB4[i].field_0xA4 >= 0) {
                fn_804129D4(field_0xB4[i].field_0xA4);
                field_0xB4[i].field_0xA4 = -1;
            }
            field_0xB4[i].field_0xA4 = fn_80412BFC(field_0xB4[i].field_0x44[lbl_805EF2B8],
                                                   field_0xB4[i].field_0x10, fn_80049B34, 0);
            field_0xB4[i].field_0x44[lbl_805EF2B8] = 0;
            field_0xB4[i].field_0xA8 = lbl_805EF2B8;
            fn_804173A8(field_0xB4[i].field_0x3C, &lbl_80580230, 0, 0);
            fn_80417568(field_0xB4[i].field_0x3C, field_0xB4[i].field_0xA4);
        }
    }

    if (field_0xC.field_0x0 != 0) {
        /* The first update starts the morph; later ones advance it by the elapsed frames. */
        if (!field_0xE28) {
            float frames = (to - from) / 30.0f;
            if (field_0x4 != 0) {
                fn_80456C54(field_0x4, fn_8016F6D8, &frames);
            }
        } else {
            StartMorph(field_0x4, field_0xC.field_0x0);
        }
        if (fn_80172EB8(field_0xE24)) {
            if (field_0x20.field_0x0 != 0) {
                MotionTransform *transform = GetAttachTransform();
                if (transform != 0) {
                    fn_804172D8(field_0x20.field_0x0, &transform->matrix);
                }
            } else {
                RwMatrix matrix;
                if (fn_8016F73C(&matrix)) {
                    RwFrame *frame = static_cast<RwFrame *>(field_0x4->object.parent);
                    fn_8047F72C(&frame->modelling, &matrix, 0);
                    fn_8048722C(static_cast<RwFrame *>(field_0x4->object.parent));
                }
            }
        } else {
            fn_804875B0(static_cast<RwFrame *>(field_0x4->object.parent), &lbl_80580218, 0);
        }
    }

    if (field_0x20.field_0x0 != 0) {
        stMtnRequestCurrentFrame(field_0x20.field_0x0, 0, to);
        fn_80415EA4(field_0x20.field_0x0);
        if (field_0x20.field_0x4 != 0) {
            field_0x20.field_0x4->fn_800159AC();
        }
    }
    if (field_0x20.field_0x0 == 0 && field_0xC.field_0x0 == 0) {
        fn_804875B0(static_cast<RwFrame *>(field_0x4->object.parent), &lbl_80580218, 0);
    }
    for (int i = 1; i < 20; i++) {
        if (field_0xB4[i].field_0x8 != 0 && field_0xB4[i].field_0x3C != 0) {
            stMtnRequestCurrentFrame(field_0xB4[i].field_0x3C, 0, to);
            fn_80415EA4(field_0xB4[i].field_0x3C);
            field_0xB4[i].field_0x40->fn_800159AC();
        }
    }
    field_0xE28 = false;
}

/* Stores in *world the index of the world whose tag (with '!' for '_') name contains: 6 when
 * fn_80172EB8 accepts the name, 4 when no tag matches (behaviour from its body). */
void fn_8016F9E0(s32 *world, const char *name) {
    if (fn_80172EB8(name)) {
        *world = 6;
        return;
    }
    for (int i = 0; i < 15; i++) {
        char tag[0x10];
        /* The land manager's accessor is called and its result discarded, as in LandManager. */
        fn_8003A840();
        strcpy(tag, lbl_8051D208[i].tag);
        for (int j = 0; j < 8; j++) {
            if (tag[j] == '_') {
                tag[j] = '!';
            }
        }
        if (strstr(name, tag) != 0) {
            *world = i;
            return;
        }
    }
    *world = 4;
}

bool UnkActor_80170A9C::fn_8016F88C() {
    bool attached = false;
    field_0xE38 = true;
    RpClump *clump = field_0x4;
    if (clump != 0) {
        SetClumpWorld(fn_800593D0(fn_8003A840(), field_0x0), clump);
        attached = true;
        Singleton<UnkFrameEffectPool_803284B4,
                  CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
            ->AttachEffects(field_0x4);
    }
    for (int i = 1; i < 20; i++) {
        RpClump *part = field_0xB4[i].field_0x8;
        if (part != 0) {
            SetClumpWorld(fn_800593D0(fn_8003A840(), field_0x0), part);
            attached = true;
            Singleton<UnkFrameEffectPool_803284B4,
                      CreateStatic<UnkFrameEffectPool_803284B4> >::Instance()
                ->AttachEffects(field_0xB4[i].field_0x8);
        }
    }
    return attached;
}

/* Matching workaround: the destructor expands this function inline while it also has its
 * out-of-line copy; auto_inline lets the compiler inline it (see the project's other uses). */
#pragma auto_inline on
bool UnkActor_80170A9C::fn_8016F7F4() {
    field_0xE38 = false;
    if (field_0x20.field_0xC != 0) {
        RpWorld *world = fn_8046256C(field_0x20.field_0xC);
        if (world != 0) {
            fn_804623EC(world, field_0x20.field_0xC);
        }
    }
    /* Set again after each part is removed, so the result is always true. */
    bool removed = true;
    for (int i = 1; i < 20; i++) {
        if (field_0xB4[i].field_0x8 != 0) {
            RpWorld *world = fn_8046256C(field_0xB4[i].field_0x8);
            if (world != 0) {
                fn_804623EC(world, field_0xB4[i].field_0x8);
                removed = true;
            }
        }
    }
    return removed;
}
#pragma auto_inline reset

void UnkActor_80170A9C::fn_8016F7D0(UnkActor_80170A9C *target, u32 nodeId) {
    if (target != 0) {
        field_0xA4 = target;
        field_0xA8 = nodeId;
        field_0xAC = 0;
        field_0xB0 = true;
    }
}

bool UnkActor_80170A9C::fn_8016F73C(RwMatrix *matrix) {
    MotionTransform *transform = GetAttachTransform();
    if (transform != 0) {
        fn_80016390(matrix, &transform->matrix);
        return true;
    }
    return false;
}

/* fn_80456C54 callbacks over a clump's atomics: start the morph animation passed as data
 * (fn_8016F70C) or advance it by the frame time that data points to (fn_8016F6D8). */
RpAtomic *fn_8016F70C(RpAtomic *atomic, void *data) {
    fn_804443A0(atomic, static_cast<RpDMorphAnimation *>(data));
    return atomic;
}

RpAtomic *fn_8016F6D8(RpAtomic *atomic, void *data) {
    fn_80444630(atomic, *static_cast<float *>(data));
    return atomic;
}

UnkFrameRef_8016F67C UnkActor_80170A9C::fn_8016F67C(int id) {
    UnkFrameRef_8016F67C result;
    memset(&result, 0, sizeof(result));
    if (field_0x4 != 0) {
        result.frame = fn_80038E84(static_cast<RwFrame *>(field_0x4->object.parent), id);
    }
    return result;
}

void fn_8016F674(float *meter, float value) {
    meter[0] = value;
}

void fn_8016F66C(float *meter, float value) {
    meter[1] = value;
}

void fn_8016F62C(UnkCounters_8016F5B8 *counters) {
    counters->field_0x0[0] = 0;
    counters->field_0x0[1] = 0;
    counters->field_0x0[2] = 0;
    memset(counters->field_0xC, 0, sizeof(counters->field_0xC));
}

/* Adds amount to counter index (0 to 2) and stores lbl_8057D6A0.field_0x88.field_0x8 (a frame
 * count, meaning inferred) as its time; does nothing when amount is 0. */
void fn_8016F5B8(UnkCounters_8016F5B8 *counters, int index, int amount) {
    if (amount == 0) {
        return;
    }
    switch (index) {
    case 0:
        counters->field_0x0[0] += amount;
        break;
    case 1:
        counters->field_0x0[1] += amount;
        break;
    case 2:
        counters->field_0x0[2] += amount;
        break;
    }
    counters->field_0xC[index] = lbl_8057D6A0.field_0x88.field_0x8;
}

void UnkTrails_8016F4E8::fn_8016F4E8() {
    field_0x0 = 0;
    field_0x4 = 0;
    field_0x8 = 0.0f;
    int stageNumber = lbl_8057D6A0.field_0xA8.field_0x0;
    UnkRecord_801E1A24 *stage = &fn_800CBAA4()->field_0x10[fn_80176C04(fn_800B74B4(), stageNumber)];
    for (int i = 0; i < 2; i++) {
        field_0xC[i][0].field_0x0 = stage->field_0x0[i].field_0x0;
        field_0xC[i][0].field_0xC = stage->field_0x0[i].field_0xC;
        for (int j = 0; j < 32; j++) {
            field_0xC[i][j].field_0x18 = false;
        }
    }
}

int fn_8016F3D4(UnkManager_80079808 *manager, const Fn8040Vector3 *position, UnkRotation3 *rotation,
                int index) {
    if (index >= 32) {
        return 0;
    }
    manager->field_0x4 = lbl_8057D6A0.field_0x88.field_0x8;
    manager->field_0x8 = lbl_8057D6A0.field_0x88.field_0xC;
    for (int row = 0; row < 2; row++) {
        manager->field_0xC[row][index].field_0x0 = *position;
        manager->field_0xC[row][index].field_0xC.x = rotation->x;
        manager->field_0xC[row][index].field_0xC.y = rotation->y;
        manager->field_0xC[row][index].field_0xC.z = rotation->z;
        /* Each row's copy is moved 0.1 further along x. */
        manager->field_0xC[row][index].field_0x0.x += 0.1f * row;
        manager->field_0xC[row][index].field_0x18 = true;
    }
    if (manager->field_0x0 < index) {
        manager->field_0x0 = index;
    }
    return 1;
}

int fn_8016F3A0(UnkManager_80079808 *manager) {
    int count = 0;
    for (int i = 0; i < 32; i++) {
        if (manager->field_0xC[0][i].field_0x18) {
            count++;
        }
    }
    return count;
}

const Fn8040Vector3 *fn_8016F380(UnkManager_80079808 *manager, int row) {
    return &manager->field_0xC[row][manager->field_0x0].field_0x0;
}

const UnkRotation3 *fn_8016F360(UnkManager_80079808 *manager, s32 row) {
    return &manager->field_0xC[row][manager->field_0x0].field_0xC;
}

Fn8040Vector3 *fn_8016F344(UnkManager_80079808 *manager, int index, int row) {
    return &manager->field_0xC[row][index].field_0x0;
}

void fn_8016F2DC(s32 *value) {
    int stage = lbl_8057D6A0.field_0xA8.field_0x4;
    fn_800B74B4();
    if (lbl_804C4A18[stage].field_0x8 & 8) {
        *value = 50;
    } else {
        *value = 0;
    }
}

s32 fn_8016F288(s32 *value, int amount) {
    *value += amount;
    int total = *value;
    if (total >= 1000) {
        *value %= 1000;
        return total / 1000;
    }
    if (total < 0) {
        *value = 0;
        return 0;
    }
    return 0;
}

s32 fn_8016F280(const s32 *value) {
    return *value;
}

const s32 &fn_8016F268(const s32 &a, const s32 &b) {
    if (a >= b) {
        return b;
    }
    return a;
}

const s32 &fn_8016F250(const s32 &a, const s32 &b) {
    if (a < b) {
        return b;
    }
    return a;
}

const s32 &fn_8016F21C(const s32 &value, const s32 &low, const s32 &high) {
    return fn_8016F268(fn_8016F250(value, low), high);
}

void fn_8016F1C8(UnkState_8016F0CC *state, int bound) {
    memset(state, 0, sizeof(state->field_0x0));
    for (int i = 0; i < 2; i++) {
        state->field_0x0[i][1] = bound;
    }
}

int fn_8016F1C0(const UnkState_8016F0CC *state) {
    return state->field_0x0[0][1];
}

void fn_8016F178(UnkState_8016F0CC *state, int index, int value) {
    s32 *entry = state->field_0x0[index];
    entry[0] = value;
    entry[0] = fn_8016F21C(entry[0], lbl_805E6808, entry[1]);
}

void fn_8016F0CC(UnkState_8016F0CC *state, int index, int amount) {
    if (amount > 0) {
        for (int i = 0; i < 2; i++) {
            if (state->field_0x0[i][0] >= state->field_0x0[i][1]) {
                return;
            }
        }
    }
    if (state->field_0x0[index][2] <= 0 && (amount > 0 || !lbl_8057D6A0.field_0xA8.field_0x20)) {
        s32 *entry = state->field_0x0[index];
        entry[0] += amount;
        entry[0] = fn_8016F21C(entry[0], lbl_805E6808, entry[1]);
    }
}

void fn_8016F0B4(UnkState_8016F0CC *state, int index) {
    state->field_0x0[index][2]++;
}

void fn_8016F094(UnkState_8016F0CC *state, int index) {
    if (state->field_0x0[index][2] > 0) {
        state->field_0x0[index][2]--;
    }
}

void fn_8016EFE8(UnkCount_8016EF8C *count) {
    if (lbl_8057D6A0.field_0xCC.field_0x59) {
        count->field_0x0 = fn_800BB74C()->field_0x0.field_0x30.field_0x70;
    } else if (lbl_8057D6A0.field_0xCC.field_0x0 == 1) {
        if (fn_80176C3C(fn_800B74B4(), -1)->field_0x0 == 0x2C6) {
            count->field_0x0 = lbl_8057D6A0.field_0xCC.field_0x5C;
        } else {
            count->field_0x0 = fn_800BB74C()->field_0x0.field_0x30.field_0x64;
        }
    } else {
        count->field_0x0 = 5;
    }
    count->field_0x4 = lbl_8057D6A0.field_0x88.field_0x8;
}

/* Adds amount to the count, clamped to 0..99, and when amount is nonzero stores
 * lbl_8057D6A0.field_0x88.field_0x8 with it (a frame count, meaning inferred); returns the
 * count. */
s32 fn_8016EF8C(UnkCount_8016EF8C *count, int amount) {
    if (amount == 0) {
        return count->field_0x0;
    }
    count->field_0x0 += amount;
    if (count->field_0x0 > 99) {
        count->field_0x0 = 99;
    } else if (count->field_0x0 < 0) {
        count->field_0x0 = 0;
    }
    count->field_0x4 = lbl_8057D6A0.field_0x88.field_0x8;
    return count->field_0x0;
}

s32 fn_8016EF84(const UnkCount_8016EF8C *count) {
    return count->field_0x0;
}

u32 fn_8016EF7C(const UnkCount_8016EF8C *count) {
    return count->field_0x4;
}

void fn_8016EF74(s32 *value, int amount) {
    *value = amount;
}

s32 fn_8016EF38(s32 *value, int amount) {
    *value += amount;
    if (*value >= 999) {
        *value = 999;
    } else if (*value < 0) {
        *value = 0;
    }
    return *value;
}

s32 fn_8016EF30(const s32 *value) {
    return *value;
}

void fn_8016EF10(UnkEntry_80178B5C *entry) {
    entry->field_0x0 = 0;
    entry->field_0x4 = 0;
    entry->field_0x8 = 0;
    entry->field_0x10 = 0;
    entry->field_0x14 = 0;
    entry->field_0x18 = 0;
}

void fn_8016EF08(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x0 = value;
}

void fn_8016EF00(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x4 = value;
}

void fn_8016EEF8(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x8 = value;
}

void fn_8016EEF0(UnkEntry_80178B5C *entry, int value) {
    entry->field_0xC = value;
}

void fn_8016EEE8(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x10 = value;
}

void fn_8016EEE0(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x14 = value;
}

void fn_8016EED8(UnkEntry_80178B5C *entry, int value) {
    entry->field_0x18 = value;
}

s32 fn_8016EED0(const UnkEntry_80178B5C *entry) {
    return entry->field_0x0;
}

s32 fn_8016EEC8(const UnkEntry_80178B5C *entry) {
    return entry->field_0x8;
}

s32 fn_8016EEC0(const UnkEntry_80178B5C *entry) {
    return entry->field_0xC;
}
