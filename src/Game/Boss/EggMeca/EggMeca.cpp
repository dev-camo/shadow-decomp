/* The control units of the Egg Mecha bosses (class names from RTTI). The file name is inferred from
 * the classes and the link order: the North American Xbox release links most files of this folder
 * in alphabetical order, and this one (0xF7B60) stands in front of EggMeca310.cpp there.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Math/AdjustAngle.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Boss/BossFile.h"
#include "Game/Camera/CameraModeFixLookChar.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Boss/EggMeca/EggMeca.h"
#include "Game/Boss/EggMeca/EggMecaVarParam.h"
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Enemy/EnemyMotionEventArg.h"
#include "Game/Camera/ExternalCameraRequest.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/System/MaterialParam.h"
#include "Game/System/ClumpUtility.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/GadgetUserData.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Peripheral/VibrationRequest.h"
#include "Game/Math/ScaledSinCos.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Boss/MotionCallbackContainer.h"
#include "Game/Player/PlayerManage.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Boss/BossCharaColliImpl.h"
#include "Game/GameState/GameState.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/System/SharedList.h"
#include "Game/Common/TextureUVAnimManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionManager.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include <cmath>
#include <string>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using PJSCamera::CameraModeFixLookChar;
using PJSCamera::ExternalCameraRequest;
using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::CharaColli::CharaColliManager;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionManager;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

EggMecaCtrlUnit_GetStatus::EggMecaCtrlUnit_GetStatus(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    m_phase = PHASE_PRE_MODE;

    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_eggMecaParam->m_previousTargetPosition = m_eggMecaParam->m_targetPosition =
            playerInfo->m_position;
    }
    //! @bug m_targetPosition and m_previousTargetPosition are set only when the player locks, but
    //! Update reads them every frame. Each boss constructs this unit once.
#ifndef SHADOW_MATCHING
    else {
        m_eggMecaParam->m_previousTargetPosition = m_eggMecaParam->m_targetPosition =
            Vector3(0.0f, 0.0f, 0.0f);
    }
#endif
}

EggMecaCtrlUnit_GetStatus::~EggMecaCtrlUnit_GetStatus() {}

bool EggMecaCtrlUnit_GetStatus::Update(float arg) {
    m_eggMecaParam->m_previousTargetPosition = m_eggMecaParam->m_targetPosition;

    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_eggMecaParam->m_playerPosition = playerInfo->m_position;
        if (!m_eggMecaParam->m_targetFixed) {
            m_eggMecaParam->m_targetPosition = playerInfo->m_position;
        }
        if (IsPlayerOnGround(playerInfo)) {
            m_eggMecaParam->m_playerOnGround = 1;
        } else {
            m_eggMecaParam->m_playerOnGround = 0;
        }
    }

    Vector3 offset(m_eggMecaParam->m_targetPosition - m_eggMecaParam->m_previousTargetPosition);
    if (offset.Length() > m_eggMecaParam->m_params.targetFollowSpeed * arg) {
        offset = offset.Normalized() * m_eggMecaParam->m_params.targetFollowSpeed * arg;
        m_eggMecaParam->m_targetPosition = m_eggMecaParam->m_previousTargetPosition + offset;
    }

    offset = m_eggMecaParam->m_targetPosition - m_eggMecaParam->m_charInfo->m_position;
    offset.y = 0.0f;
    m_eggMecaParam->m_targetDistance = offset.Length();
    m_eggMecaParam->m_targetAngle = std::atan2(-offset.x, -offset.z);
    return false;
}

/* Installs OnDamage as the damage callback of the first collision object's attack object, and
 * OnHitBefore as the callback before a hit of the second collision object's, whose ranges all get
 * the flags 0x40004. The attack objects are not checked for null, and the variables must have at
 * least the collision objects used. */
EggMecaCtrlUnit_AttackCallback::EggMecaCtrlUnit_AttackCallback(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    m_phase = PHASE_PRE_MODE;

    SharedList<CharaColliBase>::Iterator it;
    boost::weak_ptr<CharaColliAttack> attackWeak;
    boost::shared_ptr<CharaColliAttack> attack;
    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    int index;
    for (it = m_eggMecaParam->m_charaColli->m_collis.Begin(), index = 0;
         it != m_eggMecaParam->m_charaColli->m_collis.End(); it++, index++) {
        attackWeak = manager->GetAttack(*it);
        attack = attackWeak.lock();
        switch (index) {
        case 0:
            attack->m_damageCallback =
                AttackCallback(boost::bind(&EggMecaCtrlUnit_AttackCallback::OnDamage, this, _1));
            break;
        case 1:
            (*it)->SetRangeFlags(0x40004, -1);
            attack->m_hitBeforeCallback =
                AttackCallback(boost::bind(&EggMecaCtrlUnit_AttackCallback::OnHitBefore, this, _1));
            break;
        }
    }
}

EggMecaCtrlUnit_AttackCallback::~EggMecaCtrlUnit_AttackCallback() {}

bool EggMecaCtrlUnit_AttackCallback::Update(float arg) {
    return false;
}

/* While the variables' m_invincible is set the hit is blocked. Otherwise it gets
 * ATTACK_RESULT_DAMAGED: a damage effect unit and COMMON_EFFECT_HIT_C at the hit position are
 * created, the health in m_hp drops by the attack's damage but not below 0, m_totalDamage gains the
 * damage, and the damage times m_params.heroGaugePerDamage is added to the hero gauge. The
 * requested mode (m_nextMode) becomes MODE_DEATH when the health is used up, MODE_BELOW_HALF when
 * it falls below half of m_fullHp, and MODE_GET_ATK for a homing attack (behaviour from the body;
 * meanings inferred). That attack object is not checked for null. */
void EggMecaCtrlUnit_AttackCallback::OnDamage(AttackCallbackParam &param) {
    if (m_eggMecaParam->m_invincible) {
        param.m_result = ATTACK_RESULT_BLOCKED;
        return;
    }
    param.m_result = ATTACK_RESULT_DAMAGED;

    m_eggMecaParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_eggMecaParam));
    Vector3 effectVector(g_zeroVector);
    LaunchEnemyEffectAtDirection(param.m_point, &effectVector, COMMON_EFFECT_HIT_C);

    float previousHealth = m_eggMecaParam->m_hp;
    m_eggMecaParam->m_hp = previousHealth - param.m_damage;
    if (m_eggMecaParam->m_hp < 0.0f) {
        m_eggMecaParam->m_hp = 0.0f;
    }
    float health = m_eggMecaParam->m_hp;
    m_eggMecaParam->m_totalDamage += param.m_damage;
    StageStatus::Instance()->m_gauges.Add(
        HeroDarkGauges::HERO, (float)m_eggMecaParam->m_params.heroGaugePerDamage * param.m_damage);

    boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock();
    if (health <= 0.0f) {
        m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_DEATH;
        return;
    }
    if (previousHealth / m_eggMecaParam->m_fullHp >= 0.5f &&
        health / m_eggMecaParam->m_fullHp < 0.5f) {
        m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_BELOW_HALF;
        return;
    }
    if (attack->m_kindFlags & ATTACK_KIND_HOMING_ATTACK) {
        m_eggMecaParam->m_nextMode = EggMecaModeCtrlUnit::MODE_GET_ATK;
        return;
    }
}

/* Copies m_normal to m_direction and sets m_damage to 1. */
void EggMecaCtrlUnit_AttackCallback::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = param.m_normal;
    param.m_damage = 1.0f;
}

EggMecaCtrlUnit_Move::EggMecaCtrlUnit_Move(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
}

EggMecaCtrlUnit_Move::~EggMecaCtrlUnit_Move() {}

/* Unless m_turnStopped is set, turns the boss towards m_targetAngle at the rate
 * m_turnSpeedDegrees (degrees per unit time, kept in radians in m_turnSpeed with the sign of the
 * turn), reaching it exactly when it is within one step; with m_turnStopped set the rate is
 * cleared. m_remainingTurn then gets the remaining turn, brought to a magnitude of at most pi
 * (behaviour from the body; meanings inferred). */
