/* The light of the event scenes: PjsEventLight (USA (GUPE8P) 0x8022873C..0x802289D8). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Event/PjsEventLight.h"
#include "Game/System/FileName.h"
#include "Game/System/TOneFile.h"
#include "Game/Motion/KeyFrameFile.h"
#include "Game/Motion/KeyFrameMotion.h"
#include "Game/System/AllocateMemory.h"
#include "Game/GameState/GameState.h"
#include "Game/Motion/LightMotionPlayer.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

/* Matching workaround: #pragma dont_inline on for the whole file, as in PjsEventCamera.cpp
 * (see there). Load calls nFileName::CheckFileExt, the destructor calls Release, and OnLoaded and
 * SetFrame call Update, all of them in the PS2 release (SLUS-21261) as well. */
#pragma dont_inline on

const char g_snnExtension[] = ".SNN";

PjsEventLight::PjsEventLight() {
    m_motion = 0;
    m_file = 0;
    m_motionPlayer = 0;
    m_frame = 0.0f;
    m_isFinished = false;
    m_isLoading = false;
    m_fileName[0] = '\0';
}

PjsEventLight::~PjsEventLight() {
    Release();
}

void PjsEventLight::Release() {
    if (m_motionPlayer) {
        delete m_motionPlayer;
        m_motionPlayer = 0;
    }
    if (m_file) {
        FreeMemory(m_file);
        m_file = 0;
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
    if (m_motionPlayer) {
        m_frame = frame;
        Update();
    }
}

void PjsEventLight::Update() {
    if (m_frame < 0.0f) {
        return;
    }
    if (m_motionPlayer->Update(1.0f / static_cast<float>(g_gameState.refreshRate)) != 0) {
        m_isFinished = true;
    }
}

void PjsEventLight::OnLoaded(void *data, void *user) {
    PjsEventLight *light = static_cast<PjsEventLight *>(user);
    light->m_file = static_cast<KeyFrameFile *>(data);
    if (PrepareKeyFrameFile(light->m_file) != 0) {
        light->m_motion = GetKeyFrameMotion(light->m_file, KeyFrameMotion::TYPE_LIGHT);
    }
    light->m_motionPlayer =
        new LightMotionPlayer(light->m_motion, LightMotionPlayer::KIND_ENTRY, 0, NULL);
    light->Update();
    light->m_isLoading = false;
}
