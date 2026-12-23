/* The scene's first actor table class (UnkSceneTableA_80170C58) and the event model lists (USA
 * (GUPE8P) 0x80172560..0x80172EE8; original file name unknown). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). Function names are
 * placeholders unless stated. */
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

/* Longer names come before their prefixes (SOLDIERS before SOLDIER) because the lookup takes
 * the first name a file name contains. */
const UnkEventModel_804C39E0 lbl_804C39E0[EVENT_MODEL_COUNT] = {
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

const char *lbl_8052BA58[FACE_PART_COUNT] = {"", "CHEEK", "EYEL", "HEAD"};

const char *lbl_805E6830[2] = {"CLONE", NULL};

float lbl_805E6838[2] = {58.0f, 44.0f};

bool fn_80172EB8(const char *name) {
    if (fn_80172E24(name) != EVENT_MODEL_NONE) {
        return true;
    }
    return false;
}

UnkEventModelId_80172E24 fn_80172E24(const char *name) {
    int i;
    const char *shortName =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->SkipEbn(
            name);
    for (i = 0; i < EVENT_MODEL_COUNT; i++) {
        if (strstr(name, lbl_804C39E0[i].name) != NULL) {
            return static_cast<UnkEventModelId_80172E24>(i);
        }
        if (strstr(shortName, lbl_804C39E0[i].name) != NULL) {
            return static_cast<UnkEventModelId_80172E24>(i);
        }
    }
    return EVENT_MODEL_NONE;
}

UnkFacePart_80172D90 UnkSceneTableA_80170C58::fn_80172D90(const char *name) {
    int i;
    const char *shortName =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->SkipEbn(
            name);
    for (i = FACE_PART_CHEEK; i < FACE_PART_COUNT; i++) {
        if (strstr(name, lbl_8052BA58[i]) != NULL) {
            return static_cast<UnkFacePart_80172D90>(i);
        }
        if (strstr(shortName, lbl_8052BA58[i]) != NULL) {
            return static_cast<UnkFacePart_80172D90>(i);
        }
    }
    return FACE_PART_NONE;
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

bool UnkSceneTableA_80170C58::fn_801729F0(UnkFile_8004CFB0 *archive, int index) {
    const char *name = fn_8004CA28(archive, index)->name;
    if (HasExtension(name, ".DFF")) {
        UnkSceneActorA_80170C58 *record = fn_801726A0(name);
        record->field_0x34->fn_80170730(archive, index);
        record->field_0x34->field_0x0 = lbl_804C39E0[fn_80172E24(name)].worldIndex;
        record->field_0x34->field_0xE30 = lbl_804C39E0[fn_80172E24(name)].opacity;
    } else if (HasExtension(fn_8004CA28(archive, index)->name, ".MTN")) {
        UnkSceneActorA_80170C58 *record = fn_801726A0(name);
        record->field_0x34->fn_80170540(archive, index, fn_80172868(name), fn_80329524(name));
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
    /* The face parts update last. */
    for (int i = 0; i < 64; i++) {
        if (field_0x0[i].field_0x0[0] != 0 && field_0x0[i].field_0x34 != 0 &&
            field_0x0[i].field_0x30 == FACE_PART_NONE) {
            field_0x0[i].field_0x34->fn_8016FAAC(field_0xE00, field_0xE04);
        }
    }
    for (int i = 0; i < 64; i++) {
        if (field_0x0[i].field_0x0[0] != 0 && field_0x0[i].field_0x34 != 0 &&
            field_0x0[i].field_0x30 != FACE_PART_NONE) {
            field_0x0[i].field_0x34->fn_8016FAAC(field_0xE00, field_0xE04);
        }
    }
}
