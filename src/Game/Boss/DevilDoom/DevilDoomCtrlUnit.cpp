/* The control units of the DEVIL_DOOM boss (class names from RTTI). File name inferred from the
 * classes. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Boss/DevilDoom/DevilDoomCtrlUnit.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Boss/BossFile.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "boost/bind.hpp"
#include "Game/Boss/BossCharInfo.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Math/AngleConversion.h"
#include "Game/GameInfo/GiHPGaugeEnemy.h"
#include "Game/Boss/BossTargetImpl.h"
#include "Game/Boss/BossVarParam.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Boss/BossCharaColliImpl.h"
#include "Game/System/SharedList.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/GameState/GameState.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Enemy/EnemyMotionEventArg.h"
#include "Game/Enemy/EnemyEffect.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerManage.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Motion/MotionBinding.h"
#include "Game/Motion/MotionMatrix.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/ClumpAttribute.h"
#include "Game/Motion/MotionPack.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionRange.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/MessageManager.h"
#include "rw/rpworld.h"
#include <cmath>

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;

/* Turns matrix towards target, at most maxAngle away from its z axis (name and behaviour
 * inferred). */
void TurnMatrixTowards(Matrix34 *matrix, const Vector3 *target, float maxAngle) {
    float limit = std::tan(maxAngle);
    Vector3 local = matrix->Inverse().TransformPoint(*target);
    float depth = std::fabs(local.z);
    if (depth < 0.0001) {
        float length = std::sqrt(local.x * local.x + local.y * local.y);
        if (length < 0.0001) {
            return;
        }
        float scale = limit / length;
        local.x *= scale;
        local.y *= scale;
    } else {
        local.x /= depth;
        local.y /= depth;
        float length = std::sqrt(local.x * local.x + local.y * local.y);
        if (length > limit) {
            float scale = limit / length;
            local.x *= scale;
            local.y *= scale;
        }
    }
    float pitch = std::atan(-local.y);
    float yaw = std::atan(local.x);
    matrix->RotateX(pitch);
    matrix->RotateY(yaw);
}

DevilDoomCtrlUnit_GetStatus::DevilDoomCtrlUnit_GetStatus(DevilDoomVarParam *param)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_PRE_MODE;
    /* DevilDoomVarParam leaves m_targetPosition and m_previousTargetPosition unset. The only
     * player-dependent stores are this constructor's copy of the player position into
     * m_previousTargetPosition and Update's copy into m_targetPosition (while m_targetFixed is
     * clear), each only when the player can be locked. Update then subtracts
     * m_previousTargetPosition from m_targetPosition on every call (USA (GUPE8P) 0x8030ADFC),
     * before its own clamp of m_targetPosition and its unconditional copy of m_targetPosition into
     * m_previousTargetPosition. So without a locked player here and on the first update, the first
     * subtraction reads unset values. Portable builds start both vectors at zero. */
#ifndef SHADOW_MATCHING
    m_devilDoomParam->m_targetPosition = Vector3(0.0f, 0.0f, 0.0f);
    m_devilDoomParam->m_previousTargetPosition = Vector3(0.0f, 0.0f, 0.0f);
#endif
    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_devilDoomParam->m_previousTargetPosition = playerInfo->m_position;
    }
}

DevilDoomCtrlUnit_GetStatus::~DevilDoomCtrlUnit_GetStatus() {}

/* Tracks the player (m_playerPosition, and m_targetPosition while m_targetFixed is clear,
 * following at most m_params.targetFollowSpeed a second), the boss's distance and angles to it, its
 * health and remaining battle-time fraction in four steps, and counts down four timers (behaviour
 * inferred). */
bool DevilDoomCtrlUnit_GetStatus::Update(float arg) {
    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    boost::shared_ptr<CharInfo> playerInfo = player.lock();
    if (playerInfo) {
        m_devilDoomParam->m_playerPosition = playerInfo->m_position;
        if (!m_devilDoomParam->m_targetFixed) {
            m_devilDoomParam->m_targetPosition = playerInfo->m_position;
        }
    }

    Vector3 offset(m_devilDoomParam->m_targetPosition - m_devilDoomParam->m_previousTargetPosition);
    if (offset.Length() > m_devilDoomParam->m_params.targetFollowSpeed * arg) {
        offset = offset.Normalized() * m_devilDoomParam->m_params.targetFollowSpeed * arg;
        m_devilDoomParam->m_targetPosition = m_devilDoomParam->m_previousTargetPosition + offset;
    }
    m_devilDoomParam->m_previousTargetPosition = m_devilDoomParam->m_targetPosition;

    offset = m_devilDoomParam->m_targetPosition - m_devilDoomParam->m_charInfo->m_position;
    offset.y = 0.0f;
    m_devilDoomParam->m_targetDistance = offset.Length();

    m_devilDoomParam->m_facingYaw = m_devilDoomParam->m_charInfo->m_rotation.y;
    if (m_devilDoomParam->m_motionMirrored) {
        m_devilDoomParam->m_facingYaw += 0.5f * g_pi;
    } else {
        m_devilDoomParam->m_facingYaw -= 0.5f * g_pi;
    }
    while (std::fabs(m_devilDoomParam->m_facingYaw) > g_pi) {
        m_devilDoomParam->m_facingYaw +=
            m_devilDoomParam->m_facingYaw > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
    }
    m_devilDoomParam->m_targetAngle = std::atan2(-offset.x, -offset.z);
    m_devilDoomParam->m_targetYawDelta =
        m_devilDoomParam->m_targetAngle - m_devilDoomParam->m_facingYaw;
    while (std::fabs(m_devilDoomParam->m_targetYawDelta) > g_pi) {
        m_devilDoomParam->m_targetYawDelta +=
            m_devilDoomParam->m_targetYawDelta > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
    }

    m_devilDoomParam->m_healthRatio = m_devilDoomParam->m_hp / m_devilDoomParam->m_fullHp;
    m_devilDoomParam->m_healthQuarter = static_cast<s32>(4.0f * m_devilDoomParam->m_healthRatio);
    if (m_devilDoomParam->m_healthQuarter > 3) {
        m_devilDoomParam->m_healthQuarter = 3;
    }
    if (m_devilDoomParam->m_healthQuarter < 0) {
        m_devilDoomParam->m_healthQuarter = 0;
    }
    m_devilDoomParam->m_remainingTimeRatio = (600.0f - m_devilDoomParam->m_battleTime) / 600.0f;
    m_devilDoomParam->m_remainingTimeQuarter =
        static_cast<s32>(4.0f * m_devilDoomParam->m_remainingTimeRatio);
    if (m_devilDoomParam->m_remainingTimeQuarter > 3) {
        m_devilDoomParam->m_remainingTimeQuarter = 3;
    }
    if (m_devilDoomParam->m_remainingTimeQuarter < 0) {
        m_devilDoomParam->m_remainingTimeQuarter = 0;
    }

    m_devilDoomParam->m_psychoTimer -= arg;
    m_devilDoomParam->m_psychoThrowTimer -= arg;
    m_devilDoomParam->m_fireBreathTimer -= arg;
    m_devilDoomParam->m_bitAppearTimer -= arg;
    return false;
}

