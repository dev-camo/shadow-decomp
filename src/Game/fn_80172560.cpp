/* The scene's first actor table class (UnkSceneTableA_80170C58), the event model lists and the
 * event globals (USA (GUPE8P) 0x80172560..0x80172F48; original file name unknown). Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). Function
 * names are placeholders unless stated. */
#include "Game/TPjsEventActionScene.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkPackList_801702E4.h"
#include "Game/UnkObject_80051734.h"
#include "Game/TTextureChange.h"
#include "Game/UnkArchive_8004CA28.h"
#include "Game/TGameDefaultParam.h"
#include "Game/PjsEventCt.h"
#include "Game/EffectElement.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkManager_80079808.h"
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The event globals declared in TPjsEventActionManager.h and UnkManager_80170D8C.h, in their
 * USA (GUPE8P) address order. The actor, scene and camera track files use them too. */
RwV3d lbl_80580218;
RwV3d lbl_80580224;
Fn8040Vector3 lbl_80580230;
int lbl_805EF2A0;
int lbl_805EF2A4;
float lbl_805EF2A8;
TPjsEventActionScene *lbl_805EF2AC[2];
/* Set while the event's frame value is being reset (meaning unknown; placeholder name). */
u8 lbl_805EF2B4;
bool lbl_805EF2B5;
int lbl_805EF2B8;
bool lbl_805EF2BC;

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

const char *lbl_805E6830[2] = {"CLONE", NULL};

float lbl_805E6838[2] = {58.0f, 44.0f};

/* The manager passed in is not read. */
void fn_80172EE8(TPjsEventActionManager *manager) {
    lbl_805EF2A0 = -1;
    lbl_805EF2A4 = -1;
    lbl_805EF2A8 = 0.0f;
    memset(lbl_805EF2AC, 0, sizeof(lbl_805EF2AC));
    memset(&lbl_80580218, 0, sizeof(lbl_80580218));
    lbl_805EF2B4 = 0;
}

bool fn_80172EB8(const char *name) {
    if (fn_80172E24(name) != -1) {
        return true;
    }
    return false;
}

int fn_80172E24(const char *name) {
    int i;
    const char *shortName =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->SkipEbn(
            name);
    for (i = 0; i < 0x38; i++) {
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
    int i;
    const char *shortName =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->SkipEbn(
            name);
    for (i = 1; i < 4; i++) {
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
