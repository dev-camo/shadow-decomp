/* PJSCamera::StageCameraManager and its implementation, USA (GUPE8P) 0x801C9304-0x801CC2FC. File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). Addresses in comments are USA (GUPE8P) ones. */
#include "Game/Camera/StageCameraManager.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Camera/CameraMode.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Common/CharInfo.h"
#include "Game/Camera/PJSCameraSystem.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Camera/PJSCameraTargetInfo.h"
#include "Game/Player/Player.h"
#include "Game/Camera/SetCameraDataManager.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Camera/StageCameraPostProcess.h"
#include "Game/System/BitSet.h"
#include "Game/Camera/StageCameraSystem.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/NearZero.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Camera/SetCameraData.h"
#include "Game/Camera/SetCameraTrigger.h"
#include "Game/Camera/StageBaseCamera.h"
#include "Game/Camera/StageDefaultCamera.h"
#include "Game/Camera/StageUtilityCamera.h"
#include "Game/Player/PlayerManager.h"
#include "boost/weak_ptr.hpp"
#include <list>
#include <vector>

using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;
using SonicteamUSA::System::Camera::CreateCameraMode;
using SonicteamUSA::System::Camera::CreateCameraRequest;
using SonicteamUSA::System::Camera::g_defaultRoll;
using SonicteamUSA::System::Camera::g_defaultViewAngles;
using SonicteamUSA::System::Camera::ReleaseCameraRequest;

namespace PJSCamera {

/* The implementation of StageCameraManager (names inferred). m_state says which camera is in use
 * and m_request holds the request for it. */
class StageCameraManagerImpl {
  public:
    /* The camera in use. An enumeration: the PS2 release (SLUS-21261) keeps m_state in one byte
     * (its SetState reads it at 0x42F840 and stores it at 0x42FECC), the size of a small
     * enumeration there. */
    enum State {
        STATE_NONE,       /* none: the next update chooses one */
        STATE_BASE,       /* m_baseCamera */
        STATE_SET_CAMERA, /* the set camera of m_currentTrigger */
        STATE_EXTERNAL,   /* the first of m_externalRequests */
        STATE_DEAD        /* the one that is used while StageAction::DeadAction runs */
    };

    /* The bits of m_flags, which are cleared after each update. */
    enum Flag {
        FLAG_CHANGED,       /* the state has changed, or the utility camera has begun or ended */
        FLAG_USE_UTILITY,   /* the player uses the utility camera */
        FLAG_SUB_STICK,     /* with the sub stick */
        FLAG_PARALLEL_MOVE, /* with a parallel move */
        FLAG_DEAD,          /* STATE_DEAD has begun; no function tests this bit */
        FLAG_END_UTILITY    /* the utility camera ends */
    };

    /* The bits of m_parallelMoveFlags. */
    enum ParallelMoveFlag {
        PARALLEL_MOVE_RUNNING,
        PARALLEL_MOVE_KEEP_UTILITY /* the utility camera was in use before the parallel move */
    };

    /* 0x801CBB30. */
    explicit StageCameraManagerImpl(int unitIndex);
    /* 0x801CB8E8: also takes the owner out of the stage camera system. */
    ~StageCameraManagerImpl();

