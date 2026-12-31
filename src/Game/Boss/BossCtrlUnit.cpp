#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossCharInfo.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossRender.h"
#include "Game/Boss/BossVarParam.h"
#include "Game/Camera/CameraModeFixLookChar.h"
#include "Game/Camera/CameraModeUser.h"
#include "Game/Camera/KeyFrameCamera.h"
#include "Game/Common/CharInfo.h"
#include "Game/Camera/StageCameraSystem.h"
#include "Game/Camera/CameraRequest.h"
#include "Game/Camera/PJSCameraIds.h"
#include "Game/Motion/KeyFrameMotion.h"
#include "Game/System/MaterialParam.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/ClumpAttribute.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Boss/MaterialBlink.h"
#include "Game/Player/PlayerManage.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Debug/TestEffect.h"
#include "Game/GameInfo/TGiHPGaugeBoss.h"
#include "Game/Motion/KeyFrameFile.h"
#include "Game/Camera/CameraManager.h"
#include "Game/System/TTextureChangeManager.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Common/MessageManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Collision/CollisionManager.h"
#include "boost/bind.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"

using PJSCamera::CreateExternalCameraRequest;
using PJSCamera::ReleaseExternalCameraRequest;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraRequest;
using SonicteamUSA::System::Camera::CameraScreenManager;
using SonicteamUSA::System::Camera::CreateCameraMode;
using SonicteamUSA::System::Camera::CreateCameraModeUser;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionResultList;

/* The functions are defined in the reverse of their order in the file's code, because the
 * compiler emits them in reverse. */

BossModeCtrlUnit::BossModeCtrlUnit(BossVarParam *param) : BossCtrlUnit(param) {
    m_currentUnit = 0;
    m_phase = PHASE_MODE;
}

BossModeCtrlUnit::~BossModeCtrlUnit() {
    if (m_currentUnit) {
        delete m_currentUnit;
        m_currentUnit = 0;
    }
}

/* Switches units while the requested mode (m_nextMode of the variables) is set; see
 * BossVarParam::m_mode. */
bool BossModeCtrlUnit::Update(float arg) {
    bool again;
    do {
        again = false;
        if (m_currentUnit) {
            if (m_param->m_nextMode == 0) {
                m_currentUnit->Update(arg);
            }
            if (m_param->m_nextMode != 0) {
                delete m_currentUnit;
                m_currentUnit = 0;
                m_param->m_prevMode = m_param->m_mode;
            }
        }
        if (!m_currentUnit) {
            m_param->m_mode = m_param->m_nextMode;
            m_param->m_nextMode = 0;
            m_currentUnit = CreateUnit(m_param->m_mode);
            if (m_param->m_nextMode != 0) {
                delete m_currentUnit;
                m_currentUnit = 0;
                again = true;
            }
        }
    } while (again);
    return false;
}

/* Starts a one-second red blink of the boss model (CreateMaterialBlink) under its render task. */
BossCtrlUnit_DamageEff::BossCtrlUnit_DamageEff(BossVarParam *param) : BossCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    CreateMaterialBlink(m_param->m_render, m_param->m_materialParam, 1.0f, 0.0f, 0.0f, 1.0f);
}

BossCtrlUnit_DamageEff::~BossCtrlUnit_DamageEff() {}

bool BossCtrlUnit_DamageEff::Update(float arg) {
    return true;
}

BossCtrlUnit_PlayCameraMotion::BossCtrlUnit_PlayCameraMotion(BossVarParam *param, int motionId,
                                                             float unused0, float unused1)
    : BossCtrlUnit(param) {
    m_matrix = Matrix34::Translation(m_param->m_charInfo->m_position);
    m_matrix.RotateY(m_param->m_charInfo->m_rotation.y);
    m_matrix.RotateX(m_param->m_charInfo->m_rotation.x);
    m_matrix.RotateZ(m_param->m_charInfo->m_rotation.z);
    Init(motionId, unused0, unused1);
}

BossCtrlUnit_PlayCameraMotion::BossCtrlUnit_PlayCameraMotion(BossVarParam *param, int motionId,
                                                             float unused0, float unused1,
                                                             const Vector3 *position,
                                                             const Angle3 *rotation)
    : BossCtrlUnit(param) {
    m_matrix = Matrix34::Translation(*position);
    m_matrix.RotateY(rotation->y);
    m_matrix.RotateX(rotation->x);
    m_matrix.RotateZ(rotation->z);
    Init(motionId, unused0, unused1);
}