bool EggMecaCtrlUnit_Move::Update(float arg) {
    if (!m_eggMecaParam->m_turnStopped) {
        float turn = m_eggMecaParam->m_targetAngle - m_eggMecaParam->m_charInfo->m_rotation.y;
        while (std::fabs(turn) > g_pi) {
            turn += turn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }
        m_eggMecaParam->m_turnSpeed = m_eggMecaParam->m_turnSpeedDegrees * (g_pi / 180.0f);
        if (std::fabs(turn) < m_eggMecaParam->m_turnSpeed * arg) {
            m_eggMecaParam->m_charInfo->m_rotation.y += turn;
            m_eggMecaParam->m_turnSpeed = 0.0f;
        } else {
            if (turn < 0.0f) {
                m_eggMecaParam->m_turnSpeed = -m_eggMecaParam->m_turnSpeed;
            }
            m_eggMecaParam->m_charInfo->m_rotation.y += m_eggMecaParam->m_turnSpeed * arg;
        }
    } else {
        m_eggMecaParam->m_turnSpeed = 0.0f;
    }

    m_eggMecaParam->m_remainingTurn =
        m_eggMecaParam->m_targetAngle - m_eggMecaParam->m_charInfo->m_rotation.y;
    while (std::fabs(m_eggMecaParam->m_remainingTurn) > g_pi) {
        m_eggMecaParam->m_remainingTurn +=
            m_eggMecaParam->m_remainingTurn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
    }
    return false;
}

EggMecaCtrlUnit_FixLookCharCamera::EggMecaCtrlUnit_FixLookCharCamera(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param), BossCtrlUnit_FixLookCharCamera(param) {
    m_behindOffset = m_eggMecaParam->m_params.cameraDistance;
    m_headOffset = m_eggMecaParam->m_params.cameraHeight;
    m_offset.y = m_eggMecaParam->m_params.cameraLookOffsetY;
    m_offset.z = m_eggMecaParam->m_params.cameraLookOffsetZ;
}

/* The override of BossCtrlUnit_FixLookCharCamera::UpdateCondition, by stage
 * (g_gameState.currentStage.stageNumber; behaviour from the body, meanings inferred). d is the
 * horizontal distance of m_targetPosition from the origin. Stages 310 and 511 change the camera
 * only while the camera request is live and its mode is a CameraModeFixLookChar.
 * - 310: while d is above 250, m_behindOffset becomes m_params.cameraDistance plus 60 at d of 350
 *   or more, and plus 60 * (d - 250) / 100 below, and is copied to the camera mode's
 *   m_behindOffset.
 * - 411: returns false when m_targetPosition.y is at least m_params.outOfReachHeight and
 *   m_targetPosition lies within the horizontal radius m_params.outOfReachRadius of the origin; the
 *   camera mode is looked up but not changed.
 * - 511: m_headOffset becomes m_params.cameraHeight at d of 250 or more or while the health is
 *   below half. Otherwise (health at half or above) it is m_params.cameraHeight plus 12 at d of 225
 *   or less, and plus 12 * (1 - (d - 225) / 25) in between. It is copied to the camera mode's
 *   m_headOffset.
 * Every other stage, and every other case, returns true. */
bool EggMecaCtrlUnit_FixLookCharCamera::UpdateCondition() {
    s32 stageNumber = g_gameState.currentStage.stageNumber;
    if (stageNumber == 310) {
        Vector3 horizontal(m_eggMecaParam->m_targetPosition);
        horizontal.y = 0.0f;
        float distance = horizontal.Length();
        if (250.0f < distance) {
            boost::weak_ptr<ExternalCameraRequest> request = GetCameraRequest();
            if (!request.expired()) {
                boost::shared_ptr<ExternalCameraRequest> locked = request.lock();
                boost::shared_ptr<CameraMode> mode = locked->GetMode();
                if (CameraModeFixLookChar *fixLook =
                        dynamic_cast<CameraModeFixLookChar *>(mode.get())) {
                    if (350.0f <= distance) {
                        m_behindOffset = 60.0f + m_eggMecaParam->m_params.cameraDistance;
                        fixLook->m_behindOffset = m_behindOffset;
                    } else if (250.0f < distance) {
                        float ratio = distance - 250.0f;
                        ratio /= 100.0f;
                        m_behindOffset = 60.0f * ratio + m_eggMecaParam->m_params.cameraDistance;
                        fixLook->m_behindOffset = m_behindOffset;
                    }
                }
            }
        }
    } else if (stageNumber == 411) {
        boost::weak_ptr<ExternalCameraRequest> request = GetCameraRequest();
        if (!request.expired()) {
            boost::shared_ptr<ExternalCameraRequest> locked = request.lock();
            boost::shared_ptr<CameraMode> mode = locked->GetMode();
            dynamic_cast<CameraModeFixLookChar *>(mode.get());
        }
        float distanceSquared =
            m_eggMecaParam->m_targetPosition.x * m_eggMecaParam->m_targetPosition.x +
            m_eggMecaParam->m_targetPosition.z * m_eggMecaParam->m_targetPosition.z;
        if (m_eggMecaParam->m_params.outOfReachHeight <= m_eggMecaParam->m_targetPosition.y &&
            m_eggMecaParam->m_params.outOfReachRadius * m_eggMecaParam->m_params.outOfReachRadius >
                distanceSquared) {
            return false;
        }
        return true;
    } else if (stageNumber == 511) {
        Vector3 horizontal(m_eggMecaParam->m_targetPosition);
        horizontal.y = 0.0f;
        float distance = horizontal.Length();
        boost::weak_ptr<ExternalCameraRequest> request = GetCameraRequest();
        if (!request.expired()) {
            boost::shared_ptr<ExternalCameraRequest> locked = request.lock();
            boost::shared_ptr<CameraMode> mode = locked->GetMode();
            if (CameraModeFixLookChar *fixLook =
                    dynamic_cast<CameraModeFixLookChar *>(mode.get())) {
                if (distance >= 250.0f || m_eggMecaParam->m_hp < 0.5f * m_eggMecaParam->m_fullHp) {
                    m_headOffset = m_eggMecaParam->m_params.cameraHeight;
                    fixLook->m_headOffset = m_headOffset;
                } else if (distance <= 225.0f) {
                    m_headOffset = 12.0f + m_eggMecaParam->m_params.cameraHeight;
                    fixLook->m_headOffset = m_headOffset;
                } else {
                    float ratio = distance - 225.0f;
                    ratio /= 25.0f;
                    m_headOffset = 12.0f * (1.0f - ratio) + m_eggMecaParam->m_params.cameraHeight;
                    fixLook->m_headOffset = m_headOffset;
                }
            }
        }
    }
    return true;
}

/* MOTION_EVENT_SOUND_FRAME plays SE_ZC046_FOOTSTEP at the boss for the number 0x2E and
 * SE_ZC062_JUMPDOWN without a position for 0x3E; the payload of MOTION_EVENT_ATTRIBUTE is kept in
 * m_motionAttribute (behaviour from the body). */
void EggMecaCtrlUnit_CheckMotionAttribute::OnMotionEvent(u16 id, void *payload) {
    switch (id) {
    case MOTION_EVENT_SOUND_FRAME:
        switch (static_cast<const EnemySoundEvent *>(payload)->number) {
        case 0x2E:
            AudioManager::Instance()->Play(
                SE_ZC046_FOOTSTEP, &m_eggMecaParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
            break;
        case 0x3E:
            AudioManager::Instance()->Play(SE_ZC062_JUMPDOWN, 0, 0);
            break;
        }
        break;
    case MOTION_EVENT_ATTRIBUTE:
        m_eggMecaParam->m_motionAttribute = static_cast<const EnemyMotionAttribute *>(payload);
        break;
    }
}

EggMecaCtrlUnit_DispCanopy::EggMecaCtrlUnit_DispCanopy(EggMecaVarParam *param, int resourceIndex)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    m_phase = PHASE_AFTER_CTRL;
    //! @bug The original leaves m_clump and m_frame unset; when the resource is missing it tests
    //! the unset m_clump here and Update tests both.
#ifndef SHADOW_MATCHING
    m_clump = 0;
    m_frame = 0;
#endif

    RpClump *source =
        static_cast<RpClump *>(ResourceManager::Instance()->GetData(RESOURCE_BOSS, resourceIndex));
    if (source) {
        m_clump = RpClumpClone(source);
    }
    if (m_clump) {
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
        RpWorld *world = LandManager::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        objRpClumpForAllAtomicsToSetRenderCallbackToUseLight(m_clump, 8);
    }
}