/* Installs OnDamage of this unit on the attack object of the boss's collision object number
 * index. */
DevilDoomCtrlUnit_AttackCallback::DevilDoomCtrlUnit_AttackCallback(DevilDoomVarParam *param,
                                                                   int index)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_PRE_MODE;

    SharedList<CharaColliBase>::Iterator it;
    int i;
    for (it = m_devilDoomParam->m_charaColli->m_collis.Begin(), i = 0;
         it != m_devilDoomParam->m_charaColli->m_collis.End(); it++, i++) {
        if (i == index) {
            boost::weak_ptr<CharaColliAttack> attackWeak =
                CharaColliManagerSingleton::Instance()->GetAttack(*it);
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            attack->m_damageCallback = GetDamageCallback();
        }
    }
}

/* A hit on an eye: ATTACK_RESULT_BLOCKED while m_invincible is set, otherwise ATTACK_RESULT_DAMAGED
 * with the damage effect, and the boss's health drops by the damage. Then MODE_DEATH at no health,
 * MODE_BELOW_HALF when the health falls below half, otherwise MODE_GET_ATK (behaviour inferred). */
void DevilDoomCtrlUnit_AttackCallbackEye::OnDamage(AttackCallbackParam &param) {
    if (m_devilDoomParam->m_invincible) {
        param.m_result = ATTACK_RESULT_BLOCKED;
        return;
    }
    param.m_result = ATTACK_RESULT_DAMAGED;

    m_devilDoomParam->AddCtrlUnit(new BossCtrlUnit_DamageEff(m_devilDoomParam));
    Vector3 effectVector(g_zeroVector);
    LaunchEnemyEffectAtDirection(param.m_point, &effectVector, COMMON_EFFECT_HIT_A);
    AudioManager::Instance()->Play(SE_ZH066_DAMAGE, &param.m_point, 0, SE_OPTION_POSITION);

    float previousHealth = m_devilDoomParam->m_hp;
    m_devilDoomParam->m_hp = previousHealth - param.m_damage;
    if (m_devilDoomParam->m_hp < 0.0f) {
        m_devilDoomParam->m_hp = 0.0f;
    }
    float health = m_devilDoomParam->m_hp;
    StageStatus *stageStatus = StageStatus::Instance();
    stageStatus->m_gauges.Add(HeroDarkGauges::HERO,
                              (float)m_devilDoomParam->m_params.heroGaugePerDamage *
                                  param.m_damage);

    if (health <= 0.0f) {
        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_DEATH;
        return;
    }
    if (previousHealth / m_devilDoomParam->m_fullHp >= 0.5f &&
        health / m_devilDoomParam->m_fullHp < 0.5f) {
        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_BELOW_HALF;
        return;
    }
    m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_GET_ATK;
}

/* Hits on an eye count only while that eye is open (m_eyeOpen); else ATTACK_RESULT_BLOCKED. */
void DevilDoomCtrlUnit_AttackCallbackEyeR::OnDamage(AttackCallbackParam &param) {
    if (!m_devilDoomParam->m_eyeOpen[0]) {
        param.m_result = ATTACK_RESULT_BLOCKED;
    } else {
        DevilDoomCtrlUnit_AttackCallbackEye::OnDamage(param);
    }
}

void DevilDoomCtrlUnit_AttackCallbackEyeL::OnDamage(AttackCallbackParam &param) {
    if (!m_devilDoomParam->m_eyeOpen[1]) {
        param.m_result = ATTACK_RESULT_BLOCKED;
    } else {
        DevilDoomCtrlUnit_AttackCallbackEye::OnDamage(param);
    }
}

/* The chest refuses every hit. */
void DevilDoomCtrlUnit_AttackCallbackChest::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;
}

DevilDoomCtrlUnit_Move::DevilDoomCtrlUnit_Move(DevilDoomVarParam *param)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
}

DevilDoomCtrlUnit_Move::~DevilDoomCtrlUnit_Move() {}

/* Turns the boss towards m_targetAngle at m_params.turnSpeed degrees a second, unless m_turnStopped
 * is set, and keeps the remaining turn in m_remainingTurn (behaviour inferred). */
bool DevilDoomCtrlUnit_Move::Update(float arg) {
    if (!m_devilDoomParam->m_turnStopped) {
        float turn = m_devilDoomParam->m_targetAngle - m_devilDoomParam->m_facingYaw;
        while (std::fabs(turn) > g_pi) {
            turn += turn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }
        m_devilDoomParam->m_turnSpeed = DegreesToRadians(m_devilDoomParam->m_params.turnSpeed);
        if (std::fabs(turn) < m_devilDoomParam->m_turnSpeed * arg) {
            m_devilDoomParam->m_turnSpeed = 0.0f;
        } else {
            if (turn < 0.0f) {
                m_devilDoomParam->m_turnSpeed = -m_devilDoomParam->m_turnSpeed;
            }
            turn = m_devilDoomParam->m_turnSpeed * arg;
        }
        m_devilDoomParam->m_charInfo->m_rotation.y += turn;
        m_devilDoomParam->m_facingYaw += turn;
    } else {
        m_devilDoomParam->m_turnSpeed = 0.0f;
    }

    m_devilDoomParam->m_remainingTurn =
        m_devilDoomParam->m_targetAngle - m_devilDoomParam->m_facingYaw;
    while (std::fabs(m_devilDoomParam->m_remainingTurn) > g_pi) {
        m_devilDoomParam->m_remainingTurn +=
            m_devilDoomParam->m_remainingTurn > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
    }
    return false;
}

DevilDoomCtrlUnit_FixLookCharCamera::DevilDoomCtrlUnit_FixLookCharCamera(DevilDoomVarParam *param)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param), BossCtrlUnit_FixLookCharCamera(param) {
    m_offset = Vector3(0.0f, MetersToUnits(5.0f), 0.0f);
}

/* Fixes the camera on the boss while m_fadeOut is clear (behaviour inferred). */
bool DevilDoomCtrlUnit_FixLookCharCamera::UpdateCondition() {
    return m_devilDoomParam->m_fadeOut == 0;
}

DevilDoomCtrlUnit_AdjustEye::DevilDoomCtrlUnit_AdjustEye(DevilDoomVarParam *param)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_callback = GetMotionCallback();
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x403, DispatchMotionCallback, &m_callback);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x3F9, DispatchMotionCallback, &m_callback);
    m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
        DEVIL_DOOM_EFFECT_DEVILEYE);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->SetMatrixSource(&m_effectMatrix);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
    m_blend = 0.0f;
}

DevilDoomCtrlUnit_AdjustEye::~DevilDoomCtrlUnit_AdjustEye() {
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x403, 0, 0);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x3F9, 0, 0);
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
    }
}

/* Moves m_blend towards 1 while m_eyeTrackEnabled is set and towards 0 otherwise. Shows the eye
 * effect while m_eyeOpen[0] or m_eyeOpen[1] is set, unless m_fadeOut hides it (behaviour
 * inferred). */