void BossCtrlUnit_PlayCameraMotion::Init(int motionId, float unused0, float unused1) {
    m_phase = PHASE_AFTER_CTRL;
    //! @bug m_motion is set only when the resource has data, and m_frame only when the motion
    //! exists, but Update and ApplyMotion read them.
    /* Matching workaround: neither constructor stores 0x10 or 0xC before this point, and Init
     * stores them only inside its two tests (USA (GUPE8P) 0x80291E4C and 0x80291E60). Clear them
     * outside matching builds. Revisit if an earlier writer is found. */
#ifndef SHADOW_MATCHING
    m_motion = 0;
    m_frame = 0.0f;
#endif
    void *data = ResourceManager::Instance()->GetData(RESOURCE_BOSS, motionId);
    if (data) {
        m_motion =
            GetKeyFrameMotion(static_cast<KeyFrameFile *>(data), KeyFrameMotion::TYPE_CAMERA);
        if (m_motion) {
            m_frame = m_motion->startFrame;
        }
    }
    m_cameraMode = CreateCameraModeUser(0, 0);
    if (m_cameraMode) {
        m_cameraMode->m_switchOnCallback =
            CameraSwitchCallback(boost::bind(&BossCtrlUnit_PlayCameraMotion::OnSwitchOn, this, _1));
        m_cameraMode->m_updateCallback =
            CameraUpdateCallback(boost::bind(&BossCtrlUnit_PlayCameraMotion::OnUpdate, this, _1));
    }
    m_request =
        CreateExternalCameraRequest(m_cameraMode, 0, PJSCamera::Adjust::None, 0,
                                    PJSCamera::Adjust::None, 0, CameraRequest::FLAG_RESET_START);
}

BossCtrlUnit_PlayCameraMotion::~BossCtrlUnit_PlayCameraMotion() {
    ReleaseExternalCameraRequest(m_request);
}

bool BossCtrlUnit_PlayCameraMotion::Update(float arg) {
    float speed = arg * 60.0f;
    //! @bug AdvanceMotionFrame reads the motion without a null test (USA (GUPE8P) 0x80291798).
    /* Matching workaround: outside matching builds a missing motion counts as ended, so the unit
     * finishes under the same condition as at the end of a motion. Revisit with a caller that
     * needs another outcome. */
#ifndef SHADOW_MATCHING
    if (!m_motion) {
        return m_param->m_battleActive != 0;
    }
#endif
    if (AdvanceMotionFrame(m_motion, &m_frame, &speed) != 0 && m_param->m_battleActive != 0) {
        return true;
    }
    return false;
}

void BossCtrlUnit_PlayCameraMotion::ApplyMotion() {
    if (m_motion) {
        ApplyCameraMotionToMode(m_cameraMode, m_motion, m_frame, &m_matrix);
    }
}

void BossCtrlUnit_PlayCameraMotion::OnSwitchOn(
    SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &args) {
    ApplyMotion();
}

void BossCtrlUnit_PlayCameraMotion::OnUpdate(
    SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs &args) {
    ApplyMotion();
}

BossCtrlUnit_FixLookCharCamera::BossCtrlUnit_FixLookCharCamera(BossVarParam *param)
    : BossCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_behindOffset = 50.0f;
    m_headOffset = 16.0f;
    m_startAdjustSec = 1.0f;
    m_endAdjustSec = 1.0f;
    m_offset = g_zeroVector;
    m_afterEvent = false;
}

BossCtrlUnit_FixLookCharCamera::~BossCtrlUnit_FixLookCharCamera() {
    if (!m_request.expired()) {
        ReleaseExternalCameraRequest(m_request);
    }
}

bool BossCtrlUnit_FixLookCharCamera::UpdateCondition() {
    return true;
}