    /* 0x801C98D8: gives up the request, the triggers and the external requests. */
    void Clear();
    /* 0x801C9B00: makes the triggers for the set cameras and commands that are meant for the
     * present layout of the stage. They keep pointers to the entries of the stage's
     * SetCameraDataManager, which has to stay until Clear. */
    void BuildTriggers();
    /* 0x801C9D38: the first trigger with this command whose range the character is in, or null. The
     * search relies on the order in the stage's file, by ascending commands. */
    SetCameraTrigger *FindCommandTrigger(boost::shared_ptr<CharInfo> charInfo, int command,
                                         bool testPlanes);
    /* 0x801C9DF0: of the set cameras of at least minLevel whose range the character is in, the one
     * with the highest level, or null. The search relies on the order in the stage's file, by
     * descending levels. */
    SetCameraTrigger *FindCameraTrigger(boost::shared_ptr<CharInfo> charInfo, int minLevel,
                                        bool testPlanes);
    /* 0x801C9EA4: gives up the present request and makes the one for the new state. trigger is the
     * set camera for STATE_SET_CAMERA, or a new one of level -1 for STATE_BASE, otherwise null.
     * endedRequest is an external request that has just been removed, or null: it can bring an
     * adjuster of its own for the camera that follows. The utility camera goes on if the new camera
     * allows it. */
    void SetState(State state, SetCameraTrigger *trigger, ExternalCameraRequest *endedRequest);
    /* 0x801CA918: changes to the set camera that FindCameraTrigger returns, unless it is in use
     * already. Returns whether there is one. */
    bool TryTriggers(boost::shared_ptr<CharInfo> charInfo, int minLevel, bool testPlanes,
                     ExternalCameraRequest *endedRequest);
    /* 0x801CA9D8: ends the utility camera with FLAG_END_UTILITY, and also when the player has not
     * used it for 2 seconds, is moving, and the other camera looks in almost the same direction. */
    void UpdateUtilityTimer(float dt, boost::shared_ptr<CharInfo> charInfo);
    /* Ends the utility camera. UpdateUtilityTimer holds two expanded copies (0x801CAB74 and
     * 0x801CABB4). The North American Xbox release has the function at 0x160D10 and calls it for
     * the first of them (0x160F9D). It is defined outside the class because the compiler compiled
     * it before UpdateUtilityTimer: 0.0f stands before that function's 2.0f in the literal pool
     * (0x805F5CE0 and 0x805F5CE4), and none of the linked functions there uses it. */
    void EndUtilityCamera();
    /* 0x801CABEC: with FLAG_USE_UTILITY, starts the utility camera if the camera in use allows it,
     * and passes the player's input on. When the camera in use has the same mode as the utility
     * camera, it gets the input itself and there is no request for the utility camera. */
    void UpdateUtilityCamera();
    /* 0x801CAF2C: when the base camera is in use, this also makes its request anew. */
    void ClearExternalBaseCamera(boost::shared_ptr<CameraMode> mode);
    /* 0x801CAFA0: when the base camera is in use, this also makes its request anew. */
    void SetExternalBaseCamera(boost::shared_ptr<CameraMode> mode, int adjustId,
                               const CameraAdjustParam *adjustParams, u32 requestFlags, int flags);
    /* 0x801CB028, STATE_SET_CAMERA: in the range of the set camera, one of a higher level can take
     * over; outside of it any other one, or else the base camera. A plane has no inside, so its
     * camera stays until one of a higher level takes over. */
    void UpdateSetCamera(float dt, boost::shared_ptr<CharInfo> charInfo);
    /* 0x801CB174, STATE_BASE: any set camera can take over. When the base camera is itself a set
     * camera, only one of a higher level can while the player is in its range, and
     * SetCameraData::COMMAND_RESET_DEFAULT ends it outside of the range. */
    void UpdateBase(float dt, boost::shared_ptr<CharInfo> charInfo);
    /* 0x801CB330, STATE_EXTERNAL. */
    void UpdateExternal(float dt, boost::shared_ptr<CharInfo> charInfo);
    /* 0x801CB394, STATE_NONE: chooses a set camera or the base camera. */
    void UpdateNone(float dt, boost::shared_ptr<CharInfo> charInfo);
    /* 0x801CB408: changes to STATE_DEAD when the player has died, and sets the flags for the
     * utility camera. The end of a parallel move ends that camera, unless it was in use before. */
    void UpdateFlags();
    /* 0x801CB580: goes on with the next external request, or else with a set camera or the base
     * camera. */
    void RemoveRequest(boost::shared_ptr<ExternalCameraRequest> request);
    /* 0x801CB804. */
    void AddRequest(boost::shared_ptr<ExternalCameraRequest> request);
    /* 0x801CB894. */
    void ResetCamera();
    /* Clears m_flags.
     * Matching workaround: an inline member inferred from the call site. The original calls
     * scoped_ptr's operator-> out of line for this statement only (USA 0x801C966C, copy at
     * 0x801C969C) and then BitSet32::Clear on m_flags; the other m_impl-> calls in
     * StageCameraManager::Update expand the operator. This compiler keeps the operator out of line
     * only for the object argument of an inline call that is the whole statement; written as
     * m_impl->m_flags.Clear() the operator is expanded. Revisit when the original member is
     * known. */
    void ClearFrameFlags() {
        m_flags.Clear();
    }