bool DevilDoomCtrlUnit_AdjustEye::Update(float arg) {
    m_step = arg;
    if (m_devilDoomParam->m_eyeTrackEnabled) {
        m_blend += m_devilDoomParam->m_params.eyeTrackBlendRate * arg;
        if (m_blend > 1.0f) {
            m_blend = 1.0f;
        }
    } else {
        m_blend -= m_devilDoomParam->m_params.eyeTrackBlendRate * arg;
        if (m_blend < 0.0f) {
            m_blend = 0.0f;
        }
    }
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        if (m_devilDoomParam->m_fadeOut) {
            effect->Hide();
        } else if (m_devilDoomParam->m_eyeOpen[0] || m_devilDoomParam->m_eyeOpen[1]) {
            effect->Show();
        } else {
            effect->Hide();
        }
    }
    return false;
}

/* Opens (m_eyeOpen[index] set) or closes eye node 0x403 or 0x3F9 at m_params.eyeOpenSpeed degrees a
 * second, keeping m_eyeAngles[index] between 0 and pi radians. Only when the subtraction takes the
 * angle strictly below zero is it clamped to 0 and the eye turned towards m_targetPosition (at most
 * 60 degrees, by m_blend); landing exactly on zero skips the turn for that frame. The eye effect
 * matrix is copied whenever m_eyeOpen[index] is set, and the matching target gets the matrix's z
 * axis in every case, also while the eye is closing (behaviour inferred). */
void DevilDoomCtrlUnit_AdjustEye::OnMotionCallback(_stMtnCallbackParam &param) {
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, param.matrix);
    bool open = false;
    int index = 0;
    switch (param.nodeId) {
    case 0x403:
        index = 0;
        break;
    case 0x3F9:
        index = 1;
        break;
    }
    if (m_devilDoomParam->m_eyeOpen[index]) {
        m_devilDoomParam->m_eyeAngles[index] -=
            DegreesToRadians(m_devilDoomParam->m_params.eyeOpenSpeed * m_step);
        if (m_devilDoomParam->m_eyeAngles[index] < 0.0f) {
            m_devilDoomParam->m_eyeAngles[index] = 0.0f;
            open = true;
        }
    } else {
        m_devilDoomParam->m_eyeAngles[index] +=
            DegreesToRadians(m_devilDoomParam->m_params.eyeOpenSpeed * m_step);
        if (m_devilDoomParam->m_eyeAngles[index] > g_pi) {
            m_devilDoomParam->m_eyeAngles[index] = g_pi;
        }
    }
    matrix.RotateX(m_devilDoomParam->m_eyeAngles[index]);
    if (open) {
        Matrix34 target(matrix);
        TurnMatrixTowards(&target, &m_devilDoomParam->m_targetPosition, g_pi / 3.0f);
        matrix = SlerpMatrix(&matrix, &target, m_blend);
    }
    Matrix34ToMotionMatrix(param.matrix, &matrix);
    if (m_devilDoomParam->m_eyeOpen[index]) {
        m_effectMatrix = matrix;
    }

    SharedList<Target>::Iterator target;
    target = m_devilDoomParam->m_bossTarget->m_targets.Begin();
    for (int i = 0; target != m_devilDoomParam->m_bossTarget->m_targets.End(); target++, i++) {
        if (i == index) {
            (*target)->SetDirection(
                Vector3(matrix.values[0][2], matrix.values[1][2], matrix.values[2][2]));
            (*target)->SetFacingLimit(0.0f);
        }
    }
}

DevilDoomCtrlUnit_AdjustNeck::DevilDoomCtrlUnit_AdjustNeck(DevilDoomVarParam *param)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_callback = GetMotionCallback();
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x3FE, DispatchMotionCallback, &m_callback);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x3F4, DispatchMotionCallback, &m_callback);
    m_blend = 0.0f;
}

DevilDoomCtrlUnit_AdjustNeck::~DevilDoomCtrlUnit_AdjustNeck() {
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x3FE, 0, 0);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x3F4, 0, 0);
}

/* Blends the neck towards the target while m_neckTrackEnabled is set and back otherwise. */
bool DevilDoomCtrlUnit_AdjustNeck::Update(float arg) {
    if (m_devilDoomParam->m_neckTrackEnabled) {
        m_blend += m_devilDoomParam->m_params.neckTrackBlendRate * arg;
        if (m_blend > 1.0f) {
            m_blend = 1.0f;
        }
    } else {
        m_blend -= m_devilDoomParam->m_params.neckTrackBlendRate * arg;
        if (m_blend < 0.0f) {
            m_blend = 0.0f;
        }
    }
    return false;
}

/* Turns neck nodes 0x3FE and 0x3F4 towards m_targetPosition of the boss parameters, at most 30
 * degrees, by m_blend, when the matching m_eyeOpen flag is set (behaviour inferred). */
void DevilDoomCtrlUnit_AdjustNeck::OnMotionCallback(_stMtnCallbackParam &param) {
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, param.matrix);
    int index = 0;
    switch (param.nodeId) {
    case 0x3FE:
        index = 0;
        break;
    case 0x3F4:
        index = 1;
        break;
    }
    if (m_devilDoomParam->m_eyeOpen[index]) {
        Matrix34 target(matrix);
        TurnMatrixTowards(&target, &m_devilDoomParam->m_targetPosition, g_pi / 6.0f);
        matrix = SlerpMatrix(&matrix, &target, m_blend);
    }
    Matrix34ToMotionMatrix(param.matrix, &matrix);
}

DevilDoomCtrlUnit_CheckInterrupt::DevilDoomCtrlUnit_CheckInterrupt(DevilDoomVarParam *param)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
}

DevilDoomCtrlUnit_CheckInterrupt::~DevilDoomCtrlUnit_CheckInterrupt() {}

/* Requests MODE_CHAOS_CONTROL when m_targetDistance leaves
 * chaosControlMinDistance..chaosControlMaxDistance, unless the check is off, time is slowed, or
 * MODE_CHAOS_CONTROL is already running (behaviour inferred). */
bool DevilDoomCtrlUnit_CheckInterrupt::Update(float arg) {
    if (!m_devilDoomParam->m_battleActive) {
        return false;
    }
    if (g_gameState.currentStage.IsTimeSlowed()) {
        return false;
    }
    if (m_devilDoomParam->m_mode == DevilDoomModeCtrlUnit::MODE_CHAOS_CONTROL) {
        return false;
    }
    if (m_devilDoomParam->m_targetDistance < m_devilDoomParam->m_params.chaosControlMinDistance) {
        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_CHAOS_CONTROL;
        return false;
    }
    if (m_devilDoomParam->m_targetDistance > m_devilDoomParam->m_params.chaosControlMaxDistance) {
        m_devilDoomParam->m_nextMode = DevilDoomModeCtrlUnit::MODE_CHAOS_CONTROL;
        return false;
    }
    return false;
}

