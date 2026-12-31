/* The camera of the event scenes: PjsEventCamera (USA (GUPE8P) 0x80171B38..0x80171FE0). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Event/PjsEventCamera.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Camera/KeyFrameCamera.h"
#include "Game/Motion/KeyFrameFile.h"
#include "Game/Motion/KeyFrameMotion.h"
#include "Game/Event/TPjsEventActionScene.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/GameState/GameState.h"
#include "Game/Peripheral/GamePeripheral.h"
#include "Game/System/TTextureChange.h"
#include "Game/System/FileName.h"
#include "Game/System/TOneFile.h"
#include "Game/Common/TGameDefaultParam.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Effect/EffectElement.h"
#include "Game/System/AllocateMemory.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Camera/StageCameraSystem.h"
#include <cstring>

using PJSCamera::CreateExternalCameraRequest;
using PJSCamera::ReleaseExternalCameraRequest;
using SonicteamUSA::System::Camera::CameraRequest;
using SonicteamUSA::System::Camera::CreateCameraModeUser;
using SonicteamUSA::System::Camera::ReleaseCameraModeUser;
using SonicteamUSA::System::Camera::ViewAngles;

/* Matching workaround: #pragma dont_inline on for the whole file (the pragma is inferred). The
 * original calls every inline function used here, also the smallest ones, such as
 * nFileName::CheckFileExt (USA 0x80171E74) and the vectors' constructors, which other files expand.
 * PjsEventLight.cpp is compiled the same way. The PS2 release (SLUS-21261) has the same calls
 * in the same two files, so the setting probably stood in the source and not in one console's
 * project. Revisit if the original's form of the setting is found. */
#pragma dont_inline on

const char g_snbExtension[] = ".SNB";

PjsEventCamera::PjsEventCamera()
    : m_motion(0), m_file(0), m_frame(0.0f), m_isFinished(false), m_hasRequest(false) {
    m_fileName[0] = '\0';
}

PjsEventCamera::~PjsEventCamera() {
    Release();
}

void PjsEventCamera::Release() {
    if (m_file) {
        ReleaseExternalCameraRequest(m_request);
        ReleaseCameraModeUser(m_cameraMode);
        FreeMemory(m_file);
        m_file = 0;
    }
}

bool PjsEventCamera::Load(TOneFile *archive, int index) {
    if (nFileName::CheckFileExt(archive->GetEntry(index)->name, g_snbExtension)) {
        strcpy(m_fileName, archive->GetEntry(index)->name);
        archive->OneFileLoadData(index, OnLoaded, this);
        return true;
    }
    return false;
}

bool PjsEventCamera::IsLoading() const {
    return m_motion == 0;
}

void PjsEventCamera::SetFrame(float frame) {
    m_frame = frame;
    Update();
}

void PjsEventCamera::Update() {
    if (m_frame < 0.0f) {
        return;
    }
    if (!m_hasRequest) {
        m_cameraMode = CreateCameraModeUser(0, 0);
        m_request = CreateExternalCameraRequest(m_cameraMode, 0, PJSCamera::Adjust::None, 0,
                                                PJSCamera::Adjust::None, 0,
                                                CameraRequest::FLAG_RESET_START);
        m_hasRequest = true;
    }
    Vector3 position(TPjsEventActionData::s_basePosition.x, TPjsEventActionData::s_basePosition.y,
                     TPjsEventActionData::s_basePosition.z);
    /* The motion is applied at whole frames. */
    m_frame = static_cast<int>(m_frame);
    ApplyCameraMotion(m_motion, m_frame, &position);
    ViewAngles angles(ToRadians(TPjsEventActionData::s_viewAngles[0]),
                      ToRadians(TPjsEventActionData::s_viewAngles[1]));
    m_cameraMode->SetViewAngles(angles);
    float step = 1.0f / static_cast<float>(g_gameState.refreshRate);
    m_frame -= step;
    if (AdvanceMotionFrame(m_motion, &m_frame, &step)) {
        m_isFinished = true;
    }
}

void PjsEventCamera::OnLoaded(void *data, void *user) {
    PjsEventCamera *camera = static_cast<PjsEventCamera *>(user);
    camera->m_file = static_cast<KeyFrameFile *>(data);
    if (PrepareKeyFrameFile(camera->m_file) != 0) {
        camera->m_motion = GetKeyFrameMotion(camera->m_file, KeyFrameMotion::TYPE_CAMERA);
    }
}

float PjsEventCamera::GetEndFrame() const {
    if (m_motion) {
        return m_motion->endFrame;
    }
    return 0.0f;
}