EggMecaCtrlUnit_DispCanopy::~EggMecaCtrlUnit_DispCanopy() {
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
}

bool EggMecaCtrlUnit_DispCanopy::Update(float arg) {
    if (!m_eggMecaParam->m_motion || !m_frame || !m_clump) {
        return false;
    }
    MotionMatrixToRwMatrix(&m_frame->modelling,
                           &stMtnGetNodeTransform(m_eggMecaParam->m_motion, NODE_COCKPIT)->matrix);
    RwFrameUpdateObjects(m_frame);
    return false;
}

EggMecaCtrlUnit_DispEggman::EggMecaCtrlUnit_DispEggman(EggMecaVarParam *param, int resourceIndex)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    m_phase = PHASE_AFTER_CTRL;
    //! @bug The original leaves m_clump and m_frame unset; when the resource is missing it tests
    //! the unset m_clump here and Update tests both.
#ifndef SHADOW_MATCHING
    m_clump = 0;
    m_frame = 0;
#endif

    RpClump *source =
        static_cast<RpClump *>(ResourceManager::Instance()->GetData(RESOURCE_BOSS, resourceIndex));
    if (source) {
        m_clump = RpClumpClone(source);
    }
    if (m_clump) {
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
        RpWorld *world = LandManager::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        objRpClumpForAllAtomicsToSetRenderCallbackToUseLight(m_clump, 8);
    }
}

EggMecaCtrlUnit_DispEggman::~EggMecaCtrlUnit_DispEggman() {
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
}

bool EggMecaCtrlUnit_DispEggman::Update(float arg) {
    if (!m_eggMecaParam->m_motion || !m_frame || !m_clump) {
        return false;
    }
    MotionMatrixToRwMatrix(&m_frame->modelling,
                           &stMtnGetNodeTransform(m_eggMecaParam->m_motion, NODE_COCKPIT)->matrix);
    RwFrameUpdateObjects(m_frame);
    return false;
}

EggMecaCtrlUnit_DispEye::EggMecaCtrlUnit_DispEye(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    if (m_eggMecaParam->m_motion) {
        m_callback = boost::function1<void, _stMtnCallbackParam &>(
            boost::bind(&EggMecaCtrlUnit_DispEye::OnMotionNode, this, _1));
        stMtnSetNodeCallback(m_eggMecaParam->m_motion, NODE_COCKPIT, DispatchMotionCallback,
                             &m_callback);
    }
}

EggMecaCtrlUnit_DispEye::~EggMecaCtrlUnit_DispEye() {
    boost::shared_ptr<EffectElement> effect;
    effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

bool EggMecaCtrlUnit_DispEye::Update(float arg) {
    return false;
}

/* Places the eye effect at the node's matrix, creating it first when it does not exist (behaviour
 * from the body). */
void EggMecaCtrlUnit_DispEye::OnMotionNode(_stMtnCallbackParam &param) {
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, param.matrix);

    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetBaseMatrix(matrix);
    } else {
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->m_effectLaunchInfo),
            EGG_MECA_EFFECT_EGGEYE);
        boost::shared_ptr<EffectElement> created = m_effect.lock();
        if (created) {
            created->SetBaseMatrix(matrix);
            created->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
    }
}

EggMecaCtrlUnit_IronBall::EggMecaCtrlUnit_IronBall(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param), m_started(0) {
    m_phase = PHASE_AFTER_CTRL;
    m_auraMaterialParam = 0;
    m_materialParam = 0;
    //! @bug The original leaves m_clump and m_frame unset; when the resource is missing it tests
    //! the unset m_clump here, and Update and the destructor test it as well. In stage 411 the
    //! same holds for m_auraClump when TOGABALLGLARE.DFF is missing, and Update tests m_auraFrame,
    //! which stays unset whenever the aura clone is missing or fails.
#ifndef SHADOW_MATCHING
    m_clump = 0;
    m_frame = 0;
    m_auraClump = 0;
    m_auraFrame = 0;
#endif
    //! @bug Update copies m_ironBallPosition into m_previousPosition before the hold state first
    //! sets it. Each boss constructs this unit once.
#ifndef SHADOW_MATCHING
    m_eggMecaParam->m_ironBallPosition = Vector3(0.0f, 0.0f, 0.0f);
#endif

    RpClump *source = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_BOSS, EggMecaFile::EGBOSSTOGEBALL_DFF));
    if (source) {
        m_clump = RpClumpClone(source);
    }
    if (m_clump) {
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
        RpWorld *world = LandManager::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        m_frame = static_cast<RwFrame *>(m_clump->object.parent);
        m_materialParam = new MaterialParam;
        if (m_materialParam) {
            m_materialParam->lightNum = 8;
            SetClumpMaterialParam(m_clump, m_materialParam);
        }
    }

    if (g_gameState.currentStage.stageNumber == 411) {
        source = static_cast<RpClump *>(
            ResourceManager::Instance()->GetData(RESOURCE_BOSS, EggMecaFile::TOGABALLGLARE_DFF));
        TextureUVAnimManager::Instance()->Register("IronBall", source);
        if (source) {
            m_auraClump = RpClumpClone(source);
        }
        if (m_auraClump) {
            WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_auraClump));
            RpWorld *world = LandManager::Instance()->GetWorld(index);
            SetClumpWorld(world, m_auraClump);
            m_auraFrame = static_cast<RwFrame *>(m_auraClump->object.parent);
            m_auraMaterialParam = new MaterialParam;
            if (m_auraMaterialParam) {
                m_auraMaterialParam->lightNum = 8;
                SetClumpMaterialParam(m_auraClump, m_auraMaterialParam);
            }
        }
    } else {
        m_auraClump = 0;
        m_auraFrame = 0;
        m_auraMaterialParam = 0;
    }
    m_time = m_eggMecaParam->m_params.ironBallFadeTime;
    m_auraClumpVisible = 1;
}

EggMecaCtrlUnit_IronBall::~EggMecaCtrlUnit_IronBall() {
    TextureUVAnimManager::Instance()->Unregister("IronBall");
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
        m_frame = 0;
    }
    if (m_auraClump) {
        RpWorld *world = RpClumpGetWorld(m_auraClump);
        if (world) {
            RpWorldRemoveClump(world, m_auraClump);
        }
        RpClumpDestroy(m_auraClump);
        m_auraClump = 0;
        m_auraFrame = 0;
    }

    boost::shared_ptr<EffectElement> effect(m_effect0.lock());
    if (effect) {
        effect->Deactivate();
        effect.reset();
    }
    effect = m_effect1.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
    if (m_materialParam) {
        delete m_materialParam;
    }
    if (m_auraMaterialParam) {
        delete m_auraMaterialParam;
    }
}

/* The sweep filter of IronBall::Update (name inferred): accepts the colliders of players and NPCs,
 * and those of gadgets when slot 10 of the collider gives none of the bits 0x40004 (behaviour from
 * the body). */