DevilDoomCtrlUnit_FireBreath::DevilDoomCtrlUnit_FireBreath(DevilDoomVarParam *param,
                                                           const Vector3 *position,
                                                           const Vector3 *direction)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_position = m_tipPosition = *position;
    m_direction = *direction;
    m_segmentCount = 0;
    m_retracting = 0;

    Vector3 up(0.0f, 1.0f, 0.0f);
    Vector3 forward = m_direction.Normalized();
    Vector3 right = Cross(up, forward);
    if (right.Length() < 0.0001) {
        up = Vector3(1.0f, 0.0f, 0.0f);
        right = Cross(up, forward).Normalized();
    } else {
        right.Normalize();
    }
    up = Cross(forward, right);
    m_matrix = g_identityMatrix;
    m_matrix.Translate(m_position);
    m_matrix.values[0][0] = right.x;
    m_matrix.values[1][0] = right.y;
    m_matrix.values[2][0] = right.z;
    m_matrix.values[0][1] = up.x;
    m_matrix.values[1][1] = up.y;
    m_matrix.values[2][1] = up.z;
    m_matrix.values[0][2] = forward.x;
    m_matrix.values[1][2] = forward.y;
    m_matrix.values[2][2] = forward.z;
    m_effectMatrix = m_matrix;
    m_effectMatrix.Translate(0.0f, 0.0f, 50.0f);

    m_tipEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
        DEVIL_DOOM_EFFECT_DEVILFIRE_A);
    boost::shared_ptr<EffectElement> effect = m_tipEffect.lock();
    if (effect) {
        effect->SetMatrixSource(&m_effectMatrix);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }
    m_baseEffect = Effect::PJS::EffectManagerPJS::Instance()->Create(
        boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
        DEVIL_DOOM_EFFECT_DEVILFIRE_C);
    effect = m_baseEffect.lock();
    if (effect) {
        effect->SetMatrixSource(&m_matrix);
        effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
    }

    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    m_colli = manager->CreateCapsule(m_position, 0.0f, 20.0f, g_zeroRotation, ROTATE_ORDER_XYZ, 0,
                                     CULLING_GROUP_BOSS, 0, g_noOwner, g_zeroVector, g_zeroRotation,
                                     ROTATE_ORDER_XYZ);
    if (m_colli) {
        m_colli->SetWantsHitInfo(true);
        boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_colli));
        boost::shared_ptr<CharaColliAttack> attack(attackWeak.lock());
        if (attack) {
            attack->m_damage = 1.0f;
            attack->m_strength = ATTACK_LEVEL_4;
            attack->m_kindFlags = ATTACK_KIND_BULLET;
            attack->m_attackEnabled = true;
            attack->m_hitBeforeCallback = GetHitBeforeCallback();
            attack->m_damageEnabled = false;
        }
    }
}

DevilDoomCtrlUnit_FireBreath::~DevilDoomCtrlUnit_FireBreath() {
    boost::shared_ptr<EffectElement> effect = m_tipEffect.lock();
    if (effect) {
        effect->RequestStop();
    }
    effect = m_baseEffect.lock();
    if (effect) {
        effect->RequestStop();
    }
    for (int i = 0; i < 16; i++) {
        effect = m_segmentEffects[i].lock();
        if (effect) {
            effect->RequestStop();
        }
    }
    if (m_colli) {
        m_colli.reset();
    }
}

/* Advances the breath: moves its tip (or, once m_targetPosition is behind the breath origin, its
 * tail), keeps up to 16 fire effects along it, 50 units apart, and fits the hit box to it. Returns
 * true when the tail has passed the tip (behaviour inferred). */
bool DevilDoomCtrlUnit_FireBreath::Update(float arg) {
    if (m_retracting) {
        m_position += arg * m_direction;
    } else {
        m_tipPosition += arg * m_direction;
    }
    Vector3 span = m_tipPosition - m_position;
    if (Dot(span, m_direction) < 0.0f) {
        return true;
    }

    float length = span.Length();
    if (length > 800.0f) {
        length = 800.0f;
        m_position = m_tipPosition - span.Normalized() * 800.0f;
    }
    int count = static_cast<int>(length / 50.0f) + 1;
    if (count > 16) {
        count = 16;
    }

    boost::shared_ptr<EffectElement> effect;
    while (m_segmentCount < count) {
        m_segmentEffects[m_segmentCount] = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
            DEVIL_DOOM_EFFECT_DEVILFIRE_B);
        effect = m_segmentEffects[m_segmentCount].lock();
        if (effect) {
            effect->SetMatrixSource(&m_segmentMatrices[m_segmentCount]);
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
        effect =
            Effect::PJS::EffectManagerPJS::Instance()
                ->Create(boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
                         DEVIL_DOOM_EFFECT_DEVILFIRE_D)
                .lock();
        if (effect) {
            Matrix34 matrix(m_effectMatrix);
            SetTranslation(&matrix, m_tipPosition);
            effect->SetBaseMatrix(matrix);
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
        m_segmentCount++;
    }
    while (m_segmentCount > count) {
        m_segmentCount--;
        effect = m_segmentEffects[m_segmentCount].lock();
        if (effect) {
            effect->RequestStop();
        }
    }

    SetTranslation(&m_matrix, m_position);
    m_effectMatrix = m_matrix;
    m_effectMatrix.Translate(0.0f, 0.0f, length - 50.0f);
    float nearest = -1.0f;
    for (int i = 0; i < m_segmentCount; i++) {
        if (i == 0) {
            m_segmentMatrices[i] = m_effectMatrix;
            m_segmentMatrices[i].Translate(0.0f, 0.0f, 50.0f);
        } else {
            m_segmentMatrices[i] = m_segmentMatrices[i - 1];
            m_segmentMatrices[i].Translate(0.0f, 0.0f, -25.0f);
        }
        if (i == m_segmentCount - 1) {
            float rest = length - 50.0f * i;
            m_segmentMatrices[i].Translate(0.0f, 0.0f, 0.5f * -rest);
            m_segmentMatrices[i].Scale(1.0f, 1.0f, rest / 50.0f);
        } else {
            m_segmentMatrices[i].Translate(0.0f, 0.0f, -25.0f);
        }
        Vector3 point;
        point.x = m_segmentMatrices[i].values[0][3];
        point.y = m_segmentMatrices[i].values[1][3];
        point.z = m_segmentMatrices[i].values[2][3];
        float distance = (m_devilDoomParam->m_playerPosition - point).Length();
        if (nearest < 0.0f || nearest > distance) {
            nearest = distance;
            m_soundPosition = point;
        }
    }
    AudioManager::Instance()->Play(SE_ZH062_FIRE, &m_soundPosition, this,
                                   SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);

    if (m_matrix.Inverse().TransformPoint(m_devilDoomParam->m_targetPosition).z < 0.0f) {
        m_retracting = 1;
    }
    Vector3 center = (m_tipPosition + m_position) * 0.5f;
    /* The original does not test the collision object here; the constructor must have created
     * it. */
    m_colli->SetPosition(center);
    Angle3 angles;
    GetRotXYZ(&angles, &m_matrix);
    m_colli->SetRotation(angles);
    m_colli->SetSize(18.0f, 0.0f, 0.5f * length, -2);
    return false;
}

/* Sets the hit's direction from the boss and takes the damage from the attack object (behaviour
 * from the body). */
void DevilDoomCtrlUnit_FireBreath::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.m_attacker;
    boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
    param.m_direction = param.m_point - m_devilDoomParam->m_charInfo->m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.m_damage = attackWeak.lock()->m_damage;
}

