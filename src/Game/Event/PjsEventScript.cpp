/* The script of an event: PjsEventScript (USA (GUPE8P) 0x80173C70-0x80174234). File name inferred
 * from the class. The original's name probably began differently: the North American Xbox release
 * links the file (0x229400) between those of TPjsEventActionManager (0x2285B0) and
 * TPjsEventActionModelMotion (0x229790), and most files of this folder in alphabetical order.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * Why it is a file of its own: the North American Xbox release repeats the constant 0.0001f once
 * per source file, in front of the data that the file's code uses, and one copy (0x46E040) stands
 * between the event manager's data and the two texts that this file uses there. On the GameCube the
 * linker keeps the whole .rodata of the file before it, whose Update addresses its strings from the
 * start of the section, and that section has no type name of boost::detail::sp_counted_base
 * (0x804C3C90-0x804C3DB0). The compiler writes the name into every file that uses
 * MessageManager::Instance, as EntryMessage does, because the accessor's static object has a
 * weak_ptr to destroy. */
#include "Game/Event/PjsEventScript.h"
#include "Game/Stage/FogData.h"
#include "Game/Event/PjsEventActionFade.h"
#include "Game/Event/EventControl.h"
#include "Game/Event/PjsEventActionManager.h"
#include "Game/Event/PjsEventActionScene.h"
#include "Game/System/Memory.h"
#include "Game/System/FileManager.h"
#include "Game/Common/MessageManager.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/System/Endian.h"
#include <cstdio>

using SonicteamUSA::System::Camera::CameraScreenManager;

PjsEventScript::PjsEventScript() {
    m_script = 0;
}

PjsEventScript::~PjsEventScript() {
    Release();
}

bool PjsEventScript::Load() {
    sprintf(m_path, "event/event%04d.scr", TPjsEventActionData::s_eventId);
    FileRequest request;
    request.path = m_path;
    request.data = 0;
    request.size = 0;
    request.userData = this;
    request.callback = OnLoaded;
    FogData::Instance()->m_isSuspended = true;
    m_savedFarPlane = CameraScreenManager::Instance()->m_camera->farPlane;
    CameraScreenManager::Instance()->SetFarPlane(30000.0f);
    if (FileManager::Instance()->LoadAsync(&request, READ_PRIORITY_NORMAL)) {
        m_state = STATE_LOADING;
        return true;
    }
    m_state = STATE_NONE;
    return false;
}

bool PjsEventScript::Release() {
    m_state = STATE_NONE;
    FogData::Instance()->m_isSuspended = false;
    CameraScreenManager::Instance()->SetFarPlane(m_savedFarPlane);
    if (m_script) {
        FreeMemory(m_script);
        m_script = 0;
        return true;
    }
    return false;
}

void PjsEventScript::OnLoaded(FileRequest *request) {
    PjsEventScript *script = static_cast<PjsEventScript *>(request->userData);
    script->m_state = STATE_LOADED;
    script->m_script = static_cast<PjsEventScriptData *>(request->data);
    SwapEventScript(script->m_script);
}

void SwapEventScript(PjsEventScriptData *script) {
#ifndef PLATFORM_PS2
    if (!script) {
        return;
    }
    SwapWords(&script->eventId, 4);
    SwapWords(&script->entryCount, 4);
    SwapWords(script->positions, sizeof(script->positions));
    int i;
    PjsEventScriptEntry *entry = script->entries;
    for (i = 0; i < script->entryCount; i++) {
        SwapWords(&entry->field_0x0, 4);
        SwapWords(&entry->frame, 4);
        SwapWords(&entry->messageId, 4);
        SwapWords(&entry->voiceId, 4);
        SwapWords(&entry->soundId, 4);
        SwapWords(&entry->effectFrameId, 4);
        SwapWords(&entry->startsEffect, 4);
        SwapWords(&entry->effectId, 4);
        SwapWords(&entry->fadeKind, 4);
        //! @bug farPlane is not swapped: the 15000 of event 8004 is read as a negative number and
        //! ignored, and the 50000 of event 8001 as 1354956800.
        entry++;
    }
#endif
}

bool PjsEventScript::Update(int sceneId, float frame, float previousFrame) const {
    if (m_state != STATE_LOADED) {
        return false;
    }
    PjsEventScriptEntry *entries = m_script->entries;
    for (int i = 0; i < m_script->entryCount; i++) {
        if (entries[i].frame > previousFrame && entries[i].frame <= frame) {
            if (entries[i].messageId >= 0) {
                EntryMessage(entries[i].messageId);
            }
            if (entries[i].voiceId >= 0) {
                AudioManager::Instance()->PlaySerif(entries[i].voiceId, -1, -1);
            }
            if (entries[i].soundId >= 0) {
                AudioManager::Instance()->Play(entries[i].soundId, 0, 0);
            }
            if (entries[i].songFileName[0] != 0) {
                AudioManager::Instance()->PlayJingle(entries[i].songFileName);
            }
            if (entries[i].effectFrameId > 0) {
                if (EventControl::Instance()->GetManager() != 0) {
                    TPjsEventActionScene *scene =
                        EventControl::Instance()->GetManager()->GetScene();
                    if (scene) {
                        scene->SpawnFrameEffect(entries[i].effectFrameId,
                                                entries[i].startsEffect != 0, entries[i].effectId);
                    }
                }
            }
            if (entries[i].fadeKind > 0) {
                TPjsEventActionFade::Create(entries[i].fadeKind);
            }
            if (entries[i].farPlane > 1) {
                CameraScreenManager::Instance()->SetFarPlane(entries[i].farPlane);
            }
            return true;
        }
    }
    return true;
}

bool PjsEventScript::EntryMessage(int id) const {
    if (MessageManager::Instance()->IsEnabled() == false) {
        MessageManager::Instance()->Enable();
        MessageManager::Instance()->EntryMessage(id, 0, 1, 0);
        MessageManager::Instance()->Disable();
    }
    return false;
}
