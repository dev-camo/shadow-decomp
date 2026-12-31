/* The objects of the event scenes, PjsEventObjectList (USA (GUPE8P) 0x80171FE0..0x80172560). File
 * name inferred from the class (see PjsEventPlayerList.cpp). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Event/PjsEventObjectList.h"
#include "Game/Event/EventControl.h"
#include "Game/Event/TPjsEventActionScene.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Event/EventPackList.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/System/TTextureChange.h"
#include "Game/System/FileName.h"
#include "Game/System/TOneFile.h"
#include "Game/Common/TGameDefaultParam.h"
#include "Game/Event/PjsEventUtility.h"
#include "Game/Effect/EffectElement.h"
#include "Game/System/AllocateMemory.h"
#include "Game/Stage/Status/StageStatus.h"
#include <cstring>

PjsEventObjectList::PjsEventObjectList() {
    memset(m_entries, 0, sizeof(m_entries));
    m_previousFrame = 0.0f;
    m_frame = 0.0f;
}

PjsEventObjectList::~PjsEventObjectList() {
    Release();
}

void PjsEventObjectList::Release() {
    for (int i = 0; i < ENTRY_MAX; i++) {
        ReleaseEntry(i);
    }
}

bool PjsEventObjectList::IsLoading() {
    for (int i = 0; i < ENTRY_MAX; i++) {
        if (m_entries[i].actor && m_entries[i].actor->IsLoading()) {
            return true;
        }
    }
    return false;
}

bool PjsEventObjectList::Load(TOneFile *archive, int index) {
    const char *name = archive->GetEntry(index)->name;
    if (nFileName::CheckFileExt(name, ".DFF")) {
        FindOrCreateEntry(name)->actor->LoadClump(archive, index);
    } else if (nFileName::CheckFileExt(archive->GetEntry(index)->name, ".MTN")) {
        Entry *entry = FindOrCreateEntry(name);
        entry->actor->LoadMotion(archive, index, 0, GetEventCutNumber(name));
    } else if (nFileName::CheckFileExt(archive->GetEntry(index)->name, ".BON")) {
        FindOrCreateEntry(name)->actor->LoadBone(archive, index);
    } else {
        EventControl::Instance()->LogMessage(
            "[%s]...ヘンなデータがオブジェクトとして読まれてる可能性あり", name);
        return false;
    }
    return true;
}

PjsEventObjectList::Entry *PjsEventObjectList::FindOrCreateEntry(const char *fileName) {
    int i;
    int freeIndex = -1;
    const char *name = EventPackListSingleton::Instance()->SkipEbn(fileName);
    /* The actor name: the file name after its prefix, cut at the first '.' after the first
     * character and before "_CT". */
    char *actorName = CopyNameWithoutExtension(name);
    char *tag = strstr(actorName, g_eventCutTag);
    if (tag) {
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
    FreeMemory(actorName);
    m_entries[freeIndex].actor = new TPjsEventActionModelMotion(m_entries[freeIndex].name, m_scene);
    return &m_entries[freeIndex];
}

void PjsEventObjectList::SetVisible(bool visible) {
    for (int i = 0; i < ENTRY_MAX; i++) {
        if (m_entries[i].name[0] != 0 && m_entries[i].actor) {
            if (visible) {
                m_entries[i].actor->Show();
            } else {
                m_entries[i].actor->Hide();
            }
        }
    }
}

void PjsEventObjectList::Update(float frame) {
    if (frame < 0.0f) {
        frame = 0.0f;
    }
    m_previousFrame = m_frame;
    m_frame = frame;
    for (int i = 0; i < ENTRY_MAX; i++) {
        if (m_entries[i].name[0] != 0 && m_entries[i].actor) {
            m_entries[i].actor->Update(m_previousFrame, m_frame);
        }
    }
}