static bool IsIronBallTarget(const CollisionFilterRecord *record) {
    if (record->target) {
        CharaColliBaseCharInfo *colli = dynamic_cast<CharaColliBaseCharInfo *>(record->target);
        if (colli) {
            boost::shared_ptr<CharInfo> owner = colli->GetOwner().lock();
            if (owner) {
                CharInfo::Category category = owner->GetCategory();
                if (category == CharInfo::CATEGORY_PLAYER || category == CharInfo::CATEGORY_NPC ||
                    (category == CharInfo::CATEGORY_GADGET &&
                     !(colli->GetRangeFlags(0) & 0x40004))) {
                    return true;
                }
            }
        }
    }
    return false;
}

bool EggMecaCtrlUnit_IronBall::Update(float arg) {
    if (!m_eggMecaParam->m_motion || !m_frame || !m_clump) {
        return false;
    }

    if (m_eggMecaParam->m_requestedIronBallState != STATE_NONE) {
        if (m_eggMecaParam->m_requestedIronBallState != m_eggMecaParam->m_ironBallState) {
            m_eggMecaParam->m_ironBallState = m_eggMecaParam->m_requestedIronBallState;
            m_eggMecaParam->m_requestedIronBallState = STATE_NONE;
            switch (m_eggMecaParam->m_ironBallState) {
            case STATE_HOLD:
                break;
            case STATE_THROW: {
                Vector3 target(m_eggMecaParam->m_targetPosition);
                Vector3 offset(m_eggMecaParam->m_ironBallPosition -
                               m_eggMecaParam->m_targetPosition);
                offset.y = 0.0f;
                target += offset.Normalized() * m_eggMecaParam->m_params.ironBallLandingDistance;
                float apex =
                    m_eggMecaParam->m_ironBallPosition.y + m_eggMecaParam->m_params.throwHeight;
                target.y = 0.0f;
                if (CalcThrowVelocity(&m_eggMecaParam->m_ironBallPosition, &target, &m_velocity,
                                      apex, m_eggMecaParam->m_params.gravity)) {
                    m_acceleration = Vector3(0.0f, -m_eggMecaParam->m_params.gravity, 0.0f);
                    IntegrateMotion(&m_eggMecaParam->m_ironBallPosition, &m_velocity,
                                    &m_acceleration, 0.0f, g_gameState.frameTime.character.time);
                    m_effect0 = Effect::PJS::EffectManagerPJS::Instance()->Create(
                        boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->m_effectLaunchInfo),
                        EGG_MECA_EFFECT_TOGEBALL);
                    boost::shared_ptr<EffectElement> effect = m_effect0.lock();
                    if (effect) {
                        effect->SetBasePosition(m_eggMecaParam->m_ironBallPosition);
                        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
                    }
                    m_effect1 = Effect::PJS::EffectManagerPJS::Instance()->Create(
                        boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->m_effectLaunchInfo),
                        EGG_MECA_EFFECT_EGGSHOOT);
                    effect = m_effect1.lock();
                    if (effect) {
                        Matrix34 matrix;
                        MotionTransform *transform =
                            stMtnGetNodeTransform(m_eggMecaParam->m_motion, NODE_IRON_BALL);
                        MotionMatrixToMatrix34(&matrix, &transform->matrix);
                        effect->SetBaseMatrix(matrix);
                        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
                    }
                } else {
                    m_eggMecaParam->m_ironBallState = STATE_HOLD;
                }
                m_eggMecaParam->m_ironBallReady = 0;
                break;
            }
            }
        } else {
            m_eggMecaParam->m_requestedIronBallState = STATE_NONE;
        }
    }
    m_previousPosition = m_eggMecaParam->m_ironBallPosition;

    if (m_eggMecaParam->m_auraVisible) {
        if (!m_auraClumpVisible && m_auraClump) {
            WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_auraClump));
            RpWorld *world = LandManager::Instance()->GetWorld(index);
            SetClumpWorld(world, m_auraClump);
        }
        if (m_auraMaterialParam) {
            m_auraMaterialParam->uvAnimTime = g_gameState.frameTime.character.time;
        }
    } else if (m_auraClumpVisible && m_auraClump) {
        RpWorld *world = RpClumpGetWorld(m_auraClump);
        if (world) {
            RpWorldRemoveClump(world, m_auraClump);
        }
    }
    m_auraClumpVisible = m_eggMecaParam->m_auraVisible;

    switch (m_eggMecaParam->m_ironBallState) {
    case STATE_HOLD: {
        MotionTransform *transform =
            stMtnGetNodeTransform(m_eggMecaParam->m_motion, NODE_IRON_BALL);
        RwMatrix *matrix = &m_frame->modelling;
        MotionMatrixToRwMatrix(matrix, &transform->matrix);
        RwFrameUpdateObjects(m_frame);
        if (m_auraFrame) {
            matrix = &m_auraFrame->modelling;
            MotionMatrixToRwMatrix(matrix, &transform->matrix);
            RwFrameUpdateObjects(m_auraFrame);
        }
        m_eggMecaParam->m_ironBallPosition = ToVector3(&matrix->pos);

        if (m_time < m_eggMecaParam->m_params.ironBallFadeTime) {
            m_time += g_gameState.frameTime.character.time;
            if (m_time >= m_eggMecaParam->m_params.ironBallFadeTime) {
                m_time = m_eggMecaParam->m_params.ironBallFadeTime;
                WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
                RpWorld *world = LandManager::Instance()->GetWorld(index);
                SetClumpWorld(world, m_clump);
                m_eggMecaParam->m_ironBallReady = 1;
            }
            float scale = m_time / m_eggMecaParam->m_params.ironBallFadeTime;
            if (m_materialParam) {
                m_materialParam->SetAlpha(scale);
                m_materialParam->SetColor(scale, scale, scale);
            }
            if (m_auraMaterialParam) {
                m_auraMaterialParam->SetAlpha(scale);
                m_auraMaterialParam->SetColor(scale, scale, scale);
            }
        }
        break;
    }
    case STATE_THROW:
        IntegrateMotion(&m_eggMecaParam->m_ironBallPosition, &m_velocity, &m_acceleration, 0.0f,
                        g_gameState.frameTime.character.time);
        if (m_eggMecaParam->m_ironBallPosition.y <= 0.0f) {
            m_eggMecaParam->m_ironBallPosition.y = 0.0f;
            m_eggMecaParam->m_ctrlUnits->PushBack(boost::shared_ptr<BossCtrlUnit>(
                new EggMecaCtrlUnit_ShockWave(m_eggMecaParam, EGG_MECA_EFFECT_EGGSHOCKWAVE_B)));
            m_eggMecaParam->m_ironBallState = STATE_VANISH;
            m_time = m_eggMecaParam->m_params.ironBallFadeTime;
            boost::shared_ptr<EffectElement> effect(m_effect0.lock());
            if (effect) {
                effect->Deactivate();
                effect.reset();
            }
            AudioManager::Instance()->Play(
                SE_ZC053_HAMMER3, &m_eggMecaParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
        } else {
            boost::shared_ptr<EffectElement> effect(m_effect0.lock());
            if (effect) {
                effect->SetBasePosition(m_eggMecaParam->m_ironBallPosition);
            }
        }
        /* The node lookup's result is not used. */
        stMtnGetNodeTransform(m_eggMecaParam->m_motion, NODE_IRON_BALL);
        {
            RwV3d *translation = &m_frame->modelling.pos;
            translation->x = m_eggMecaParam->m_ironBallPosition.x;
            translation->y = m_eggMecaParam->m_ironBallPosition.y;
            translation->z = m_eggMecaParam->m_ironBallPosition.z;
            RwFrameUpdateObjects(m_frame);
            if (m_auraFrame) {
                translation = &m_auraFrame->modelling.pos;
                translation->x = m_eggMecaParam->m_ironBallPosition.x;
                translation->y = m_eggMecaParam->m_ironBallPosition.y;
                translation->z = m_eggMecaParam->m_ironBallPosition.z;
                RwFrameUpdateObjects(m_auraFrame);
            }
        }
        break;
    case STATE_VANISH: {
        m_time -= g_gameState.frameTime.character.time;
        if (m_time < 0.0f) {
            m_time = 0.0f;
            m_eggMecaParam->m_ironBallState = STATE_HOLD;
            RpWorld *world = LandManager::Instance()->GetWorld(GetWorldIndex(WORLD_PARM_GL));
            SetClumpWorld(world, m_clump);
            m_eggMecaParam->m_ironBallReady = 0;
        }
        float scale = m_time / m_eggMecaParam->m_params.ironBallFadeTime;
        if (m_materialParam) {
            m_materialParam->SetAlpha(scale);
            m_materialParam->SetColor(scale, scale, scale);
        }
        if (m_auraMaterialParam) {
            m_auraMaterialParam->SetAlpha(scale);
            m_auraMaterialParam->SetColor(scale, scale, scale);
        }
        break;
    }
    }

    if (!m_started) {
        m_previousPosition = m_eggMecaParam->m_ironBallPosition;
        m_started = 1;
    }

    float radius = m_eggMecaParam->m_rollingUpper ? m_eggMecaParam->m_params.ironBallRollRadius
                                                  : m_eggMecaParam->m_params.ironBallRadius;
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    Sphere sphere(&m_previousPosition, radius);
    Vector3 motion(m_eggMecaParam->m_ironBallPosition - m_previousPosition);
    CollisionResultList *hits = collisionManager->FindHitsAlongMotion(
        &sphere, &motion, COLLISION_QUERY_OBJECTS, CULLING_GROUP_ENEMY_ATTACK, 0, IsIronBallTarget,
        0, false);
    if (hits) {
        boost::shared_ptr<CharaColliAttack> attack(new CharaColliAttack);
        attack->SetAttack(
            ATTACK_LEVEL_4, 1.0f, ATTACK_KIND_BODY,
            AttackCallback(boost::bind(&EggMecaCtrlUnit_IronBall::OnHitBefore, this, _1)),
            AttackCallback(boost::bind(&EggMecaCtrlUnit_IronBall::OnHitAfter, this, _1)));
        CharaColliManagerSingleton::Instance()->RunAttackCallbacks(attack, hits, 0);
        delete hits;
    }
    return false;
}