bool BossCtrlUnit_FixLookCharCamera::Update(float arg) {
    if (m_param->m_battleActive == 0) {
        m_afterEvent = true;
        if (!m_request.expired()) {
            ReleaseExternalCameraRequest(m_request);
            m_request.reset();
        }
        return false;
    }

    if (UpdateCondition()) {
        if (m_request.expired()) {
            PlayerStageStatus *playerStatus = StageStatus::Instance()->GetPlayer(0);
            if (!playerStatus ||
                playerStatus->m_buttons.GetCommandB() != ActionButtons::COMMAND_B_CONTROL_VEHICLE) {
                CameraModeParam params;
                params.m_float[0] = m_behindOffset;
                params.m_float[1] = m_headOffset;
                CameraAdjustParam start(m_startAdjustSec);
                CameraAdjustParam end(m_endAdjustSec);
                boost::shared_ptr<SonicteamUSA::System::Camera::CameraMode> mode =
                    CreateCameraMode(PJSCamera::Mode::FixLookChar, &params, 0);
                PJSCamera::CameraModeFixLookChar *fixLook =
                    dynamic_cast<PJSCamera::CameraModeFixLookChar *>(mode.get());
                if (fixLook) {
                    fixLook->SetTarget(m_param->m_charInfo);
                    fixLook->SetOffset(m_offset);
                }
                if (m_afterEvent) {
                    m_request = CreateExternalCameraRequest(mode, 0, PJSCamera::Adjust::None, 0,
                                                            PJSCamera::Adjust::LinerLocal, &end, 0);
                } else {
                    m_request =
                        CreateExternalCameraRequest(mode, 0, PJSCamera::Adjust::CosRot, &start,
                                                    PJSCamera::Adjust::CosRot, &end, 0);
                }
            }
        }
    } else if (!m_request.expired()) {
        ReleaseExternalCameraRequest(m_request);
        m_request.reset();
    }
    m_afterEvent = false;
    return false;
}

BossCtrlUnit_CheckFirstDamage::BossCtrlUnit_CheckFirstDamage(BossVarParam *param, s32 messageId,
                                                             s32 messageBranch)
    : BossCtrlUnit(param) {
    m_messageId = messageId;
    m_messageBranch = messageBranch;
}

BossCtrlUnit_CheckFirstDamage::~BossCtrlUnit_CheckFirstDamage() {}

bool BossCtrlUnit_CheckFirstDamage::Update(float arg) {
    if (m_param->m_hp < m_param->m_fullHp) {
        MessageManager::Instance()->EntryMessage(m_messageId, m_messageBranch, 0, 0);
        return true;
    }
    return false;
}

BossCtrlUnit_DispGauge::BossCtrlUnit_DispGauge(BossVarParam *param) : BossCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    TGiHPGaugeBoss::SetEnabled(true);
}

BossCtrlUnit_DispGauge::~BossCtrlUnit_DispGauge() {
    TGiHPGaugeBoss::SetEnabled(false);
}

/* Shows the variables' m_hp as a fraction of m_fullHp (a float division: a zero m_fullHp
 * gives an infinite or NaN fraction). */
bool BossCtrlUnit_DispGauge::Update(float arg) {
    TGiHPGaugeBoss::SetValue(m_param->m_hp / m_param->m_fullHp);
    return false;
}

BossCtrlUnit_CheckEvent::BossCtrlUnit_CheckEvent(BossVarParam *param) : BossCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
}

BossCtrlUnit_CheckEvent::~BossCtrlUnit_CheckEvent() {}

bool BossCtrlUnit_CheckEvent::Update(float arg) {
    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo && IsPlayerDead(playerInfo)) {
        return false;
    }
    if (m_param->m_battleActive != 0) {
        if (StageActionManager::Instance()->m_actionId != StageAction::Play) {
            StageActionManager::Instance()->ChangeEntry(StageAction::Play, false);
        }
        m_param->m_battleTime += arg;
    } else if (StageActionManager::Instance()->m_actionId == StageAction::Play) {
        StageActionManager::Instance()->ChangeEntry(StageAction::Event, false);
    }
    return false;
}

BossCtrlUnit_CheckMotionAttribute::BossCtrlUnit_CheckMotionAttribute(BossVarParam *param)
    : BossCtrlUnit(param) {
    m_phase = PHASE_AFTER_CTRL;
}

BossCtrlUnit_CheckMotionAttribute::~BossCtrlUnit_CheckMotionAttribute() {}