DevilDoomCtrlUnit_WingControl::DevilDoomCtrlUnit_WingControl(DevilDoomVarParam *param)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;

    m_motions[0] = stMtnCreatePlayWork(
        ResourceManager::Instance()->GetBoneId(RESOURCE_BOSS, DevilDoomFile::DEVILDOOMWINGR_BON),
        2);
    m_motions[1] = stMtnCreatePlayWork(
        ResourceManager::Instance()->GetBoneId(RESOURCE_BOSS, DevilDoomFile::DEVILDOOMWINGL_BON),
        2);
    Vector3 position;
    Vector3 rotation;
    rotation.x = rotation.y = rotation.z = position.x = position.y = position.z = 0.0f;
    for (int i = 0; i < 2; i++) {
        stMtnSetPositionAndRotation(m_motions[i], &position, &rotation, 0);
    }
    stMtnRequestSingleMotion(m_motions[0], m_devilDoomParam->m_motionIdBase +
                                               DevilDoomMotion::DEVILDOOMWINGR_WINGGUARD);
    stMtnRequestFrameSpeed(m_motions[0], 0, 0.0f);
    stMtnPrepareBlendWithTarget(m_motions[0], ST_MTN_BLEND_TYPE_PARA, -1, -1);
    stMtnRequestSingleMotion(m_motions[0], m_devilDoomParam->m_motionIdBase +
                                               DevilDoomMotion::DEVILDOOMWINGR_WINGFLY);
    stMtnRequestSingleMotion(m_motions[1], m_devilDoomParam->m_motionIdBase +
                                               DevilDoomMotion::DEVILDOOMWINGL_WINGGUARD);
    stMtnRequestFrameSpeed(m_motions[1], 0, 0.0f);
    stMtnPrepareBlendWithTarget(m_motions[1], ST_MTN_BLEND_TYPE_PARA, -1, -1);
    stMtnRequestSingleMotion(m_motions[1], m_devilDoomParam->m_motionIdBase +
                                               DevilDoomMotion::DEVILDOOMWINGL_WINGFLY);

    m_callback = GetMotionCallback();
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x406, DispatchMotionCallback, &m_callback);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x407, DispatchMotionCallback, &m_callback);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x408, DispatchMotionCallback, &m_callback);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x409, DispatchMotionCallback, &m_callback);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x410, DispatchMotionCallback, &m_callback);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x411, DispatchMotionCallback, &m_callback);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x412, DispatchMotionCallback, &m_callback);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x413, DispatchMotionCallback, &m_callback);
    m_anchor = stMtnGetNodeTransform(m_devilDoomParam->m_motion, 1001);

    m_devilDoomParam->m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&DevilDoomCtrlUnit_WingControl::OnCommand, this, _1));

    CharaColliManager *manager = CharaColliManagerSingleton::Instance();
    m_colli = manager->CreateSphere(
        m_devilDoomParam->m_charInfo->m_position + Vector3(0.0f, 35.0f, 0.0f),
        m_devilDoomParam->m_params.wingRadius, 0, CULLING_GROUP_BOSS, 0, g_noOwner, g_zeroVector);
    if (m_colli) {
        m_colli->SetWantsHitInfo(true);
        boost::weak_ptr<CharaColliAttack> attackWeak(manager->CreateAttack(m_colli));
        boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
        if (attack) {
            attack->m_attackEnabled = false;
            attack->m_defense = ATTACK_LEVEL_1;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = GetDamageCallback();
        }
    }

    for (int i = 0; i < 2; i++) {
        m_gauges[i] = boost::shared_ptr<GiHPGaugeEnemy>(new GiHPGaugeEnemy);
        m_gauges[i]->SetValue(1.0f);
        m_gauges[i]->SetScaleDistance(100.0f);
        m_gauges[i]->SetFarDistance(500.0f);
    }
    m_blendRatios[0] = m_blendRatios[1] = 1.0f;
    m_wingHealth[0] = m_wingHealth[1] = m_devilDoomParam->m_params.wingHealth;
    /* Update subtracts arg from m_openTimers[i] on every call before any AnnounceAttackCommand
     * stores a duration (and before the !m_wingsEnabled reset for a wing with health left).
     * Portable builds start both timers at zero. */
#ifndef SHADOW_MATCHING
    m_openTimers[0] = m_openTimers[1] = 0.0f;
#endif
}

DevilDoomCtrlUnit_WingControl::~DevilDoomCtrlUnit_WingControl() {
    boost::shared_ptr<EffectElement> effect;
    for (int i = 0; i < 2; i++) {
        if (m_motions[i]) {
            stMtnDestroyPlayWork(m_motions[i]);
            m_motions[i] = 0;
        }
        if (m_gauges[i]) {
            m_gauges[i].reset();
        }
        effect = m_effects[i].lock();
        if (effect) {
            effect->RequestStop();
        }
    }
    if (m_colli) {
        m_colli.reset();
    }
}

bool DevilDoomCtrlUnit_WingControl::Update(float arg) {
    float angle = CalcWingAngle();
    float frame = 0.1f * (angle - 10.0f);
    if (m_colli) {
        m_colli->SetPosition(m_devilDoomParam->m_charInfo->m_position + Vector3(0.0f, 35.0f, 0.0f));
    }

    for (int i = 0; i < 2; i++) {
        m_openTimers[i] -= arg;
        if (m_wingHealth[i] > 0.0f) {
            stMtnRequestCurrentFrame(m_motions[i], 1, frame);
            if (!m_devilDoomParam->m_wingsEnabled) {
                m_openTimers[i] = 0.0f;
            }
            if (m_openTimers[i] > 0.0f) {
                float ratio = m_blendRatios[i];
                m_blendRatios[i] = ratio - arg / m_devilDoomParam->m_params.wingOpenTime;
                if (m_blendRatios[i] < 0.1f) {
                    m_blendRatios[i] = 0.1f;
                    if (ratio >= 0.1f) {
                        AudioManager::Instance()->Play(SE_ZH065_DIFFENCE,
                                                       &m_devilDoomParam->m_charInfo->m_position, 0,
                                                       SE_OPTION_POSITION);
                    }
                }
            } else {
                m_blendRatios[i] += arg / m_devilDoomParam->m_params.wingCloseTime;
                if (m_blendRatios[i] > 1.0f) {
                    m_blendRatios[i] = 1.0f;
                }
            }
        } else {
            boost::shared_ptr<EffectElement> effect = m_effects[i].lock();
            if (m_devilDoomParam->m_fadeOut && effect) {
                effect->RequestStop();
            } else if (!m_devilDoomParam->m_fadeOut && !effect) {
                m_effects[i] = Effect::PJS::EffectManagerPJS::Instance()->Create(
                    boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
                    DEVIL_DOOM_EFFECT_WINGDAMAGE);
                effect = m_effects[i].lock();
                if (effect) {
                    effect->SetMatrixSource(&m_matrices[i]);
                    effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
                }
            }
        }

        if (m_devilDoomParam->m_battleActive) {
            if (m_openTimers[i] > 0.0f) {
                m_gauges[i]->SetEnabled(true);
            } else {
                m_gauges[i]->SetEnabled(false);
            }
        } else {
            m_gauges[i]->SetEnabled(false);
        }
        stMtnRequestFrameSpeed(m_motions[i], 0, g_gameState.frameTime.character.scale);
        stMtnRequestBlendSpeed(m_motions[i], 0, g_gameState.frameTime.character.scale);
        stMtnRequestBlendRatio(m_motions[i], 0, m_blendRatios[i]);
        stMtnUpdatePlayWork(m_motions[i]);
    }
    return false;
}