void EggMecaCtrlUnit_IronBall::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = param.m_normal;
    param.m_damage = param.m_attacker.lock()->m_damage;
}

void EggMecaCtrlUnit_IronBall::OnHitAfter(AttackCallbackParam &param) {}

/* Sets velocity so that a ball thrown from start rises to the height apex and comes down on
 * target under gravity: the vertical part from apex, the horizontal part from the later root of
 * the height equation. Returns false when there is no positive flight time (behaviour from the
 * body). */
bool EggMecaCtrlUnit_IronBall::CalcThrowVelocity(const Vector3 *start, const Vector3 *target,
                                                 Vector3 *velocity, float apex, float gravity) {
    velocity->y = std::sqrt(2.0f * gravity * (apex - start->y));
    float root0;
    float root1;
    float time;
    if (SolveQuadratic(0.5f * -gravity, velocity->y, -(target->y - start->y), &root0, &root1)) {
        time = root0 > root1 ? root0 : root1;
    } else {
        return false;
    }
    if (time == 0.0f) {
        return false;
    }
    /* The copy of the difference is what the original measures (spelling inferred): it copies the
     * result of the subtraction to another temporary first (USA (GUPE8P) 0x802A3570). */
    float speed =
        Vector2(Vector2(start->x, start->z) - Vector2(target->x, target->z)).Length() / time;
    float angle = std::atan2(start->x - target->x, start->z - target->z);
    ScaledSinCos(&velocity->x, &velocity->z, angle, -speed);
    return true;
}

EggMecaCtrlUnit_Laser::EggMecaCtrlUnit_Laser(EggMecaVarParam *param, int index)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param), m_pitch(0.0f), m_yaw(0.0f), m_roll(0.0f),
      m_started(0), m_index(index) {
    m_phase = PHASE_AFTER_CTRL;
    m_eggMecaParam->m_laserStates[m_index] = STATE_OFF;
    m_eggMecaParam->m_requestedLaserStates[m_index] = STATE_NONE;
    //! @bug The original leaves m_end, m_length and m_width unset. When the charge starts,
    //! Update places the beam with the unset width and length before computing them, and the
    //! first UpdateBeam copies the unset m_end into m_previousEnd.
#ifndef SHADOW_MATCHING
    m_end = Vector3(0.0f, 0.0f, 0.0f);
    m_length = 0.0f;
    m_width = 0.0f;
#endif
}

EggMecaCtrlUnit_Laser::~EggMecaCtrlUnit_Laser() {
    StopEffects();
}

/* Stops both effects. */
void EggMecaCtrlUnit_Laser::StopEffects() {
    boost::shared_ptr<EffectElement> effect(m_beamEffect.lock());
    if (effect) {
        effect->Deactivate();
        effect.reset();
    }
    effect = m_hitEffect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

/* Moves m_origin to NODE_LASER0 (index 0) or NODE_LASER1 of the boss. */
void EggMecaCtrlUnit_Laser::UpdateOrigin() {
    RwMatrix matrix;
    MotionTransform *transform =
        stMtnGetNodeTransform(m_eggMecaParam->m_motion, m_index == 0 ? NODE_LASER0 : NODE_LASER1);
    MotionMatrixToRwMatrix(&matrix, &transform->matrix);
    m_origin = ToVector3(&matrix.pos);
}

/* Aims the beam at a point 5 below m_targetPosition and starts the sweep half of m_sweep to one
 * side: in yaw for index 0 (m_params.laserYawSweep degrees), in pitch for the other
 * (m_params.laserPitchSweep degrees). */
void EggMecaCtrlUnit_Laser::AimAtTarget() {
    UpdateOrigin();
    Vector3 target(m_eggMecaParam->m_targetPosition);
    target.y -= 5.0f;
    Vector3 direction(target - m_origin);
    m_roll = 0.0f;
    GetAngleXY(direction, &m_pitch, &m_yaw);
    if (m_index == 0) {
        m_sweep = DegreesToRadians(m_eggMecaParam->m_params.laserYawSweep);
        m_yaw -= 0.5f * m_sweep;
        return;
    }
    m_sweep = DegreesToRadians(m_eggMecaParam->m_params.laserPitchSweep);
    m_pitch += 0.5f * m_sweep;
}

/* The beam's direction: the aim plus the sweep so far. */
Angle3 EggMecaCtrlUnit_Laser::GetBeamRotation() {
    float pitch = m_pitch;
    float yaw = m_yaw;
    float roll = m_roll;
    if (m_index == 0) {
        yaw += m_sweepAngle;
    } else {
        pitch -= m_sweepAngle;
    }
    return Angle3(pitch, yaw, roll);
}

/* Places the hit effect at the beam's end. */
void EggMecaCtrlUnit_Laser::UpdateHitEffect(boost::shared_ptr<EffectElement> effect, bool started) {
    if (effect) {
        effect->SetBasePosition(m_end);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
}

/* Casts the beam 1000 units along its direction from m_origin and ends it at the first hit on the
 * land, dropping the hits behind it. When attack is set the remaining hits and the hits of a sphere
 * moved between the beam's last two ends are attacked. */
void EggMecaCtrlUnit_Laser::UpdateBeam(bool attack) {
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    Vector3 direction(0.0f, 0.0f, 1000.0f);
    Angle3 rotation = GetBeamRotation();
    direction = RotateX(direction, rotation.x);
    direction = RotateY(direction, rotation.y);
    Vector3 end(m_origin + direction);
    Line segment(m_origin, end);
    bool blocked = false;
    m_previousEnd = m_end;
    m_end = end;

    CollisionResultList *hits =
        collisionManager->FindHits(&segment, COLLISION_QUERY_ALL, CULLING_GROUP_ENEMY_ATTACK, 0, 0);
    if (hits) {
        CollisionResultIterator it;
        CollisionResultIterator next;
        for (it = CollisionResultIterator(hits->Begin()); it != hits->End(); it = next) {
            next = it;
            next++;
            if (blocked) {
                hits->Erase(it);
            } else if ((*it)->IsLandHit()) {
                if ((*it)->GetDetail() != 0) {
                    m_end = (*it)->GetDetail()->GetPoint();
                }
                blocked = true;
            }
        }
        if (attack) {
            boost::shared_ptr<CharaColliAttack> beamAttack(new CharaColliAttack);
            beamAttack->SetAttack(
                ATTACK_LEVEL_4, m_eggMecaParam->m_params.laserDamage, ATTACK_KIND_BODY,
                AttackCallback(boost::bind(&EggMecaCtrlUnit_Laser::OnHitBefore, this, _1)),
                AttackCallback(boost::bind(&EggMecaCtrlUnit_Laser::OnHitAfter, this, _1)));
            CharaColliManagerSingleton::Instance()->RunAttackCallbacks(beamAttack, hits, 0);
        }
        delete hits;
    }

    m_length = Vector3(m_origin - m_end).Length() / m_eggMecaParam->m_params.laserEffectLength;
    if (!m_started) {
        m_previousEnd = m_end;
        m_started = 1;
        if (attack) {
            m_hitEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->m_effectLaunchInfo),
                EGG_MECA_EFFECT_BEAM_HIT);
            if (blocked) {
                boost::shared_ptr<EffectElement> effect(m_hitEffect.lock());
                UpdateHitEffect(effect, false);
            }
        }
    } else if (attack) {
        if (blocked) {
            boost::shared_ptr<EffectElement> effect(m_hitEffect.lock());
            UpdateHitEffect(effect, true);
        }
        Sphere sphere(&m_previousEnd, m_eggMecaParam->m_params.laserHitRadius);
        Vector3 motion(m_previousEnd - m_end);
        hits = collisionManager->FindHitsAlongMotion(&sphere, &motion, COLLISION_QUERY_OBJECTS,
                                                     CULLING_GROUP_ENEMY_ATTACK, 0, 0, 0, false);
        if (hits) {
            boost::shared_ptr<CharaColliAttack> sweepAttack(new CharaColliAttack);
            sweepAttack->SetAttack(
                ATTACK_LEVEL_4, m_eggMecaParam->m_params.laserDamage, ATTACK_KIND_BODY,
                AttackCallback(boost::bind(&EggMecaCtrlUnit_Laser::OnHitBefore, this, _1)),
                AttackCallback(boost::bind(&EggMecaCtrlUnit_Laser::OnHitAfter, this, _1)));
            CharaColliManagerSingleton::Instance()->RunAttackCallbacks(sweepAttack, hits, 0);
            delete hits;
        }
    }
}