bool BossCtrlUnit_CheckMotionAttribute::Update(float arg) {
    u16 id;
    void *payload;
    _stMtnPlayWork *motion = m_param->m_motion;
    /* stMtnGetEvent continues with the same motion when it is passed null. */
    while (stMtnGetEvent(motion, 0, &id, &payload, 0) != 0) {
        OnMotionEvent(id, payload);
        motion = 0;
    }
    return false;
}

BossCtrlUnit_StageObject::BossCtrlUnit_StageObject(BossVarParam *param, const Vector3 *position,
                                                   const Vector3 *rotation, float radius, int model,
                                                   int secondModel, const char *animation)
    : BossCtrlUnit(param) {
    m_phase = PHASE_AFTER_CTRL;
    m_radius = radius;
    m_position = *position;
    for (int i = 0; i < 2; i++) {
        m_clumps[i] = 0;
    }

    Matrix34 matrix;
    matrix = g_identityMatrix;
    matrix.Translate(m_position);
    matrix.RotateZ(rotation->z);
    matrix.RotateY(rotation->y);
    matrix.RotateX(rotation->x);

    m_materialParam = new MaterialParam;
    if (m_materialParam) {
        m_materialParam->lightNum = 4;
        m_materialParam->SetAlpha(1.0f);
    }

    RpClump *source =
        static_cast<RpClump *>(ResourceManager::Instance()->GetData(RESOURCE_BOSS, model));
    if (source) {
        m_clumps[0] = RpClumpClone(source);
    }
    if (m_clumps[0]) {
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clumps[0]));
        RpWorld *world = LandManager::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clumps[0]);
        if (m_materialParam) {
            SetClumpMaterialParam(m_clumps[0], m_materialParam);
        }
        RwFrame *frame = static_cast<RwFrame *>(m_clumps[0]->object.parent);
        RwMatrix *modelling = &frame->modelling;
        modelling->right.x = matrix.values[0][0];
        modelling->right.y = matrix.values[1][0];
        modelling->right.z = matrix.values[2][0];
        modelling->up.x = matrix.values[0][1];
        modelling->up.y = matrix.values[1][1];
        modelling->up.z = matrix.values[2][1];
        modelling->at.x = matrix.values[0][2];
        modelling->at.y = matrix.values[1][2];
        modelling->at.z = matrix.values[2][2];
        modelling->pos.x = matrix.values[0][3];
        modelling->pos.y = matrix.values[1][3];
        modelling->pos.z = matrix.values[2][3];
        RwFrameUpdateObjects(frame);
        if (animation) {
            RwTexDictionary *textures = static_cast<RwTexDictionary *>(
                ResourceManager::Instance()->GetData(RESOURCE_BOSS, BossFile::TEXTURES_TXD));
            if (textures) {
                RwTexDictionarySetCurrent(textures);
                TextureChangeNode *node = static_cast<TextureChangeNode *>(
                    ResourceManager::Instance()->GetData(RESOURCE_BOSS, animation));
                TTextureChangeManagerSingleton::Instance()->CreateTextureChangeForClump(
                    m_clumps[0], node, animation, true, 0);
            }
        }
    }

    if (secondModel != -1) {
        source = static_cast<RpClump *>(
            ResourceManager::Instance()->GetData(RESOURCE_BOSS, secondModel));
        if (source) {
            m_clumps[1] = RpClumpClone(source);
        }
        if (m_clumps[1]) {
            WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clumps[1]));
            RpWorld *world = LandManager::Instance()->GetWorld(index);
            SetClumpWorld(world, m_clumps[1]);
            if (m_materialParam) {
                SetClumpMaterialParam(m_clumps[1], m_materialParam);
            }
            RwFrame *frame = static_cast<RwFrame *>(m_clumps[1]->object.parent);
            RwMatrix *modelling = &frame->modelling;
            modelling->right.x = matrix.values[0][0];
            modelling->right.y = matrix.values[1][0];
            modelling->right.z = matrix.values[2][0];
            modelling->up.x = matrix.values[0][1];
            modelling->up.y = matrix.values[1][1];
            modelling->up.z = matrix.values[2][1];
            modelling->at.x = matrix.values[0][2];
            modelling->at.y = matrix.values[1][2];
            modelling->at.z = matrix.values[2][2];
            modelling->pos.x = matrix.values[0][3];
            modelling->pos.y = matrix.values[1][3];
            modelling->pos.z = matrix.values[2][3];
            RwFrameUpdateObjects(frame);
        }
    }
}

