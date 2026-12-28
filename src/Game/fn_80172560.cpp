/* The scene's first actor table class (UnkSceneTableA_80170C58) and the event model lists (USA
 * (GUPE8P) 0x80172560..0x80172EE8; original file name unknown). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). Function names are
 * placeholders unless stated. */
#include "Game/PjsEventPlayerList.h"
#include "Game/TPjsEventActionScene.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkPackList_801702E4.h"
#include "Game/UnkObject_80051734.h"
#include "Game/TTextureChange.h"
#include "Game/FileName.h"
#include "Game/TOneFile.h"
#include "Game/TGameDefaultParam.h"
#include "Game/PjsEventCt.h"
#include "Game/EffectElement.h"
#include "Game/AllocateMemory.h"
#include "Game/StageStatus.h"
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* Longer names come before their prefixes (SOLDIERS before SOLDIER) because the lookup takes
 * the first name a file name contains. */
const UnkEventModel_804C39E0 lbl_804C39E0[EVENT_MODEL_COUNT] = {
    {"BKBOSS!2C", WORLD_OL, 1.0f},     {"BKBOSS!4C", WORLD_OL, 1.0f},
    {"BKGIANT", WORLD_OL, 1.0f},       {"BKSOLDIER", WORLD_OL, 1.0f},
    {"BKWINGL", WORLD_OL, 1.0f},       {"BKWINGS", WORLD_OL, 1.0f},
    {"SHADOW!ROBOT", WORLD_OL, 1.0f},  {"SOLDIERS!GRIP", WORLD_OL, 1.0f},
    {"SOLDIERS", WORLD_OL, 1.0f},      {"SOLDIER!ARMED", WORLD_OL, 1.0f},
    {"SOLDIER!GRIP", WORLD_OL, 1.0f},  {"SOLDIERO", WORLD_OL, 1.0f},
    {"SOLDIER", WORLD_OL, 1.0f},       {"AMYL", WORLD_OL, 1.0f},
    {"AMY", WORLD_OL, 1.0f},           {"BEE", WORLD_OL, 1.0f},
    {"BKLARVA", WORLD_OL, 1.0f},       {"BLACKDOOMG", WORLD_G, 1.0f},
    {"BLACKDOOMN", WORLD_OL, 1.0f},    {"DOOMSEYE", WORLD_OL, 1.0f},
    {"EFFSUPERSHADOW", WORLD_G, 1.0f}, {"EGGMANGC", WORLD_OL, 1.0f},
    {"EGGMANL", WORLD_OL, 1.0f},       {"EGGMAN", WORLD_OL, 1.0f},
    {"ESPIOGC", WORLD_OL, 1.0f},       {"ESPIO", WORLD_OL, 1.0f},
    {"EV!DAITORYO", WORLD_OL, 1.0f},   {"EV!GERALD", WORLD_OL, 1.0f},
    {"EV!MARIA", WORLD_OL, 1.0f},      {"EV!OPERATOR!A", WORLD_OL, 1.0f},
    {"EV!OPERATOR!B", WORLD_OL, 1.0f}, {"EV!OPERATOR!C", WORLD_OL, 1.0f},
    {"EV!OPERATOR!D", WORLD_OL, 1.0f}, {"EV!OPERATOR!E", WORLD_OL, 1.0f},
    {"EV!OPERATOR!F", WORLD_OL, 1.0f}, {"EV!OPERATOR!G", WORLD_OL, 1.0f},
    {"EV!OPERATOR!H", WORLD_OL, 1.0f}, {"EV!OPERATOR!O", WORLD_OL, 1.0f},
    {"EV!SIREIKAN1", WORLD_OL, 1.0f},  {"EV!SIREIKAN2", WORLD_OL, 1.0f},
    {"KNUCKLESL", WORLD_OL, 1.0f},     {"KNUCKLES", WORLD_OL, 1.0f},
    {"OMEGA", WORLD_OL, 1.0f},         {"ROUGEL2", WORLD_OL, 1.0f},
    {"ROUGEL", WORLD_OL, 1.0f},        {"ROUGE", WORLD_OL, 1.0f},
    {"SUPERSHADOW", WORLD_OL, 1.0f},   {"SUPERSHABE", WORLD_OL, 1.0f},
    {"SHADOWL", WORLD_OL, 1.0f},       {"SHADOW", WORLD_OL, 1.0f},
    {"SONICL", WORLD_OL, 1.0f},        {"SONIC", WORLD_OL, 1.0f},
    {"TAILSGC", WORLD_OL, 1.0f},       {"TAILSL", WORLD_OL, 1.0f},
    {"TAILS", WORLD_OL, 1.0f},         {"VECTOR", WORLD_OL, 1.0f},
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
        ReleaseActor(i);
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

bool UnkSceneTableA_80170C58::fn_801729F0(TOneFile *archive, int index) {
    const char *name = archive->GetEntry(index)->name;
    if (nFileName::CheckFileExt(name, ".DFF")) {
        UnkSceneActorA_80170C58 *record = fn_801726A0(name);
        record->field_0x34->fn_80170730(archive, index);
        record->field_0x34->m_worldIndex = lbl_804C39E0[fn_80172E24(name)].worldIndex;
        record->field_0x34->field_0xE30 = lbl_804C39E0[fn_80172E24(name)].opacity;
    } else if (nFileName::CheckFileExt(archive->GetEntry(index)->name, ".MTN")) {
        UnkSceneActorA_80170C58 *record = fn_801726A0(name);
        record->field_0x34->fn_80170540(archive, index, fn_80172868(name),
                                        ParseEventCutNumber(name));
    } else if (nFileName::CheckFileExt(archive->GetEntry(index)->name, ".BON")) {
        fn_801726A0(name)->field_0x34->fn_801703EC(archive, index);
    } else if (nFileName::CheckFileExt(archive->GetEntry(index)->name, ".DMA")) {
        fn_801726A0(name)->field_0x34->fn_8017061C(archive, index);
    } else {
        return false;
    }
    return true;
}

void UnkSceneTableA_80170C58::fn_80172930() {
    for (int i = 0; i < 64; i++) {
        if (field_0x0[i].field_0x0[0] != 0) {
            UnkSceneActorA_80170C58 *record = &field_0x0[i];
            /* The original tests the record's address (USA (GUPE8P) 0x8017295C; also the North
             * American Xbox release, 0x22CB15). */
            if (record != 0) {
                UnkActor_80170A9C *modelActor = FindModelActor(record);
                if (modelActor != 0) {
                    record->field_0x34->fn_8016F7D0(modelActor, 0x1E);
                }
            }
        }
    }
}

int UnkSceneTableA_80170C58::fn_80172868(const char *name) {
    int number = 0;
    char *copy = CopyNameWithoutExtension(name);
    char *found = strstr(copy, lbl_805E6830[0]);
    if (found != NULL) {
        /* The digits follow the five characters of "CLONE". */
        number = (found[5] - '0') * 10 + found[6] - '0';
    }
    FreeMemory(copy);
    return number;
}

UnkSceneActorA_80170C58 *UnkSceneTableA_80170C58::fn_801726A0(const char *fileName) {
    int i;
    int freeIndex = -1;
    const char *name =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->SkipEbn(
            fileName);
    /* The actor name: the file name after its prefix, cut at the first '.' after the first
     * character and before "!LOCATOR", "CLONE" and "_CT". */
    char *actorName = CopyNameWithoutExtension(name);
    char *tag = strstr(actorName, "!LOCATOR");
    if (tag != NULL) {
        *tag = '\0';
    }
    tag = strstr(actorName, lbl_805E6830[0]);
    if (tag != NULL) {
        *tag = '\0';
    }
    tag = strstr(actorName, g_eventCutTag);
    if (tag != NULL) {
        *tag = '\0';
    }
    for (i = 0; i < 64; i++) {
        if (field_0x0[i].field_0x0[0] == 0) {
            if (freeIndex < 0) {
                freeIndex = i;
            }
        } else if (strcmp(field_0x0[i].field_0x0, actorName) == 0) {
            FreeMemory(actorName);
            return &field_0x0[i];
        }
    }
    if (freeIndex < 0) {
        FreeMemory(actorName);
        return NULL;
    }
    strcpy(field_0x0[freeIndex].field_0x0, actorName);
    field_0x0[freeIndex].field_0x2C = fn_80172E24(actorName);
    field_0x0[freeIndex].field_0x30 = fn_80172D90(actorName);
    FreeMemory(actorName);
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