    /* The number of the camera unit and of its player. */
    /* 0x00 */ int m_unitIndex;
    /* 0x04 */ StageCameraManager *m_owner;
    /* 0x08 */ PJSCameraTargetInfo *m_target;
    /* 0x0C */ StageCameraPostProcess *m_postProcess;
    /* 0x10 */ StageDefaultCamera m_defaultCamera;
    /* 0x18 */ StageBaseCamera m_baseCamera;
    /* 0x54 */ StageUtilityCamera m_utilityCamera;
    /* The seconds since the player last used the utility camera. */
    /* 0x68 */ float m_utilityTimer;
    /* 0x6C */ State m_state;
    /* 0x70 */ BitSet32 m_flags;             /* Flag */
    /* 0x74 */ BitSet32 m_parallelMoveFlags; /* ParallelMoveFlag */
    /* 0x78 */ SetCameraTrigger *m_currentTrigger;
    /* 0x7C */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraRequest> m_request;
    /* The latest one is in front. */
    /* 0x84 */ std::list<boost::shared_ptr<ExternalCameraRequest> > m_externalRequests;
    /* 0x90 */ std::vector<SetCameraTrigger *> m_cameraTriggers;
    /* 0x9C */ std::vector<SetCameraTrigger *> m_commandTriggers;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    StageCameraManagerImpl(const StageCameraManagerImpl &);
    StageCameraManagerImpl &operator=(const StageCameraManagerImpl &);
};
CHECK_OFFSETOF(StageCameraManagerImpl, m_baseCamera, 0x18);
CHECK_OFFSETOF(StageCameraManagerImpl, m_utilityCamera, 0x54);
CHECK_OFFSETOF(StageCameraManagerImpl, m_utilityTimer, 0x68);
CHECK_OFFSETOF(StageCameraManagerImpl, m_request, 0x7C);
CHECK_OFFSETOF(StageCameraManagerImpl, m_externalRequests, 0x84);
CHECK_OFFSETOF(StageCameraManagerImpl, m_cameraTriggers, 0x90);
CHECK_SIZEOF(StageCameraManagerImpl, 0xA8);

const char *StageCameraManager::s_name = "StageCameraManager";

StageCameraManagerImpl::StageCameraManagerImpl(int unitIndex)
    : m_unitIndex(unitIndex), m_owner(0), m_target(0), m_postProcess(0), m_defaultCamera(unitIndex),
      m_baseCamera(), m_utilityCamera(unitIndex), m_utilityTimer(0.0f), m_state(STATE_NONE),
      m_flags(0), m_parallelMoveFlags(0), m_currentTrigger(0), m_request(), m_externalRequests(),
      m_cameraTriggers(), m_commandTriggers() {}

StageCameraManagerImpl::~StageCameraManagerImpl() {
    Clear();
    StageCameraSystem::Instance()->RemoveStageCameraManager(m_owner);
}

void StageCameraManagerImpl::ResetCamera() {
    if (m_state != STATE_EXTERNAL) {
        CameraManager::Instance()->StopShake(0);
        SetState(STATE_NONE, 0, 0);
    }
}

void StageCameraManagerImpl::AddRequest(boost::shared_ptr<ExternalCameraRequest> request) {
    m_externalRequests.push_front(request);
    SetState(STATE_EXTERNAL, 0, 0);
}

void StageCameraManagerImpl::RemoveRequest(boost::shared_ptr<ExternalCameraRequest> request) {
    m_externalRequests.remove(request);
    if (m_externalRequests.empty()) {
        boost::shared_ptr<CharInfo> charInfo =
            PlayerManager::Instance()->GetPlayerByUser(m_unitIndex).lock();
        if (charInfo) {
            if (!TryTriggers(charInfo, -1, false, request.get())) {
                SetState(STATE_BASE, 0, request.get());
            }
        } else {
            SetState(STATE_NONE, 0, request.get());
        }
    } else {
        SetState(STATE_EXTERNAL, 0, request.get());
    }
}

void StageCameraManagerImpl::UpdateFlags() {
    if (StageActionManager::Instance()->m_actionId == StageAction::Dead) {
        if (m_state != STATE_DEAD) {
            m_flags.Set(FLAG_DEAD);
            SetState(STATE_DEAD, 0, 0);
        }
    } else if (m_target->m_playerStatus.Test(Player::PlayerStatus::ParallelMove)) {
        m_flags.Set(FLAG_USE_UTILITY);
        m_flags.Set(FLAG_PARALLEL_MOVE);
        if (!m_parallelMoveFlags.Test(PARALLEL_MOVE_RUNNING)) {
            if (m_utilityCamera.m_active) {
                m_parallelMoveFlags.Set(PARALLEL_MOVE_KEEP_UTILITY);
            }
            m_parallelMoveFlags.Set(PARALLEL_MOVE_RUNNING);
        }
    } else if (!(m_target->m_subStick.x * m_target->m_subStick.x +
                     m_target->m_subStick.y * m_target->m_subStick.y <
                 0.0001f)) {
        m_flags.Set(FLAG_USE_UTILITY);
        m_flags.Set(FLAG_SUB_STICK);
        m_parallelMoveFlags.Reset(PARALLEL_MOVE_RUNNING);
    } else if (m_parallelMoveFlags.Test(PARALLEL_MOVE_RUNNING)) {
        if (!m_parallelMoveFlags.Test(PARALLEL_MOVE_KEEP_UTILITY) && m_state != STATE_DEAD) {
            m_flags.Set(FLAG_END_UTILITY);
        }
        m_parallelMoveFlags.Reset(PARALLEL_MOVE_RUNNING);
        m_parallelMoveFlags.Reset(PARALLEL_MOVE_KEEP_UTILITY);
    }
}

void StageCameraManagerImpl::UpdateNone(float dt, boost::shared_ptr<CharInfo> charInfo) {
    if (!TryTriggers(charInfo, -1, false, 0)) {
        SetState(STATE_BASE, 0, 0);
    }
}

void StageCameraManagerImpl::UpdateExternal(float dt, boost::shared_ptr<CharInfo> charInfo) {
    UpdateUtilityCamera();
    UpdateUtilityTimer(dt, charInfo);
}

void StageCameraManagerImpl::UpdateBase(float dt, boost::shared_ptr<CharInfo> charInfo) {
    if (m_baseCamera.m_kind == StageBaseCamera::KIND_SET_CAMERA) {
        bool inside = false;
        if (m_currentTrigger) {
            inside = m_currentTrigger->CheckHit(charInfo, m_target, false);
        }
        if (inside) {
            TryTriggers(charInfo, m_currentTrigger->m_data->m_level + 1, true, 0);
        } else if (!TryTriggers(charInfo, -1, true, 0)) {
            if (FindCommandTrigger(charInfo, SetCameraData::COMMAND_RESET_DEFAULT, true)) {
                m_baseCamera.ClearData();
                SetState(STATE_BASE, 0, 0);
            }
        }
    } else {
        TryTriggers(charInfo, -1, true, 0);
    }
    UpdateUtilityCamera();
    UpdateUtilityTimer(dt, charInfo);
}

void StageCameraManagerImpl::UpdateSetCamera(float dt, boost::shared_ptr<CharInfo> charInfo) {
    bool inside;
    if (m_currentTrigger->m_data->m_range.m_type != SetCameraRange::TYPE_PLANE) {
        inside = m_currentTrigger->CheckHit(charInfo, m_target, false);
    } else {
        inside = true;
    }
    if (inside) {
        TryTriggers(charInfo, m_currentTrigger->m_data->m_level + 1, true, 0);
    } else if (!TryTriggers(charInfo, -1, true, 0)) {
        SetState(STATE_BASE, 0, 0);
    }
    UpdateUtilityCamera();
    UpdateUtilityTimer(dt, charInfo);
}

void StageCameraManagerImpl::SetExternalBaseCamera(boost::shared_ptr<CameraMode> mode, int adjustId,
                                                   const CameraAdjustParam *adjustParams,
                                                   u32 requestFlags, int flags) {
    m_baseCamera.SetExternal(mode, adjustId, adjustParams, requestFlags, flags);
    if (m_state == STATE_BASE) {
        SetState(STATE_BASE, 0, 0);
    }
}

void StageCameraManagerImpl::ClearExternalBaseCamera(boost::shared_ptr<CameraMode> mode) {
    if (m_baseCamera.ClearExternal(mode) && m_state == STATE_BASE) {
        SetState(STATE_BASE, 0, 0);
    }
}

void StageCameraManagerImpl::UpdateUtilityCamera() {
    if (m_flags.Test(FLAG_USE_UTILITY)) {
        if (!m_utilityCamera.m_active) {
            switch (m_state) {
            case STATE_SET_CAMERA:
                if (m_currentTrigger) {
                    if (m_currentTrigger->m_data->m_setFlag.Test(SetCameraData::FLAG_NO_UTILITY)) {
                        return;
                    }
                    if (m_currentTrigger->m_data->m_mode == m_utilityCamera.m_mode->GetId()) {
                        m_utilityCamera.m_active = true;
                    } else {
                        m_utilityCamera.Activate();
                        m_flags.Set(FLAG_CHANGED);
                    }
                }
                break;
            case STATE_BASE:
                /* When the base camera is a set camera, both comparisons run in the original: the
                 * first one goes on at 0x801CAD1C instead of leaving the switch. */
                if (m_baseCamera.m_kind == StageBaseCamera::KIND_SET_CAMERA) {
                    const SetCameraData *data = m_baseCamera.GetData();
                    if (data->m_setFlag.Test(SetCameraData::FLAG_NO_UTILITY)) {
                        return;
                    }
                    if (data->m_mode == m_utilityCamera.m_mode->GetId()) {
                        m_utilityCamera.m_active = true;
                    } else {
                        m_utilityCamera.Activate();
                        m_flags.Set(FLAG_CHANGED);
                    }
                }
                if (m_baseCamera.m_kind == StageBaseCamera::KIND_EXTERNAL &&
                    (m_baseCamera.m_externalFlags & StageBaseCamera::EXTERNAL_FLAG_NO_UTILITY)) {
                    return;
                }
                {
                    boost::shared_ptr<CameraMode> mode = m_baseCamera.GetMode();
                    if (mode->GetId() == m_utilityCamera.m_mode->GetId()) {
                        m_utilityCamera.m_active = true;
                    } else {
                        m_utilityCamera.Activate();
                        m_flags.Set(FLAG_CHANGED);
                    }
                }
                break;
            case STATE_EXTERNAL: {
                boost::shared_ptr<ExternalCameraRequest> request = m_externalRequests.front();
                if (request && (request->m_flags & ExternalCameraRequest::FLAG_ALLOW_UTILITY)) {
                    if (m_request->GetMode()->GetId() == m_utilityCamera.m_mode->GetId()) {
                        m_utilityCamera.m_active = true;
                    } else {
                        m_utilityCamera.Activate();
                        m_flags.Set(FLAG_CHANGED);
                    }
                }
                break;
            }
            }
        }
        if (m_utilityCamera.m_active) {
            int flags = 0;
            if (m_flags.Test(FLAG_SUB_STICK)) {
                flags |= CameraMode::INPUT_FLAG_SUB_STICK;
            }
            if (m_flags.Test(FLAG_PARALLEL_MOVE)) {
                flags |= CameraMode::INPUT_FLAG_PARALLEL_MOVE;
            }
            if (m_utilityCamera.HasRequest()) {
                m_utilityCamera.m_mode->OnInput(flags);
            } else {
                m_request->GetMode()->OnInput(flags);
            }
            m_utilityTimer = 0.0f;
        }
    }
}

void StageCameraManagerImpl::UpdateUtilityTimer(float dt, boost::shared_ptr<CharInfo> charInfo) {
    if (m_utilityCamera.m_active && m_utilityTimer <= 2.0f) {
        m_utilityTimer += dt;
    }
    if (m_utilityCamera.HasRequest() && !m_flags.Test(FLAG_CHANGED)) {
        if (m_utilityTimer > 2.0f) {
            if (!IsNearZero(charInfo->m_velocity)) {
                Vector3 utilityDirection = m_utilityCamera.m_mode->m_view.GetDirection();
                Vector3 cameraDirection = m_request->GetMode()->m_view.GetDirection();
                Vector3 a;
                Vector3 b;

                a = utilityDirection;
                b = cameraDirection;
                a.x = 0.0f;
                b.x = 0.0f;
                float angleX = AngleBetween(&a, &b);

                a = utilityDirection;
                b = cameraDirection;
                a.y = 0.0f;
                b.y = 0.0f;
                float angleY = AngleBetween(&a, &b);

                float limit = DegreesToRadians(20.0f);
                if (angleX < limit && angleY < limit) {
                    CameraAdjustParam params(2.0f);
                    m_request->ChangeAdjust(Adjust::LinerLocal, &params);
                    EndUtilityCamera();
                    return;
                }
            }
        }
        if (m_flags.Test(FLAG_END_UTILITY)) {
            EndUtilityCamera();
        }
    }
}

void StageCameraManagerImpl::EndUtilityCamera() {
    m_utilityCamera.Deactivate();
    m_utilityTimer = 0.0f;
    m_flags.Set(FLAG_CHANGED);
}

bool StageCameraManagerImpl::TryTriggers(boost::shared_ptr<CharInfo> charInfo, int minLevel,
                                         bool testPlanes, ExternalCameraRequest *endedRequest) {
    SetCameraTrigger *trigger = FindCameraTrigger(charInfo, minLevel, testPlanes);
    if (trigger) {
        if (trigger != m_currentTrigger) {
            if (trigger->m_data->m_level == -1) {
                SetState(STATE_BASE, trigger, endedRequest);
            } else {
                SetState(STATE_SET_CAMERA, trigger, endedRequest);
            }
        }
        return true;
    }
    return false;
}

void StageCameraManagerImpl::SetState(State state, SetCameraTrigger *trigger,
                                      ExternalCameraRequest *endedRequest) {
    ReleaseCameraRequest(m_request);

    switch (m_state) {
    case STATE_EXTERNAL:
        if (endedRequest && (endedRequest->m_flags & ExternalCameraRequest::FLAG_NO_POST_PROCESS)) {
            m_postProcess->m_enabled = true;
        }
        break;
    case STATE_NONE:
        m_postProcess->m_enabled = true;
        break;
    }

    switch (state) {
    case STATE_DEAD:
        if (m_state == STATE_EXTERNAL) {
            boost::shared_ptr<ExternalCameraRequest> front = m_externalRequests.front();
            if (front->m_flags & ExternalCameraRequest::FLAG_DEFAULT_ON_DEATH) {
                boost::shared_ptr<CameraMode> mode =
                    CreateCameraMode(g_defaultCameraModeId, &g_defaultCameraModeParam, m_unitIndex);
                m_request = CreateCameraRequest(mode, StageCameraManager::PRIORITY_DEAD,
                                                Adjust::None, 0, CameraRequest::FLAG_RESET_START);
                break;
            }
        }
        {
            CameraModeParam modeParams(CameraManager::Instance()->GetEye(m_unitIndex),
                                       m_target->m_cameraTargetPos, g_defaultRoll,
                                       g_defaultViewAngles, 0);
            CameraAdjustParam params(
                m_target->m_playerStatus.Test(Player::PlayerStatus::OnGround) ? 1.0f : 0.2f);
            boost::shared_ptr<CameraMode> mode =
                CreateCameraMode(Mode::FixEye, &modeParams, m_unitIndex);
            m_request = CreateCameraRequest(mode, StageCameraManager::PRIORITY_DEAD,
                                            Adjust::LinerLocal, &params, 0);
        }
        break;
    case STATE_EXTERNAL: {
        boost::shared_ptr<ExternalCameraRequest> front = m_externalRequests.front();
        if (front) {
            if (front->m_flags & ExternalCameraRequest::FLAG_NO_POST_PROCESS) {
                m_postProcess->ResetTransparency();
            }
            m_request = CreateCameraRequest(front->GetMode(), StageCameraManager::PRIORITY_EXTERNAL,
                                            front->m_adjustId, &front->m_adjustParams, 0);
        }
        break;
    }
    case STATE_NONE:
        m_baseCamera.Clear();
        m_postProcess->ResetTransparency();
        break;
    case STATE_BASE: {
        if (trigger) {
            m_baseCamera.SetData(trigger->m_data, m_unitIndex);
        }
        boost::shared_ptr<CameraMode> mode = m_baseCamera.GetMode();
        u32 flags = m_baseCamera.GetRequestFlags() | CameraRequest::FLAG_KEEP_RUNNING;
        if (m_state == STATE_NONE) {
            m_request = CreateCameraRequest(mode, StageCameraManager::PRIORITY_BASE, Adjust::None,
                                            0, flags | CameraRequest::FLAG_RESET_START);
            break;
        }
        if (m_state == STATE_EXTERNAL && endedRequest &&
            endedRequest->m_returnAdjustId != Adjust::Void) {
            flags |= endedRequest->m_returnFlags;
            m_request = CreateCameraRequest(mode, StageCameraManager::PRIORITY_BASE,
                                            endedRequest->m_returnAdjustId,
                                            &endedRequest->m_returnAdjustParams, flags);
            break;
        }
        int adjustId = m_baseCamera.GetAdjustId();
        const CameraAdjustParam *params = m_baseCamera.GetAdjustParams();
        m_request =
            CreateCameraRequest(mode, StageCameraManager::PRIORITY_BASE, adjustId, params, flags);
        break;
    }
    case STATE_SET_CAMERA: {
        boost::shared_ptr<CameraMode> mode =
            CreateCameraMode(trigger->m_data->m_mode, &trigger->m_data->m_modeParams, m_unitIndex);
        u32 flags = trigger->m_data->GetRequestFlags() | CameraRequest::FLAG_KEEP_RUNNING;
        if (m_state == STATE_NONE) {
            m_request = CreateCameraRequest(
                mode, StageCameraManager::PRIORITY_SET_CAMERA + trigger->m_data->m_level,
                Adjust::None, 0, flags | CameraRequest::FLAG_RESET_START);
            break;
        }
        if (m_state == STATE_EXTERNAL && endedRequest &&
            endedRequest->m_returnAdjustId != Adjust::Void) {
            flags |= endedRequest->m_returnFlags;
            m_request = CreateCameraRequest(
                mode, StageCameraManager::PRIORITY_SET_CAMERA + trigger->m_data->m_level,
                endedRequest->m_returnAdjustId, &endedRequest->m_returnAdjustParams, flags);
            break;
        }
        m_request = CreateCameraRequest(
            mode, StageCameraManager::PRIORITY_SET_CAMERA + trigger->m_data->m_level,
            trigger->m_data->m_adjustId, &trigger->m_data->m_adjustParams, flags);
        break;
    }
    }

    if (m_utilityCamera.m_active) {
        switch (state) {
        case STATE_NONE:
            m_utilityCamera.Deactivate();
            break;
        case STATE_EXTERNAL: {
            boost::shared_ptr<ExternalCameraRequest> front = m_externalRequests.front();
            if (front && m_request) {
                if (front->m_flags & ExternalCameraRequest::FLAG_KEEP_UTILITY) {
                    if (m_request->GetMode()->GetId() == m_utilityCamera.m_mode->GetId()) {
                        if (m_utilityCamera.HasRequest()) {
                            m_utilityCamera.Deactivate();
                            m_utilityCamera.m_active = true;
                        }
                    } else if (!m_utilityCamera.HasRequest()) {
                        m_utilityCamera.Activate();
                    }
                } else {
                    m_utilityCamera.Deactivate();
                }
            }
            break;
        }
        case STATE_SET_CAMERA:
            if (trigger) {
                if (trigger->m_data->m_setFlag.Test(SetCameraData::FLAG_NO_UTILITY) ||
                    trigger->m_data->m_setFlag.Test(SetCameraData::FLAG_CANCEL_UTIL)) {
                    m_utilityCamera.Deactivate();
                } else if (trigger->m_data->m_mode == m_utilityCamera.m_mode->GetId()) {
                    if (m_utilityCamera.HasRequest()) {
                        m_utilityCamera.Deactivate();
                        m_utilityCamera.m_active = true;
                    }
                } else if (!m_utilityCamera.HasRequest()) {
                    m_utilityCamera.Activate();
                }
            }
            break;
        case STATE_BASE:
            if (m_baseCamera.m_kind == StageBaseCamera::KIND_SET_CAMERA) {
                const SetCameraData *data = m_baseCamera.GetData();
                if (data->m_setFlag.Test(SetCameraData::FLAG_NO_UTILITY) ||
                    data->m_setFlag.Test(SetCameraData::FLAG_CANCEL_UTIL)) {
                    m_utilityCamera.Deactivate();
                } else if (data->m_mode == m_utilityCamera.m_mode->GetId()) {
                    if (m_utilityCamera.HasRequest()) {
                        m_utilityCamera.Deactivate();
                        m_utilityCamera.m_active = true;
                    }
                } else if (!m_utilityCamera.HasRequest()) {
                    m_utilityCamera.Activate();
                }
            } else if (m_baseCamera.m_kind == StageBaseCamera::KIND_EXTERNAL &&
                       (m_baseCamera.m_externalFlags & StageBaseCamera::EXTERNAL_FLAG_NO_UTILITY)) {
                m_utilityCamera.Deactivate();
            } else {
                boost::shared_ptr<CameraMode> mode = m_baseCamera.GetMode();
                if (mode->GetId() == m_utilityCamera.m_mode->GetId()) {
                    if (m_utilityCamera.HasRequest()) {
                        m_utilityCamera.Deactivate();
                        m_utilityCamera.m_active = true;
                    }
                } else if (!m_utilityCamera.HasRequest()) {
                    m_utilityCamera.Activate();
                }
            }
            break;
        }
    }

    m_currentTrigger = trigger;
    m_state = state;
    m_flags.Set(FLAG_CHANGED);
}

SetCameraTrigger *StageCameraManagerImpl::FindCameraTrigger(boost::shared_ptr<CharInfo> charInfo,
                                                            int minLevel, bool testPlanes) {
    std::vector<SetCameraTrigger *>::iterator it = m_cameraTriggers.begin();
    SetCameraTrigger *found = 0;
    for (; it != m_cameraTriggers.end(); it++) {
        SetCameraTrigger *trigger = *it;
        if (trigger->m_data->m_level < minLevel) {
            break;
        }
        if (trigger->CheckHit(charInfo, m_target, testPlanes)) {
            found = trigger;
            break;
        }
    }
    return found;
}

SetCameraTrigger *StageCameraManagerImpl::FindCommandTrigger(boost::shared_ptr<CharInfo> charInfo,
                                                             int command, bool testPlanes) {
    std::vector<SetCameraTrigger *>::iterator it = m_commandTriggers.begin();
    SetCameraTrigger *found = 0;
    for (; it != m_commandTriggers.end(); it++) {
        SetCameraTrigger *trigger = *it;
        if (trigger->m_data->m_command < command) {
            continue;
        }
        if (trigger->m_data->m_command > command) {
            break;
        }
        if (trigger->CheckHit(charInfo, m_target, testPlanes)) {
            found = trigger;
            break;
        }
    }
    return found;
}

void StageCameraManagerImpl::BuildTriggers() {
    m_externalRequests.clear();
    SetCameraDataManager *setData = StageCameraSystem::Instance()->m_setData;
    int count = setData->GetDataCount();
    m_cameraTriggers.clear();
    m_commandTriggers.clear();
    if (count > 0) {
        int layoutFlag = g_gameState.sequence.isHardMode ? SetCameraData::FLAG_HARD_SET
                                                         : SetCameraData::FLAG_NORMAL_SET;
        std::vector<SetCameraData *>::iterator it;
        std::vector<SetCameraData *>::iterator begin = setData->GetDataBegin();
        std::vector<SetCameraData *>::iterator end = setData->GetDataEnd();
        int cameraCount = 0;
        int commandCount = 0;

        for (it = begin; it != end; it++) {
            if ((*it)->m_setFlag.Test(layoutFlag)) {
                if ((*it)->m_mode == Mode::Command) {
                    commandCount++;
                } else {
                    cameraCount++;
                }
            }
        }
        m_cameraTriggers.reserve(cameraCount);
        m_commandTriggers.reserve(commandCount);

        for (it = begin; it != end; it++) {
            if ((*it)->m_setFlag.Test(layoutFlag)) {
                SetCameraTrigger *trigger = new SetCameraTrigger(*it);
                if (trigger->m_data->m_mode == Mode::Command) {
                    m_commandTriggers.push_back(trigger);
                } else {
                    m_cameraTriggers.push_back(trigger);
                }
            }
        }
    }
}

void StageCameraManagerImpl::Clear() {
    ReleaseCameraRequest(m_request);
    m_currentTrigger = 0;
    m_state = STATE_NONE;
    for (std::vector<SetCameraTrigger *>::iterator it = m_cameraTriggers.begin();
         it != m_cameraTriggers.end(); it++) {
        delete *it;
    }
    m_cameraTriggers.clear();
    for (std::vector<SetCameraTrigger *>::iterator it = m_commandTriggers.begin();
         it != m_commandTriggers.end(); it++) {
        delete *it;
    }
    m_commandTriggers.clear();
    m_externalRequests.clear();
}

StageCameraManager::StageCameraManager(Task *parent, int unitIndex)
    : Task(parent), m_impl(new StageCameraManagerImpl(unitIndex)), field_0x2C(0) {
    m_name = s_name;
    m_impl->m_owner = this;
    m_impl->m_postProcess =
        new StageCameraPostProcess(PJSCameraSystem::Instance()->m_postTask, this);
    m_impl->m_postProcess->ResetTransparency();
    m_impl->m_target =
        static_cast<PJSCameraTargetInfo *>(CameraManager::Instance()->GetTargetInfo(unitIndex));
    m_impl->BuildTriggers();
    m_impl->m_baseCamera.SetDefault(m_impl->m_defaultCamera.GetMode(), g_defaultCameraAdjustId,
                                    &g_defaultCameraAdjustParam, 0);
}

StageCameraManager::~StageCameraManager() {
    if (field_0x2C) {
        delete field_0x2C;
        field_0x2C = 0;
    }
}

void StageCameraManager::Update(float dt) {
    boost::shared_ptr<CharInfo> charInfo =
        PlayerManager::Instance()->GetPlayerByUser(m_impl->m_unitIndex).lock();
    if (!charInfo) {
        return;
    }
    m_impl->UpdateFlags();
    switch (m_impl->m_state) {
    case StageCameraManagerImpl::STATE_NONE:
        m_impl->UpdateNone(dt, charInfo);
        break;
    case StageCameraManagerImpl::STATE_BASE:
        m_impl->UpdateBase(dt, charInfo);
        break;
    case StageCameraManagerImpl::STATE_SET_CAMERA:
        m_impl->UpdateSetCamera(dt, charInfo);
        break;
    case StageCameraManagerImpl::STATE_EXTERNAL:
        m_impl->UpdateExternal(dt, charInfo);
        break;
    }
    m_impl->ClearFrameFlags();
}

void StageCameraManager::ResetCamera() {
    m_impl->ResetCamera();
}

int StageCameraManager::GetUnitIndex() {
    return m_impl->m_unitIndex;
}

void StageCameraManager::AddRequest(boost::shared_ptr<ExternalCameraRequest> request) {
    m_impl->AddRequest(request);
}

void StageCameraManager::RemoveRequest(boost::shared_ptr<ExternalCameraRequest> request) {
    m_impl->RemoveRequest(request);
}

void StageCameraManager::SetExternalBaseCamera(boost::shared_ptr<CameraMode> mode, int adjustId,
                                               const CameraAdjustParam *adjustParams,
                                               u32 requestFlags, int flags) {
    m_impl->SetExternalBaseCamera(mode, adjustId, adjustParams, requestFlags, flags);
}

void StageCameraManager::ClearExternalBaseCamera(boost::shared_ptr<CameraMode> mode) {
    m_impl->ClearExternalBaseCamera(mode);
}

} // namespace PJSCamera