/* Places the beam effect at m_origin along the beam, m_width wide and m_length long. */
void EggMecaCtrlUnit_Laser::UpdateBeamEffect() {
    boost::shared_ptr<EffectElement> effect(m_beamEffect.lock());
    if (effect) {
        Angle3 rotation = GetBeamRotation();
        UpdateOrigin();
        Matrix34 matrix(Matrix34::Translation(m_origin));
        matrix.RotateY(rotation.y);
        matrix.RotateX(rotation.x);
        matrix.Scale(Vector3(m_width, m_width, m_length));
        effect->SetBaseMatrix(matrix);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
}

bool EggMecaCtrlUnit_Laser::Update(float arg) {
    if (m_eggMecaParam->m_attacksCanceled) {
        m_eggMecaParam->m_laserStates[m_index] = STATE_OFF;
        m_eggMecaParam->m_requestedLaserStates[m_index] = STATE_NONE;
    }
    if (m_eggMecaParam->m_requestedLaserStates[m_index] != STATE_NONE) {
        if (m_eggMecaParam->m_requestedLaserStates[m_index] !=
            m_eggMecaParam->m_laserStates[m_index]) {
            m_eggMecaParam->m_laserStates[m_index] =
                m_eggMecaParam->m_requestedLaserStates[m_index];
            m_eggMecaParam->m_requestedLaserStates[m_index] = STATE_NONE;
            switch (m_eggMecaParam->m_laserStates[m_index]) {
            case STATE_OFF:
                break;
            case STATE_CHARGE:
                m_beamEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
                    boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->m_effectLaunchInfo),
                    EGG_MECA_EFFECT_BEAM);
                AimAtTarget();
                m_sweepAngle = 0.0f;
                UpdateBeamEffect();
                m_fireTime = 0.0f;
                m_chargeTime = 0.0f;
                break;
            case STATE_FIRE:
                m_started = 0;
                break;
            }
        } else {
            m_eggMecaParam->m_requestedLaserStates[m_index] = STATE_NONE;
        }
    }

    switch (m_eggMecaParam->m_laserStates[m_index]) {
    case STATE_CHARGE:
        m_chargeTime += g_gameState.frameTime.character.time;
        if (m_chargeTime >= m_eggMecaParam->m_params.laserChargeTime) {
            m_chargeTime = m_eggMecaParam->m_params.laserChargeTime;
            m_eggMecaParam->m_requestedLaserStates[m_index] = STATE_FIRE;
        }
        UpdateBeam(false);
        if (m_eggMecaParam->m_params.laserChargeTime != 0.0f) {
            m_width = m_chargeTime / m_eggMecaParam->m_params.laserChargeTime;
        } else {
            m_width = 1.0f;
        }
        UpdateBeamEffect();
        break;
    case STATE_FIRE:
        m_fireTime += g_gameState.frameTime.character.time;
        if (m_fireTime >= m_eggMecaParam->m_params.laserFireTime) {
            m_fireTime = m_eggMecaParam->m_params.laserFireTime;
            m_eggMecaParam->m_requestedLaserStates[m_index] = STATE_OFF;
            StopEffects();
        }
        if (m_eggMecaParam->m_params.laserFireTime != 0.0f) {
            m_sweepAngle = m_fireTime * (m_sweep / m_eggMecaParam->m_params.laserFireTime);
        }
        UpdateBeam(true);
        UpdateBeamEffect();
        break;
    case STATE_OFF:
        m_chargeTime = 0.0f;
        m_fireTime = 0.0f;
        StopEffects();
        break;
    }
    return false;
}

void EggMecaCtrlUnit_Laser::OnHitBefore(AttackCallbackParam &param) {
    param.m_damage = param.m_attacker.lock()->m_damage;
}

void EggMecaCtrlUnit_Laser::OnHitAfter(AttackCallbackParam &param) {}

EggMecaCtrlUnit_Bomb::EggMecaCtrlUnit_Bomb(EggMecaVarParam *param, Vector3 center, float angle,
                                           float angularSpeed)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param), m_center(center), m_angle(angle),
      m_angularSpeed(angularSpeed) {
    m_phase = PHASE_AFTER_CTRL;
    m_distance = m_eggMecaParam->m_params.bombStartDistance;
    UpdatePosition();
    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->m_effectLaunchInfo),
        EGG_MECA_EFFECT_EGGBALL);
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect) {
        effect->SetBasePosition(m_position);
        effect->SetBaseRotation(Vector3(0.0f, m_angle, 0.0f));
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
    m_time = 0.0f;
    m_velocity = m_eggMecaParam->m_params.bombSpeed;
    m_state = STATE_NONE;
    m_request = STATE_GROW;
}

EggMecaCtrlUnit_Bomb::~EggMecaCtrlUnit_Bomb() {
    boost::shared_ptr<EffectElement> effect(m_effect.lock());
    if (effect) {
        effect->Deactivate();
        effect.reset();
    }
}