BossCtrlUnit_StageObject::~BossCtrlUnit_StageObject() {
    for (int i = 0; i < 2; i++) {
        if (m_clumps[i]) {
            RpWorld *world = RpClumpGetWorld(m_clumps[i]);
            if (world) {
                RpWorldRemoveClump(world, m_clumps[i]);
            }
            RpClumpDestroy(m_clumps[i]);
            m_clumps[i] = 0;
        }
    }
    if (m_materialParam) {
        delete m_materialParam;
        m_materialParam = 0;
    }
}

bool BossCtrlUnit_StageObject::Update(float arg) {
    bool blocking = false;
    Vector3 camera(
        CameraManager::Instance()->GetEye(CameraScreenManager::Instance()->GetCurrentUserID()));
    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    Vector3 playerPosition;
    if (playerInfo) {
        playerPosition = playerInfo->m_position;
    }

    CollisionResultList *hits;
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    //! @bug playerPosition is left unset when there is no player, and both probes then use
    //! whatever the stack holds there.
    /* Matching workaround: the original probes unconditionally (USA (GUPE8P) 0x80290624).
     * Outside matching builds the probes are skipped without a player, so the object stays
     * opaque. Revisit if a caller guarantees a player. */
#ifndef SHADOW_MATCHING
    if (playerInfo)
#endif
    {
        Line toPlayer(camera, playerPosition);
        hits = collisionManager->FindHits(&toPlayer, COLLISION_QUERY_LAND,
                                          CULLING_GROUP_ENEMY_ATTACK, 0, 0);
        if (hits) {
            Vector3 hitPosition(hits->GetFirst()->GetDetail()->GetPoint());
            if ((hitPosition - m_position).Length() < m_radius) {
                blocking = true;
            }
            delete hits;
        } else {
            Line toCamera(playerPosition, camera);
            hits = collisionManager->FindHits(&toCamera, COLLISION_QUERY_LAND,
                                              CULLING_GROUP_ENEMY_ATTACK, 0, 0);
            if (hits) {
                Vector3 hitPosition(hits->GetFirst()->GetDetail()->GetPoint());
                if ((hitPosition - m_position).Length() < m_radius) {
                    blocking = true;
                }
                delete hits;
            }
        }
    }

    float alpha = blocking ? 0.5f : 1.0f;
    if (m_materialParam) {
        m_materialParam->SetAlpha(alpha);
    }
    for (int i = 0; i < 2; i++) {
        if (m_clumps[i]) {
            WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clumps[i]));
            RpWorld *own = LandManager::Instance()->GetWorld(index);
            RpWorld *current = RpClumpGetWorld(m_clumps[i]);
            if (alpha < 1.0f) {
                if (index < WORLD_AF && own == current) {
                    RpWorldRemoveClump(current, m_clumps[i]);
                    SetClumpWorld(LandManager::Instance()->GetWorld(WORLD_A), m_clumps[i]);
                }
            } else if (own != current) {
                RpWorldRemoveClump(current, m_clumps[i]);
                SetClumpWorld(own, m_clumps[i]);
            }
        }
    }
    return false;
}

BossCtrlUnit_Shadow::BossCtrlUnit_Shadow(BossVarParam *param, float size) : BossCtrlUnit(param) {
    m_phase = PHASE_AFTER_CTRL;
    m_size = size;
}

BossCtrlUnit_Shadow::~BossCtrlUnit_Shadow() {}

bool BossCtrlUnit_Shadow::Update(float arg) {
    m_groundRecord.isFound = !m_param->m_fadeOut;
    Line segment(m_param->m_charInfo->m_position,
                 m_param->m_charInfo->m_position + Vector3(0.0f, -1000.0f, 0.0f));
    CollisionResultList *hits = CollisionManagerSingleton::Instance()->FindHits(
        &segment, COLLISION_QUERY_LAND, CULLING_GROUP_GROUND_SEARCH, 0, 0);
    if (hits) {
        CollisionDetail *detail = hits->GetFirst()->GetDetail();
        m_groundRecord.position = detail->GetPoint();
        m_groundRecord.normal = detail->GetNormal();
        delete hits;
    }
    AddGroundShadow(&m_groundRecord, m_size);
    return false;
}
