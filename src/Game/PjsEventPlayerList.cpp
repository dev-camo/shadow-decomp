/* The players of the event scenes (USA (GUPE8P) 0x80172560..0x80172EE8): PjsEventPlayerList and the
 * table of the players. File name inferred from the class; the North American Xbox release links
 * the files of the camera, the center, the light, the objects and the players in the alphabetical
 * order of these words (0x22BA00-0x22CFF2). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/PjsEventPlayerList.h"
#include "Game/TPjsEventActionScene.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkPackList_801702E4.h"
#include "Game/UnkObject_80051734.h"
#include "Game/TTextureChange.h"
#include "Game/FileName.h"
#include "Game/TOneFile.h"
#include "Game/TGameDefaultParam.h"
#include "Game/PjsEventUtility.h"
#include "Game/EffectElement.h"
#include "Game/AllocateMemory.h"
#include "Game/StageStatus.h"
#include <cstring>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* A word that contains another one comes before it (SOLDIERS before SOLDIER), because
 * GetEventPlayerId takes the first word that a file name contains. */
const PjsEventPlayer g_eventPlayers[EVENT_PLAYER_COUNT] = {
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

const char *g_eventFacePartTags[FACE_PART_COUNT] = {"", "CHEEK", "EYEL", "HEAD"};

const char *g_eventCloneTag = "CLONE";

bool IsEventPlayer(const char *fileName) {
    if (GetEventPlayerId(fileName) != EVENT_PLAYER_NONE) {
        return true;
    }
    return false;
}

PjsEventPlayerId GetEventPlayerId(const char *fileName) {
    int i;
    const char *name =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->SkipEbn(
            fileName);
    for (i = 0; i < EVENT_PLAYER_COUNT; i++) {
        if (strstr(fileName, g_eventPlayers[i].name) != NULL) {
            return static_cast<PjsEventPlayerId>(i);
        }
        if (strstr(name, g_eventPlayers[i].name) != NULL) {
            return static_cast<PjsEventPlayerId>(i);
        }
    }
    return EVENT_PLAYER_NONE;
}

PjsEventFacePart PjsEventPlayerList::GetFacePart(const char *fileName) {
    int i;
    const char *name =
        Singleton<UnkPackList_801702E4, CreateStatic<UnkPackList_801702E4> >::Instance()->SkipEbn(
            fileName);
    for (i = FACE_PART_CHEEK; i < FACE_PART_COUNT; i++) {
        if (strstr(fileName, g_eventFacePartTags[i]) != NULL) {
            return static_cast<PjsEventFacePart>(i);
        }
        if (strstr(name, g_eventFacePartTags[i]) != NULL) {
            return static_cast<PjsEventFacePart>(i);
        }
    }
    return FACE_PART_NONE;
}

PjsEventPlayerList::PjsEventPlayerList() {
    memset(m_entries, 0, sizeof(m_entries));
    m_previousFrame = 0.0f;
    m_frame = 0.0f;
}

PjsEventPlayerList::~PjsEventPlayerList() {
    Release();
}

void PjsEventPlayerList::Release() {
    for (int i = 0; i < ENTRY_MAX; i++) {
        ReleaseEntry(i);
    }
}

bool PjsEventPlayerList::IsLoading() {
    for (int i = 0; i < ENTRY_MAX; i++) {
        if (m_entries[i].actor != 0 && m_entries[i].actor->IsLoading()) {
            return true;
        }
    }
    return false;
}

bool PjsEventPlayerList::Load(TOneFile *archive, int index) {
    const char *name = archive->GetEntry(index)->name;
    if (nFileName::CheckFileExt(name, ".DFF")) {
        Entry *entry = FindOrCreateEntry(name);
        entry->actor->LoadClump(archive, index);
        entry->actor->m_worldIndex = g_eventPlayers[GetEventPlayerId(name)].worldIndex;
        entry->actor->m_opacity = g_eventPlayers[GetEventPlayerId(name)].opacity;
    } else if (nFileName::CheckFileExt(archive->GetEntry(index)->name, ".MTN")) {
        Entry *entry = FindOrCreateEntry(name);
        entry->actor->LoadMotion(archive, index, GetCloneNumber(name), GetEventCutNumber(name));
    } else if (nFileName::CheckFileExt(archive->GetEntry(index)->name, ".BON")) {
        FindOrCreateEntry(name)->actor->LoadBone(archive, index);
    } else if (nFileName::CheckFileExt(archive->GetEntry(index)->name, ".DMA")) {
        FindOrCreateEntry(name)->actor->LoadDMorph(archive, index);
    } else {
        return false;
    }
    return true;
}

void PjsEventPlayerList::AttachFaceParts() {
    for (int i = 0; i < ENTRY_MAX; i++) {
        if (m_entries[i].name[0] != 0) {
            Entry *entry = &m_entries[i];
            /* The original tests the entry's address (USA (GUPE8P) 0x8017295C; also the North
             * American Xbox release, 0x22CB15). */
            if (entry != 0) {
                TPjsEventActionModelMotion *body = FindBodyActor(entry);
                if (body != 0) {
                    entry->actor->AttachTo(body, 0x1E);
                }
            }
        }
    }
}

int PjsEventPlayerList::GetCloneNumber(const char *fileName) {
    int number = 0;
    char *copy = CopyNameWithoutExtension(fileName);
    char *found = strstr(copy, g_eventCloneTag);
    if (found != NULL) {
        /* The digits follow the five characters of "CLONE". */
        number = (found[5] - '0') * 10 + found[6] - '0';
    }
    FreeMemory(copy);
    return number;
}

PjsEventPlayerList::Entry *PjsEventPlayerList::FindOrCreateEntry(const char *fileName) {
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
    tag = strstr(actorName, g_eventCloneTag);
    if (tag != NULL) {
        *tag = '\0';
    }
    tag = strstr(actorName, g_eventCutTag);
    if (tag != NULL) {
        *tag = '\0';
    }
    for (i = 0; i < ENTRY_MAX; i++) {
        if (m_entries[i].name[0] == 0) {
            if (freeIndex < 0) {
                freeIndex = i;
            }
        } else if (strcmp(m_entries[i].name, actorName) == 0) {
            FreeMemory(actorName);
            return &m_entries[i];
        }
    }
    if (freeIndex < 0) {
        FreeMemory(actorName);
        return NULL;
    }
    strcpy(m_entries[freeIndex].name, actorName);
    m_entries[freeIndex].playerId = GetEventPlayerId(actorName);
    m_entries[freeIndex].facePart = GetFacePart(actorName);
    FreeMemory(actorName);
    m_entries[freeIndex].actor = new TPjsEventActionModelMotion(m_entries[freeIndex].name, m_scene);
    return &m_entries[freeIndex];
}

void PjsEventPlayerList::SetVisible(bool visible) {
    for (int i = 0; i < ENTRY_MAX; i++) {
        if (m_entries[i].name[0] != 0 && m_entries[i].actor != 0) {
            if (visible) {
                m_entries[i].actor->Show();
            } else {
                m_entries[i].actor->Hide();
            }
        }
    }
}

void PjsEventPlayerList::Update(float frame) {
    m_previousFrame = m_frame;
    m_frame = frame;
    /* The parts of the faces follow the bodies that they are attached to. */
    for (int i = 0; i < ENTRY_MAX; i++) {
        if (m_entries[i].name[0] != 0 && m_entries[i].actor != 0 &&
            m_entries[i].facePart == FACE_PART_NONE) {
            m_entries[i].actor->Update(m_previousFrame, m_frame);
        }
    }
    for (int i = 0; i < ENTRY_MAX; i++) {
        if (m_entries[i].name[0] != 0 && m_entries[i].actor != 0 &&
            m_entries[i].facePart != FACE_PART_NONE) {
            m_entries[i].actor->Update(m_previousFrame, m_frame);
        }
    }
}