bool EggMecaCtrlUnit_Bomb::Update(float arg) {
    if (m_eggMecaParam->m_attacksCanceled) {
        return true;
    }
    if (!m_eggMecaParam->m_motion) {
        return false;
    }
    if (m_request != STATE_NONE) {
        if (m_request != m_state) {
            m_state = m_request;
            m_request = STATE_NONE;
        } else {
            m_request = STATE_NONE;
        }
    }
    m_previousPosition = m_position;

    switch (m_state) {
    case STATE_GROW: {
        m_time += g_gameState.frameTime.character.time;
        if (m_time >= m_eggMecaParam->m_params.bombGrowTime) {
            m_time = m_eggMecaParam->m_params.bombGrowTime;
            m_request = STATE_MOVE;
        }
        boost::shared_ptr<EffectElement> effect(m_effect.lock());
        if (effect) {
            float scale = m_time / m_eggMecaParam->m_params.bombGrowTime;
            Matrix34 matrix(Matrix34::Translation(m_position));
            matrix.RotateY(m_angle);
            matrix.Scale(Vector3(scale, scale, scale));
            effect->SetBaseMatrix(matrix);
        }
        break;
    }
    case STATE_MOVE: {
        IntegrateDistance(m_distance, m_velocity, m_eggMecaParam->m_params.bombAcceleration,
                          m_eggMecaParam->m_params.bombDrag, g_gameState.frameTime.character.time);
        if (m_eggMecaParam->m_params.bombEndDistance < m_distance) {
            m_request = STATE_END;
        }
        m_angle += m_angularSpeed * g_gameState.frameTime.character.time;
        UpdatePosition();
        boost::shared_ptr<EffectElement> effect(m_effect.lock());
        if (effect) {
            effect->SetBasePosition(m_position);
            effect->SetBaseRotation(Vector3(0.0f, m_angle, 0.0f));
        }
        break;
    }
    case STATE_END:
        return true;
    }

    float radius = m_eggMecaParam->m_params.bombRadius;
    CollisionManager *collisionManager = CollisionManagerSingleton::Instance();
    Sphere sphere(&m_previousPosition, radius);
    Vector3 motion(m_position - m_previousPosition);
    CollisionResultList *hits = collisionManager->FindHitsAlongMotion(
        &sphere, &motion, COLLISION_QUERY_OBJECTS, CULLING_GROUP_ENEMY_ATTACK, 0, 0, 0, false);
    if (hits) {
        boost::shared_ptr<CharaColliAttack> attack(new CharaColliAttack);
        attack->SetAttack(ATTACK_LEVEL_4, 1.0f, ATTACK_KIND_BODY,
                          AttackCallback(boost::bind(&EggMecaCtrlUnit_Bomb::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&EggMecaCtrlUnit_Bomb::OnHitAfter, this, _1)));
        CharaColliManagerSingleton::Instance()->RunAttackCallbacks(attack, hits, 0);
        delete hits;
    }
    return false;
}

/* Puts m_position at m_distance from m_center and m_params.bombHeight above it, turned by
 * m_angle about the y axis. */
void EggMecaCtrlUnit_Bomb::UpdatePosition() {
    m_position =
        m_center + RotateY(Vector3(0.0f, m_eggMecaParam->m_params.bombHeight, m_distance), m_angle);
}

void EggMecaCtrlUnit_Bomb::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = -param.m_normal;
    param.m_damage = param.m_attacker.lock()->m_damage;
}

void EggMecaCtrlUnit_Bomb::OnHitAfter(AttackCallbackParam &param) {}

/* The one-dimensional form of IntegrateMotion: advances a position and a velocity by duration under
 * a constant acceleration and a drag coefficient. */
void EggMecaCtrlUnit_Bomb::IntegrateDistance(float &position, float &velocity,
                                             const float &acceleration, float drag,
                                             float duration) {
    if (drag <= 0.0f) {
        position = position + velocity * duration + duration * (acceleration * duration) / 2.0f;
        velocity = velocity + acceleration * duration;
    } else {
        float decay = 1.0f / powf(2.7182817f, drag * duration);
        float inverseDrag = 1.0f / drag;
        position = position + acceleration * inverseDrag * duration +
                   (drag * velocity - acceleration) * inverseDrag * inverseDrag * (1.0f - decay);
        velocity = acceleration * inverseDrag + (velocity - acceleration * inverseDrag) * decay;
    }
}

EggMecaCtrlUnit_RollUpper::EggMecaCtrlUnit_RollUpper(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_angle = 0.0f;
    m_angularVelocity = 0.0f;
    if (m_eggMecaParam->m_motion) {
        m_callback = boost::function1<void, _stMtnCallbackParam &>(
            boost::bind(&EggMecaCtrlUnit_RollUpper::OnMotionNode, this, _1));
        stMtnSetNodeCallback(m_eggMecaParam->m_motion, NODE_UPPER_BODY, DispatchMotionCallback,
                             &m_callback);
    }
}

EggMecaCtrlUnit_RollUpper::~EggMecaCtrlUnit_RollUpper() {
    boost::shared_ptr<EffectElement> effect;
    effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

bool EggMecaCtrlUnit_RollUpper::Update(float arg) {
    m_duration = arg;
    return false;
}

void EggMecaCtrlUnit_RollUpper::OnMotionNode(_stMtnCallbackParam &param) {
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, param.matrix);
    if (m_eggMecaParam->m_rollingUpper) {
        IntegrateAngle(m_angle, m_angularVelocity, m_eggMecaParam->m_params.rollAcceleration,
                       m_eggMecaParam->m_params.rollDrag, m_duration);
    } else if (m_angularVelocity != 0.0f) {
        if (m_angularVelocity > m_eggMecaParam->m_params.minRollSpeed) {
            IntegrateAngle(m_angle, m_angularVelocity, 0.0f, m_eggMecaParam->m_params.rollDrag,
                           m_duration);
        } else {
            m_angle = StepAngle(0.0f, m_angle, m_angularVelocity * m_duration);
            if (m_angle == 0.0f) {
                m_angularVelocity = 0.0f;
            }
        }
    }
    matrix.RotateY(m_angle);
    Matrix34ToMotionMatrix(param.matrix, &matrix);

    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetBaseMatrix(matrix);
    } else {
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->m_effectLaunchInfo),
            EGG_MECA_EFFECT_EGGLIGHT);
        boost::shared_ptr<EffectElement> created = m_effect.lock();
        if (created) {
            created->SetBaseMatrix(matrix);
            created->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
    }
}

/* IntegrateDistance for an angle: the same drag integration, passing the angle to NormalizeAngle
 * (which returns it wrapped to [-pi, pi]) after each step. */
//! @bug Both branches discard the wrapped angle that NormalizeAngle returns, so the angle is never
//! wrapped.
void EggMecaCtrlUnit_RollUpper::IntegrateAngle(float &angle, float &velocity,
                                               const float &acceleration, float drag,
                                               float duration) {
    if (drag <= 0.0f) {
        angle = angle + velocity * duration + duration * (acceleration * duration) / 2.0f;
        NormalizeAngle(angle);
        velocity = velocity + acceleration * duration;
    } else {
        float decay = 1.0f / powf(2.7182817f, drag * duration);
        float inverseDrag = 1.0f / drag;
        angle = angle + acceleration * inverseDrag * duration +
                (drag * velocity - acceleration) * inverseDrag * inverseDrag * (1.0f - decay);
        NormalizeAngle(angle);
        velocity = acceleration * inverseDrag + (velocity - acceleration * inverseDrag) * decay;
    }
}

/* Returns target when current is within step of it (the difference wrapped to [-pi, pi]), and
 * otherwise current + step wrapped to [-pi, pi]. The step is added whichever side target is on. */
float EggMecaCtrlUnit_RollUpper::StepAngle(float target, float current, float step) {
    float difference = AngleDifference(target, current);
    if (difference <= step && difference >= -step) {
        return target;
    }

    float result = current + step;
    if (result < -g_pi) {
        result += 2.0f * g_pi;
    } else if (result > g_pi) {
        result -= 2.0f * g_pi;
    }
    return result;
}

EggMecaCtrlUnit_ShockWave::EggMecaCtrlUnit_ShockWave(EggMecaVarParam *param, int effectIndex)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param), m_time(0.0f), m_effectIndex(effectIndex) {
    m_phase = PHASE_POST_MODE;

    Vector3 position;
    boost::shared_ptr<EffectElement> effect(Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_eggMecaParam->m_effectLaunchInfo), m_effectIndex));
    //! @bug position is set only when the effect starts; the collision object, m_position and the
    //! vibration below read it uninitialized when it does not.