void DevilDoomCtrlUnit_WingControl::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_ANNOUNCE_ATTACK: {
        float lower = m_devilDoomParam->m_params.frontHalfAngle;
        float upper = 180.0f - lower;
        float angle = RadiansToDegrees(std::fabs(m_devilDoomParam->m_targetYawDelta));
        if (angle < lower || angle > upper) {
            break;
        }
        float duration =
            m_devilDoomParam->m_params.wingOpenTime + m_devilDoomParam->m_params.wingHoldTime;
        int side;
        if (m_devilDoomParam->m_motionMirrored) {
            if (m_devilDoomParam->m_targetYawDelta > 0.0f) {
                side = 0;
            } else {
                side = 1;
            }
        } else {
            if (m_devilDoomParam->m_targetYawDelta < 0.0f) {
                side = 0;
            } else {
                side = 1;
            }
        }
        m_openTimers[side] = duration;
        break;
    }
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

/* Composes the anchor node with the matching node of a wing motion for nodes 0x406-0x409 (first
 * wing) and 0x410-0x413 (second wing); nodes 0x407 and 0x411 also place the wing's HP gauge and
 * keep the wing's matrix (behaviour inferred). */
void DevilDoomCtrlUnit_WingControl::OnMotionCallback(_stMtnCallbackParam &param) {
    switch (param.nodeId) {
    case 0x407:
        MotionMatrixMultiply(param.matrix, &m_anchor->matrix,
                             &stMtnGetNodeTransform(m_motions[0], param.nodeId)->matrix);
        m_gauges[0]->SetPosition(Vector3(param.matrix->values[0][3], param.matrix->values[1][3],
                                         param.matrix->values[2][3]));
        MotionMatrixToMatrix34(&m_matrices[0], param.matrix);
        break;
    case 0x406:
    case 0x408:
    case 0x409:
        MotionMatrixMultiply(param.matrix, &m_anchor->matrix,
                             &stMtnGetNodeTransform(m_motions[0], param.nodeId)->matrix);
        break;
    case 0x411:
        MotionMatrixMultiply(param.matrix, &m_anchor->matrix,
                             &stMtnGetNodeTransform(m_motions[1], param.nodeId)->matrix);
        m_gauges[1]->SetPosition(Vector3(param.matrix->values[0][3], param.matrix->values[1][3],
                                         param.matrix->values[2][3]));
        MotionMatrixToMatrix34(&m_matrices[1], param.matrix);
        break;
    case 0x410:
    case 0x412:
    case 0x413:
        MotionMatrixMultiply(param.matrix, &m_anchor->matrix,
                             &stMtnGetNodeTransform(m_motions[1], param.nodeId)->matrix);
        break;
    }
}

/* A hit on the boss: works out which wing faces the hit and, while that wing has health and is
 * open to damage, takes the damage from it, shows a hit effect along the attack's direction and
 * updates the wing's gauge. A wing that runs out of health closes and plays its event; other hits
 * are refused (behaviour inferred). */
void DevilDoomCtrlUnit_WingControl::OnDamage(AttackCallbackParam &param) {
    Vector3 direction = param.m_point - m_devilDoomParam->m_charInfo->m_position;
    float angle = std::atan2(-direction.x, -direction.z) - m_devilDoomParam->m_facingYaw;
    while (std::fabs(angle) > g_pi) {
        angle += angle > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
    }

    int side;
    if (m_devilDoomParam->m_motionMirrored) {
        if (angle > 0.0f) {
            side = 0;
        } else {
            side = 1;
        }
    } else {
        if (angle < 0.0f) {
            side = 0;
        } else {
            side = 1;
        }
    }

    float degrees = RadiansToDegrees(std::fabs(angle));
    if (degrees > m_devilDoomParam->m_params.frontHalfAngle &&
        degrees < 180.0f - m_devilDoomParam->m_params.frontHalfAngle && m_wingHealth[side] > 0.0f &&
        m_openTimers[side] > 0.0f) {
        param.m_result = ATTACK_RESULT_BLOCKED;

        Matrix34 matrix;
        Vector3 up(0.0f, 1.0f, 0.0f);
        Vector3 forward = -param.m_normal;
        Vector3 right = Cross(up, forward);
        right.Normalize();
        up = Cross(forward, right);
        matrix = g_identityMatrix;
        matrix.Translate(param.m_point);
        matrix.values[0][0] = right.x;
        matrix.values[1][0] = right.y;
        matrix.values[2][0] = right.z;
        matrix.values[0][1] = up.x;
        matrix.values[1][1] = up.y;
        matrix.values[2][1] = up.z;
        matrix.values[0][2] = forward.x;
        matrix.values[1][2] = forward.y;
        matrix.values[2][2] = forward.z;

        boost::weak_ptr<EffectElement> effectWeak =
            Effect::PJS::EffectManagerPJS::Instance()->Create(
                boost::shared_ptr<EffectLaunchInfo>(m_devilDoomParam->m_effectLaunchInfo),
                DEVIL_DOOM_EFFECT_DEVIL_BARRIER);
        boost::shared_ptr<EffectElement> effect = effectWeak.lock();
        if (effect) {
            effect->SetBaseMatrix(matrix);
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }

        m_wingHealth[side] -= param.m_damage;
        if (m_wingHealth[side] < 0.0f) {
            m_wingHealth[side] = 0.0f;
            stMtnPrepareBlendWithTarget(m_motions[side], ST_MTN_BLEND_TYPE_TRANS, -1, -1);
            stMtnRequestBlendFrame(m_motions[side], 0, 70.0f);
            if (side == 0) {
                stMtnRequestSingleMotion(m_motions[0],
                                         m_devilDoomParam->m_motionIdBase +
                                             DevilDoomMotion::DEVILDOOMWINGR_WINGDAMAGE);
                MessageManager::Instance()->EntryMessage(0x1A6, 0, 0, 0);
            } else {
                stMtnRequestSingleMotion(m_motions[1],
                                         m_devilDoomParam->m_motionIdBase +
                                             DevilDoomMotion::DEVILDOOMWINGL_WINGDAMAGE);
                MessageManager::Instance()->EntryMessage(0x1A7, 0, 0, 0);
            }
            MotionRange range;
            stMtnGetRange(m_motions[1 - side], 0, &range);
            stMtnRequestCurrentFrame(m_motions[side], 0, range.currentFrame);
            AudioManager::Instance()->Play(SE_ZH064_BDDAMAGE2, &param.m_point, 0,
                                           SE_OPTION_POSITION);
        } else {
            AudioManager::Instance()->Play(SE_ZH063_BDDAMAGE1, &param.m_point, 0,
                                           SE_OPTION_POSITION);
        }
        m_gauges[side]->SetWidth(32.0f);
        m_gauges[side]->SetValue(m_wingHealth[side] / m_devilDoomParam->m_params.wingHealth);
    } else {
        param.m_result = ATTACK_RESULT_IGNORED;
    }
}

