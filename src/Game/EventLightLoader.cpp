/* EventLightLoader: .SNN event-scene light animation loader (USA (GUPE8P) 0x8022873C-0x802289D8;
 * file and class names inferred). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/EventLightLoader.h"
#include "Game/FileName.h"
#include "Game/TOneFile.h"
#include "Game/UnkCameraResource_80011CE8.h"
#include "Game/AllocateMemory.h"
#include "Game/GameState.h"
#include "Game/UnkLightAnim_80048A44.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

/* Matching workaround: #pragma dont_inline on for the whole file, as in Game/fn_80171B38.cpp (see
 * there). Load calls nFileName::CheckFileExt, the destructor calls Unload, and OnLoaded and
 * SetFrame call Update, all of them in the PS2 release (SLUS-21261) as well. */
#pragma dont_inline on

/* Global .sdata2 string literal also referenced by TPjsEventActionScene::fn_80170EC4. */
const char kSnnExtension[] = ".SNN";

EventLightLoader::EventLightLoader() {
    m_motion = 0;
    m_data = 0;
    m_lightAnim = 0;
    m_frame = 0.0f;
    m_finished = false;
    m_loading = false;
    m_fileName[0] = 0;
}

EventLightLoader::~EventLightLoader() {
    Unload();
}

void EventLightLoader::Unload() {
    if (m_lightAnim != 0) {
        delete m_lightAnim;
        m_lightAnim = 0;
    }
    if (m_data != 0) {
        FreeMemory(m_data);
        m_data = 0;
    }
}

bool EventLightLoader::Load(TOneFile *archive, int index) {
    if (nFileName::CheckFileExt(archive->GetEntry(index)->name, kSnnExtension)) {
        m_loading = true;
        std::strcpy(m_fileName, archive->GetEntry(index)->name);
        archive->OneFileLoadData(index, OnLoaded, this);
        return true;
    }
    return false;
}

bool EventLightLoader::IsLoading() const {
    return m_loading;
}

void EventLightLoader::SetFrame(float frame) {
    if (m_lightAnim != 0) {
        m_frame = frame;
        Update();
    }
}

void EventLightLoader::Update() {
    if (m_frame < 0.0f) {
        return;
    }
    if (m_lightAnim->Update(1.0f / static_cast<float>(g_gameState.refreshRate)) != 0) {
        m_finished = true;
    }
}

void EventLightLoader::OnLoaded(void *data, void *user) {
    EventLightLoader *self = static_cast<EventLightLoader *>(user);
    self->m_data = data;
    if (fn_80010648(self->m_data) != 0) {
        /* Kind 4: the data of the loaded file's NSML chunk, or null when it has none. */
        self->m_motion = static_cast<const UnkCameraMotion_80012510 *>(
            fn_80011CE8(static_cast<UnkCameraResource_80011CE8 *>(self->m_data), 4));
    }
    self->m_lightAnim =
        new UnkLightAnim_80048A44(self->m_motion, UnkLightAnim_80048A44::KIND_ENTRY, 0, NULL);
    self->Update();
    self->m_loading = false;
}