#ifndef SHADOW_MATCHING
    position = m_eggMecaParam->m_ironBallPosition;
    position.y = 0.0f;
#endif
    if (effect) {
        position = m_eggMecaParam->m_ironBallPosition;
        position.y = 0.0f;
        effect->SetBasePosition(position);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }

    CameraManager::Instance()->StartShake(m_eggMecaParam->m_params.shakeDuration,
                                          m_eggMecaParam->m_params.shakeAmplitude,
                                          m_eggMecaParam->m_params.shakeFrequency, 0);
    m_colli = CharaColliManagerSingleton::Instance()->CreateSphere(
        position, m_eggMecaParam->m_params.ironBallRadius, 0x40000, CULLING_GROUP_ENEMY_ATTACK, 0,
        g_noOwner, g_zeroVector);
    m_colli->SetWantsHitInfo(true);
    m_position = position;
    m_half = effectIndex == EGG_MECA_EFFECT_EGGSHOCKWAVE_B;

    if (m_colli) {
        boost::weak_ptr<CharaColliAttack> attackWeak(
            CharaColliManagerSingleton::Instance()->CreateAttack(m_colli));
        if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
            attack->m_attackEnabled = true;
            attack->m_strength = ATTACK_LEVEL_4;
            attack->m_damage = 4.0f;
            attack->m_kindFlags = ATTACK_KIND_EXPLOSION;
            attack->m_hitBeforeCallback =
                AttackCallback(boost::bind(&EggMecaCtrlUnit_ShockWave::OnHitBefore, this, _1));
        }
    }

    Vibration::StartWithPos(8, &position, Vibration::PAD_ALL);
}

EggMecaCtrlUnit_ShockWave::~EggMecaCtrlUnit_ShockWave() {}

bool EggMecaCtrlUnit_ShockWave::Update(float arg) {
    bool finished = false;
    m_time += arg;
    if (m_time >= m_eggMecaParam->m_params.shockWaveTime) {
        m_time = m_eggMecaParam->m_params.shockWaveTime;
        finished = true;
    }
    if (m_colli) {
        float scale = m_half ? 0.5f : 1.0f;
        float endRadius = m_eggMecaParam->m_params.shockWaveRadius * scale;
        float startRadius = m_eggMecaParam->m_params.ironBallRadius;
        float radius =
            m_time * ((endRadius - startRadius) / m_eggMecaParam->m_params.shockWaveTime) +
            startRadius;
        Vector3 position(m_position);
        float length = radius / std::cos(0.45f * g_pi);
        position.y -= length * std::sin(0.45f * g_pi);
        m_colli->SetPosition(position);
        m_colli->SetSize(length, 0.0f, 0.0f, -2);
    }
    return finished;
}

void EggMecaCtrlUnit_ShockWave::OnHitBefore(AttackCallbackParam &param) {}

EggMecaCtrlUnit_DispAura::EggMecaCtrlUnit_DispAura(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param), m_clump(0), m_motionBinding(0),
      m_materialParam(0) {
    m_phase = PHASE_AFTER_CTRL;
    RpClump *source = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_BOSS, EggMecaFile::EGGBOSSGLARE_DFF));
    TextureUVAnimManager::Instance()->Register("Aura", source);
    if (source) {
        m_clump = RpClumpClone(source);
    }
    if (m_clump) {
        WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
        RpWorld *world = LandManager::Instance()->GetWorld(index);
        SetClumpWorld(world, m_clump);
        if (m_eggMecaParam->m_motion) {
            m_motionBinding = new MotionBinding(m_clump, m_eggMecaParam->m_motion);
        }
        m_materialParam = new MaterialParam;
        if (m_materialParam) {
            m_materialParam->lightNum = 8;
            m_materialParam->SetAlpha(m_eggMecaParam->m_alpha);
            SetClumpMaterialParam(m_clump, m_materialParam);
        }
    }
    m_visible = 1;
}

EggMecaCtrlUnit_DispAura::~EggMecaCtrlUnit_DispAura() {
    TextureUVAnimManager::Instance()->Unregister("Aura");
    if (m_motionBinding) {
        delete m_motionBinding;
        m_motionBinding = 0;
    }
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
    }
    if (m_materialParam) {
        delete m_materialParam;
        m_materialParam = 0;
    }
}

bool EggMecaCtrlUnit_DispAura::Update(float arg) {
    if (m_eggMecaParam->m_auraVisible) {
        if (!m_visible && m_clump) {
            WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clump));
            RpWorld *world = LandManager::Instance()->GetWorld(index);
            SetClumpWorld(world, m_clump);
        }
        if (m_motionBinding) {
            m_motionBinding->Update(&m_eggMecaParam->m_modelOffset);
        }
        if (m_materialParam) {
            m_materialParam->SetAlpha(m_eggMecaParam->m_alpha);
            m_materialParam->uvAnimTime = g_gameState.frameTime.character.time;
        }
    } else if (m_visible && m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
    }
    m_visible = m_eggMecaParam->m_auraVisible;
    return false;
}

EggMecaCtrlUnit_DispGuideCircle::~EggMecaCtrlUnit_DispGuideCircle() {}

bool EggMecaCtrlUnit_DispGuideCircle::Update(float arg) {
    return false;
}

EggMecaCtrlUnit_AdjustCircleArea::EggMecaCtrlUnit_AdjustCircleArea(EggMecaVarParam *param)
    : BossCtrlUnit(param), EggMecaCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
}

EggMecaCtrlUnit_AdjustCircleArea::~EggMecaCtrlUnit_AdjustCircleArea() {}

bool EggMecaCtrlUnit_AdjustCircleArea::Update(float arg) {
    Vector3 position(m_eggMecaParam->m_charInfo->m_position);
    position.y = 0.0f;
    switch (g_gameState.currentStage.stageNumber) {
    case 310:
        if (position.x < -m_eggMecaParam->m_params.areaHalfWidth) {
            position.x = -m_eggMecaParam->m_params.areaHalfWidth;
        } else if (position.x > m_eggMecaParam->m_params.areaHalfWidth) {
            position.x = m_eggMecaParam->m_params.areaHalfWidth;
        }
        if (position.z < -m_eggMecaParam->m_params.areaHalfWidth) {
            position.z = -m_eggMecaParam->m_params.areaHalfWidth;
        } else if (position.z > m_eggMecaParam->m_params.areaHalfWidth) {
            position.z = m_eggMecaParam->m_params.areaHalfWidth;
        }
        m_eggMecaParam->m_charInfo->m_position.x = position.x;
        m_eggMecaParam->m_charInfo->m_position.z = position.z;
        break;
    case 411:
        if (position.Length() > m_eggMecaParam->m_params.areaRadius) {
            position = position.Normalized() * m_eggMecaParam->m_params.areaRadius;
        }
        m_eggMecaParam->m_charInfo->m_position.x = position.x;
        m_eggMecaParam->m_charInfo->m_position.z = position.z;
        break;
    case 511:
        if (m_eggMecaParam->m_hp / m_eggMecaParam->m_fullHp < 0.5f &&
            m_eggMecaParam->m_mode != EggMecaModeCtrlUnit::MODE_BELOW_HALF) {
            float distance = position.Length();
            if (distance > m_eggMecaParam->m_params.areaOuterRadius) {
                position = position.Normalized() * m_eggMecaParam->m_params.areaOuterRadius;
            } else if (distance != 0.0f && distance < m_eggMecaParam->m_params.areaInnerRadius) {
                position = position.Normalized() * m_eggMecaParam->m_params.areaInnerRadius;
            }
            m_eggMecaParam->m_charInfo->m_position.x = position.x;
            m_eggMecaParam->m_charInfo->m_position.z = position.z;
        }
        break;
    }
    return false;
}