/* Turns the boss's heading into the angle of the wings: intersects the circle of radius
 * m_params.wingRadius with the line through the boss's offset point and takes the intersection
 * nearer to the boss (the second one when both are equally far). The absolute value of that point's
 * angle is converted to degrees and m_params.wingAngleOffset is added; the result is mirrored when
 * m_eyeMirrored is set (behaviour inferred from the arithmetic). */
float DevilDoomCtrlUnit_WingControl::CalcWingAngle() {
    float heading = m_devilDoomParam->m_targetYawDelta;
    if ((m_devilDoomParam->m_motionMirrored && !m_devilDoomParam->m_eyeMirrored) ||
        (!m_devilDoomParam->m_motionMirrored && m_devilDoomParam->m_eyeMirrored)) {
        heading -= g_pi;
    }
    /* Matching workaround: dz is declared before the values it is computed from. The original
     * gives dz the first saved float register (f31) and offset, radius, x and z the next ones;
     * declaring dz where it is computed reverses that order. Revisit if another source shape
     * gives the same allocation. */
    float dz;
    float offset = 0.01f * m_devilDoomParam->m_params.wingPivotOffset;
    float radius = 0.01f * m_devilDoomParam->m_params.wingRadius;
    float x = 0.01f * m_devilDoomParam->m_targetDistance * std::sin(heading);
    float z = 0.01f * m_devilDoomParam->m_targetDistance * std::cos(heading);
    dz = offset - z;

    Vector3 intersections[2];
    if (std::fabs(dz) < 0.01f) {
        intersections[0].x = std::sqrt(radius * radius - offset * offset);
        intersections[0].y = 0.0f;
        intersections[0].z = offset;
        intersections[1] = intersections[0];
        intersections[1].x = -intersections[1].x;
    } else {
        float qa = 1.0f + (x * x) / (dz * dz);
        float qb = (x * (-offset * x)) / (dz * dz);
        float qc = (x * (x * (offset * offset))) / (dz * dz) - radius * radius;

        intersections[0].z = (-qb + std::sqrt(qb * qb - qa * qc)) / qa;
        intersections[0].y = 0.0f;
        intersections[0].x = (-x * intersections[0].z + offset * x) / dz;
        intersections[1].z = (-qb - std::sqrt(qb * qb - qa * qc)) / qa;
        intersections[1].y = 0.0f;
        intersections[1].x = (-x * intersections[1].z + offset * x) / dz;
    }

    Vector3 position(x, 0.0f, z);
    float firstDistance = (intersections[0] - position).Length();
    float secondDistance = (intersections[1] - position).Length();
    float angle;
    if (firstDistance < secondDistance) {
        angle = std::atan2(intersections[0].x, intersections[0].z);
    } else {
        angle = std::atan2(intersections[1].x, intersections[1].z);
    }
    angle = RadiansToDegrees(std::fabs(angle));
    angle += m_devilDoomParam->m_params.wingAngleOffset;
    if (m_devilDoomParam->m_eyeMirrored) {
        angle = 180.0f - angle;
    }
    return angle;
}

DevilDoomCtrlUnit_BallControl::DevilDoomCtrlUnit_BallControl(DevilDoomVarParam *param)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;

    m_motion = stMtnCreatePlayWork(
        ResourceManager::Instance()->GetBoneId(RESOURCE_BOSS, DevilDoomFile::DEVILDOOMBALL_BON), 1);
    Vector3 position;
    Vector3 rotation;
    rotation.x = rotation.y = rotation.z = position.x = position.y = position.z = 0.0f;
    stMtnSetPositionAndRotation(m_motion, &position, &rotation, 0);
    stMtnRequestSingleMotion(m_motion, m_devilDoomParam->m_motionIdBase +
                                           DevilDoomMotion::DEVILDOOMBALL_BALLFLY);

    m_callback = GetMotionCallback();
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x42E, DispatchMotionCallback, &m_callback);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x42F, DispatchMotionCallback, &m_callback);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x430, DispatchMotionCallback, &m_callback);
    stMtnSetNodeCallback(m_devilDoomParam->m_motion, 0x431, DispatchMotionCallback, &m_callback);
    m_anchor = stMtnGetNodeTransform(m_devilDoomParam->m_motion, 1000);
}

DevilDoomCtrlUnit_BallControl::~DevilDoomCtrlUnit_BallControl() {
    if (m_motion) {
        stMtnDestroyPlayWork(m_motion);
        m_motion = 0;
    }
}

bool DevilDoomCtrlUnit_BallControl::Update(float arg) {
    stMtnRequestFrameSpeed(m_motion, 0, g_gameState.frameTime.character.scale);
    stMtnUpdatePlayWork(m_motion);
    return false;
}

/* Composes the anchor node with the matching node of this unit's motion for nodes 0x42E-0x431 of
 * the boss motion (behaviour inferred). */
void DevilDoomCtrlUnit_BallControl::OnMotionCallback(_stMtnCallbackParam &param) {
    MotionMatrixMultiply(param.matrix, &m_anchor->matrix,
                         &stMtnGetNodeTransform(m_motion, param.nodeId)->matrix);
}

DevilDoomCtrlUnit_Cloud::DevilDoomCtrlUnit_Cloud(DevilDoomVarParam *param)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_POST_MODE;

    for (int i = 0; i < 3; i++) {
        m_clumps[i] = 0;
        m_motions[i] = 0;
        m_motionBindings[i] = 0;

        RpClump *source = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
            RESOURCE_BOSS, DevilDoomFile::CT0710CLOUDHIGH_DFF + i));
        if (!source) {
            continue;
        }
        m_clumps[i] = RpClumpClone(source);
        RpWorld *world =
            LandManager::Instance()->GetWorld(GetWorldIndex(GetClumpWorldParm(m_clumps[i])));
        SetClumpWorld(world, m_clumps[i]);

        m_motions[i] =
            stMtnCreatePlayWork(ResourceManager::Instance()->GetBoneId(
                                    RESOURCE_BOSS, DevilDoomFile::CT0710CLOUDHIGH_BON + i),
                                1);
        if (m_motions[i]) {
            m_motionBindings[i] = new MotionBinding(m_clumps[i], m_motions[i]);
            stMtnRequestSingleMotion(m_motions[i], 30 + i + m_devilDoomParam->m_motionIdBase);
        }
    }
}

