/* The light of the event scenes: PjsEventLight (USA (GUPE8P) 0x8022873C..0x802289D8). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/PjsEventLight.h"
#include "Game/FileName.h"
#include "Game/TOneFile.h"
#include "Game/UnkCameraResource_80011CE8.h"
#include "Game/AllocateMemory.h"
#include "Game/GameState.h"
#include "Game/UnkLightAnim_80048A44.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

/* Matching workaround: #pragma dont_inline on for the whole file, as in Game/PjsEventCamera.cpp
 * (see there). Load calls nFileName::CheckFileExt, the destructor calls Release, and OnLoaded and
 * SetFrame call Update, all of them in the PS2 release (SLUS-21261) as well. */
#pragma dont_inline on

const char g_snnExtension[] = ".SNN";

PjsEventLight::PjsEventLight() {
    m_motion = 0;
    m_data = 0;
    m_lightAnim = 0;
    m_frame = 0.0f;
    m_isFinished = false;
    m_isLoading = false;
    m_fileName[0] = '\0';
}

PjsEventLight::~PjsEventLight() {
    Release();
}

void PjsEventLight::Release() {
    if (m_lightAnim != 0) {
        delete m_lightAnim;
        m_lightAnim = 0;
    }
    if (m_data != 0) {
        FreeMemory(m_data);
        m_data = 0;
    }
}

bool PjsEventLight::Load(TOneFile *archive, int index) {
    if (nFileName::CheckFileExt(archive->GetEntry(index)->name, g_snnExtension)) {
        m_isLoading = true;
        std::strcpy(m_fileName, archive->GetEntry(index)->name);
        archive->OneFileLoadData(index, OnLoaded, this);
        return true;
    }
    return false;
}

bool PjsEventLight::IsLoading() const {
    return m_isLoading;
}

void PjsEventLight::SetFrame(float frame) {
    if (m_lightAnim != 0) {
        m_frame = frame;
        Update();
    }
}

void PjsEventLight::Update() {
    if (m_frame < 0.0f) {
        return;
    }
    if (m_lightAnim->Update(1.0f / static_cast<float>(g_gameState.refreshRate)) != 0) {
        m_isFinished = true;
    }
}

void PjsEventLight::OnLoaded(void *data, void *user) {
    PjsEventLight *light = static_cast<PjsEventLight *>(user);
    light->m_data = data;
    if (fn_80010648(light->m_data) != 0) {
        /* Kind 4: the data of the loaded file's NSML chunk, or null when it has none. */
        light->m_motion = static_cast<const UnkCameraMotion_80012510 *>(
            fn_80011CE8(static_cast<UnkCameraResource_80011CE8 *>(light->m_data), 4));
    }
    light->m_lightAnim =
        new UnkLightAnim_80048A44(light->m_motion, UnkLightAnim_80048A44::KIND_ENTRY, 0, NULL);
    light->Update();
    light->m_isLoading = false;
}