DevilDoomCtrlUnit_Cloud::~DevilDoomCtrlUnit_Cloud() {
    for (int i = 0; i < 3; i++) {
        if (m_motionBindings[i]) {
            delete m_motionBindings[i];
            m_motionBindings[i] = 0;
        }
        if (m_motions[i]) {
            stMtnDestroyPlayWork(m_motions[i]);
            m_motions[i] = 0;
        }
        if (m_clumps[i]) {
            RpWorld *world = RpClumpGetWorld(m_clumps[i]);
            if (world) {
                RpWorldRemoveClump(world, m_clumps[i]);
            }
            RpClumpDestroy(m_clumps[i]);
            m_clumps[i] = 0;
        }
    }
}

/* Plays the three cloud motions (behaviour inferred). */
bool DevilDoomCtrlUnit_Cloud::Update(float arg) {
    for (int i = 0; i < 3; i++) {
        if (m_motions[i]) {
            stMtnRequestFrameSpeed(m_motions[i], 0, g_gameState.frameTime.character.scale);
            stMtnUpdatePlayWork(m_motions[i]);
            if (m_motionBindings[i]) {
                m_motionBindings[i]->Update();
            }
        }
    }
    return false;
}

/* Keeps the payload of MOTION_EVENT_ATTRIBUTE for the mode units. */
void DevilDoomCtrlUnit_CheckMotionAttribute::OnMotionEvent(u16 id, void *payload) {
    switch (id) {
    case MOTION_EVENT_SOUND_FRAME:
        break;
    case MOTION_EVENT_ATTRIBUTE:
        m_devilDoomParam->m_motionAttribute = static_cast<const EnemyMotionAttribute *>(payload);
        break;
    }
}

DevilDoomCtrlUnit_AdjustTarget::DevilDoomCtrlUnit_AdjustTarget(DevilDoomVarParam *param)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_AFTER_CTRL;
}

DevilDoomCtrlUnit_AdjustTarget::~DevilDoomCtrlUnit_AdjustTarget() {}

/* Enables the boss's first two attack colliders and targets that m_eyeOpen marks and disables the
 * others; does nothing while m_damageDisabled is set (behaviour inferred). */
bool DevilDoomCtrlUnit_AdjustTarget::Update(float arg) {
    if (m_devilDoomParam->m_damageDisabled) {
        return false;
    }

    SharedList<CharaColliBase>::Iterator colli;
    int index = 0;
    for (colli = m_devilDoomParam->m_charaColli->m_collis.Begin();
         colli != m_devilDoomParam->m_charaColli->m_collis.End() && index < 2; colli++, index++) {
        if (*colli) {
            boost::weak_ptr<CharaColliAttack> attackWeak =
                CharaColliManagerSingleton::Instance()->GetAttack(*colli);
            boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
            if (attack) {
                if (m_devilDoomParam->m_eyeOpen[index]) {
                    attack->m_damageEnabled = true;
                } else {
                    attack->m_damageEnabled = false;
                }
            }
        }
    }

    SharedList<Target>::Iterator target;
    index = 0;
    for (target = m_devilDoomParam->m_bossTarget->m_targets.Begin();
         target != m_devilDoomParam->m_bossTarget->m_targets.End() && index < 2;
         target++, index++) {
        if (*target) {
            if (m_devilDoomParam->m_eyeOpen[index]) {
                (*target)->SetFlags(Target::Status::Enabled);
            } else {
                (*target)->ClearFlags(Target::Status::Enabled);
            }
        }
    }
    return false;
}

DevilDoomCtrlUnit_DoomsEye::DevilDoomCtrlUnit_DoomsEye(DevilDoomVarParam *param, u16 motionId)
    : BossCtrlUnit(param), DevilDoomCtrlUnit(param) {
    m_phase = PHASE_AFTER_CTRL;

    RpClump *source = static_cast<RpClump *>(
        ResourceManager::Instance()->GetData(RESOURCE_BOSS, DevilDoomFile::DOOMSEYE0710_DFF));
    m_clump = 0;
    if (source) {
        m_clump = RpClumpClone(source);
    }
    m_motion = 0;
    if (m_clump) {
        m_motion = stMtnCreatePlayWork(
            ResourceManager::Instance()->GetBoneId(RESOURCE_BOSS, DevilDoomFile::DOOMSEYE_BON), 1);
    }
    m_motionBinding = 0;
    if (m_motion) {
        Vector3 position;
        Vector3 rotation;
        position.x = m_devilDoomParam->m_charInfo->m_position.x;
        position.y = m_devilDoomParam->m_charInfo->m_position.y;
        position.z = m_devilDoomParam->m_charInfo->m_position.z;
        rotation.x = m_devilDoomParam->m_charInfo->m_rotation.x;
        rotation.y = m_devilDoomParam->m_charInfo->m_rotation.y;
        rotation.z = m_devilDoomParam->m_charInfo->m_rotation.z;
        stMtnSetPositionAndRotation(m_motion, &position, &rotation, 0);
        m_motionBinding = new MotionBinding(m_clump, m_motion);
    }
    stMtnRequestSingleMotion(m_motion, motionId);
    if (m_devilDoomParam->m_eyeMirrored) {
        stMtnControlWorkFlag(m_motion, 0, ST_MTN_FLG_MIRROR, ST_MTN_FLAG_CTRL_SET);
    }
    MotionRange range;
    MotionGetRange(&range, motionId);
    m_startFrame = range.startFrame;
}

DevilDoomCtrlUnit_DoomsEye::~DevilDoomCtrlUnit_DoomsEye() {
    if (m_motionBinding) {
        delete m_motionBinding;
        m_motionBinding = 0;
    }
    if (m_motion) {
        stMtnDestroyPlayWork(m_motion);
        m_motion = 0;
    }
    if (m_clump) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
        RpClumpDestroy(m_clump);
        m_clump = 0;
    }
}

/* Waits until the boss motion reaches the start frame, then puts the eye into its stage world,
 * catches its motion up to the boss motion when it is past the start frame and plays
 * SE_ZH067_DSEYE_OUT. Then advances the motion; returns true when it has ended (behaviour
 * inferred). */
bool DevilDoomCtrlUnit_DoomsEye::Update(float arg) {
    if (!RpClumpGetWorld(m_clump)) {
        MotionRange range;
        stMtnGetRange(m_devilDoomParam->m_motion, 0, &range);
        if (range.currentFrame < m_startFrame) {
            return false;
        }
        RpWorld *world =
            LandManager::Instance()->GetWorld(GetWorldIndex(GetClumpWorldParm(m_clump)));
        SetClumpWorld(world, m_clump);
        if (range.currentFrame > m_startFrame) {
            stMtnRequestCurrentFrame(m_motion, 0, range.currentFrame);
        }
        AudioManager::Instance()->Play(
            SE_ZH067_DSEYE_OUT, &m_devilDoomParam->m_charInfo->m_position, 0, SE_OPTION_POSITION);
    }
    stMtnRequestFrameSpeed(m_motion, 0, g_gameState.frameTime.character.scale);
    stMtnRequestBlendSpeed(m_motion, 0, g_gameState.frameTime.character.scale);
    stMtnUpdatePlayWork(m_motion);
    if (m_motionBinding) {
        m_motionBinding->Update();
    }
    if (stMtnControlWorkFlag(m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ)) {
        return true;
    }
    return false;
}
