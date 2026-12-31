/* BlackBull0412ModeCtrlUnit (class name from RTTI): the mode control unit of the BLACK_BULL_0412
 * boss, and the units it creates for each mode, BlackBull0412ModeCtrlUnit_WAIT to _START (see
 * BlackBull0412ModeCtrlUnit.h). File name inferred from the classes. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Boss/BlackBull/BlackBull0412ModeCtrlUnit.h"
#include "Game/Boss/BlackBull/BlackBull0412CtrlUnit.h"
#include "Game/Boss/BlackBull/BlackBullCtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossEffectId.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Common/CharInfo.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Math/SharedConstants.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Gadget/Common/SetControl.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionRange.h"
#include "Game/Common/MessageManager.h"
#include "boost/shared_ptr.hpp"

using Effect::System::EffectElement;
using Effect::System::EffectLaunchInfo;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliManager;

BlackBull0412ModeCtrlUnit_START::~BlackBull0412ModeCtrlUnit_START() {
    m_blackBull0412Param->m_damageDisabled = 0;
    m_blackBull0412Param->m_neckTrackEnabled = 1;
    m_blackBull0412Param->m_moveStopped = 0;
    m_blackBull0412Param->m_turnStopped = 0;
    m_blackBull0412Param->m_battleActive = 1;
}

/* Vibrates the pad once when the variables' m_motionAttribute is set, and requests WAIT when the
 * motion ends, returning true then. */
bool BlackBull0412ModeCtrlUnit_START::Update(float arg) {
    if (m_blackBull0412Param->m_motionAttribute) {
        Vibration::Start(12, Vibration::PAD_ALL);
        m_blackBull0412Param->m_motionAttribute = 0;
    }
    if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        return true;
    }
    return false;
}

/* Moves the collision object of m_colliIndex to its point on the boss's model (the variables'
 * m_stageParams.chargeColliOffset0 for index 0, chargeColliOffset1 for index 1) in the frame of the
 * callback's matrix, then switches to the other one. */
void BlackBull0412ModeCtrlUnit_ATK_CHARGE::OnMotionCallback(_stMtnCallbackParam &param) {
    Matrix34 matrix;
    MotionMatrixToMatrix34(&matrix, param.matrix);
    if (m_colliIndex == 0) {
        matrix.Translate(m_blackBull0412Param->m_stageParams.chargeColliOffset0);
    } else {
        matrix.Translate(m_blackBull0412Param->m_stageParams.chargeColliOffset1);
    }
    Vector3 position(GetTranslation(&matrix));
    if (m_collis[m_colliIndex]) {
        m_collis[m_colliIndex]->SetPosition(position);
    }
    m_colliIndex = 1 - m_colliIndex;
}

/* Hit callback of the collision objects: stores the offset of the hit from the boss and the
 * attack's m_damage (set to 1.0f by Update) in the parameter, and plays SE_ZB065_HEADATTACK at the
 * player's position (m_playerPosition). */
void BlackBull0412ModeCtrlUnit_ATK_CHARGE::OnHitBefore(AttackCallbackParam &param) {
    boost::weak_ptr<CharaColliAttack> attackWeak = param.m_attacker;
    param.m_direction = param.m_point - m_blackBull0412Param->m_charInfo->m_position;
    /* Locked without a test, as in the original: the attack calls this while it exists. */
    param.m_damage = attackWeak.lock()->m_damage;
    AudioManager::Instance()->Play(SE_ZB065_HEADATTACK, &m_blackBull0412Param->m_playerPosition, 0,
                                   SE_OPTION_POSITION);
}

BlackBull0412ModeCtrlUnit_ATK_CHARGE::~BlackBull0412ModeCtrlUnit_ATK_CHARGE() {
    m_blackBull0412Param->m_targetLocked = 0;
    for (int i = 0; i < 2; i++) {
        if (m_collis[i]) {
            m_collis[i].reset();
        }
    }
    stMtnSetNodeCallback(m_blackBull0412Param->m_motion, 0x139D, 0, 0);
    stMtnSetNodeCallback(m_blackBull0412Param->m_motion, 0x139F, 0, 0);
}

bool BlackBull0412ModeCtrlUnit_ATK_CHARGE::Update(float arg) {
    switch (m_state) {
    case STATE_CHARGE: {
        MotionRange range;
        stMtnGetRange(m_blackBull0412Param->m_motion, 0, &range);
        float progress =
            (range.currentFrame - range.startFrame) / (range.endFrame - range.startFrame);
        if (m_blackBull0412Param->m_playerGrinding) {
            m_blackBull0412Param->m_targetPosition = m_blackBull0412Param->m_playerPosition;
        }
        Vector3 offset;
        offset = m_blackBull0412Param->m_targetPosition - m_start;
        float length = offset.Length();
        float travel = length - 95.0f;
        if (travel < 0.0f) {
            travel = 0.0f;
        }
        if (length < 0.0001) {
            offset = g_zeroVector;
        } else {
            offset *= travel / length;
        }
        m_blackBull0412Param->m_charInfo->m_position = progress * offset + m_start;
        if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                     m_blackBull0412Param->m_motionIdBase +
                                         BlackBull0412Motion::BKBOSS4C_ATTACKB);
            m_state = STATE_ATTACK;
            CharaColliManager *manager = CharaColliManagerSingleton::Instance();
            for (int i = 0; i < 2; i++) {
                m_collis[i] =
                    manager->CreateSphere(m_blackBull0412Param->m_charInfo->m_position,
                                          m_blackBull0412Param->m_stageParams.chargeColliRadius, 0,
                                          CULLING_GROUP_BOSS, 0, g_noOwner, g_zeroVector);
                if (m_collis[i]) {
                    m_collis[i]->SetWantsHitInfo(true);
                    boost::weak_ptr<CharaColliAttack> attackWeak(
                        manager->CreateAttack(m_collis[i]));
                    boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock();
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
            m_callback = GetMotionCallback();
            stMtnSetNodeCallback(m_blackBull0412Param->m_motion, 0x139D, DispatchMotionCallback,
                                 &m_callback);
            stMtnSetNodeCallback(m_blackBull0412Param->m_motion, 0x139F, DispatchMotionCallback,
                                 &m_callback);
        }
        break;
    }
    case STATE_ATTACK:
        if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                     m_blackBull0412Param->m_motionIdBase +
                                         BlackBull0412Motion::BKBOSS4C_ATTACKC);
            m_state = STATE_RECOVERY;
        }
        break;
    case STATE_RECOVERY:
        if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        }
        break;
    }
    return false;
}

BlackBull0412ModeCtrlUnit_ATK_CLOSERANGE::~BlackBull0412ModeCtrlUnit_ATK_CLOSERANGE() {
    m_blackBull0412Param->m_eyeTrackEnabled = 1;
    m_blackBull0412Param->m_neckTrackEnabled = 1;
}

/* When the variables' m_motionAttribute is set, fires a fireball (KIND_EXPLOSION) straight down
 * from the translation of model frame 5030 at the speed in m_params.fireBallSpeed. Requests WAIT
 * when the motion ends. */
bool BlackBull0412ModeCtrlUnit_ATK_CLOSERANGE::Update(float arg) {
    if (m_blackBull0412Param->m_motionAttribute) {
        Vector3 translation;
        MotionMatrixGetTranslation(
            &translation, &stMtnGetNodeTransform(m_blackBull0412Param->m_motion, 5030)->matrix);
        Vector3 position;
        MotionVectorToVector3(&position, &translation);
        Vector3 velocity(0.0f, -1.0f, 0.0f);
        velocity *= m_blackBull0412Param->m_params.fireBallSpeed;
        m_blackBull0412Param->AddCtrlUnit(
            new BlackBullCtrlUnit_FireBall(m_blackBull0412Param, &position, &velocity,
                                           BlackBullCtrlUnit_FireBall::KIND_EXPLOSION));
        m_blackBull0412Param->m_motionAttribute = 0;
    }
    if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
    }
    return false;
}

BlackBull0412ModeCtrlUnit_ATK_WAVERING::~BlackBull0412ModeCtrlUnit_ATK_WAVERING() {
    m_blackBull0412Param->m_eyeTrackEnabled = 1;
    m_blackBull0412Param->m_neckTrackEnabled = 1;
}

/* Moves the boss vertically at m_speed. When the variables' m_motionAttribute is set, sends a ring
 * of fire (BlackBullCtrlUnit_WaveRingFire) out from the translation of model frame 5030, sets the
 * speed that brings the boss down by m_stageParams.waveringDropStep over the restart blend
 * (m_params.waveringBlendFrames frames at 60 per second), and restarts the motion until
 * m_params.waveringShotCount rings are out. Requests WAIT when the motion ends. */
bool BlackBull0412ModeCtrlUnit_ATK_WAVERING::Update(float arg) {
    m_blackBull0412Param->m_charInfo->m_position.y += m_speed * arg;
    if (m_blackBull0412Param->m_motionAttribute) {
        Vector3 translation;
        MotionMatrixGetTranslation(
            &translation, &stMtnGetNodeTransform(m_blackBull0412Param->m_motion, 5030)->matrix);
        Vector3 position;
        MotionVectorToVector3(&position, &translation);
        m_blackBull0412Param->AddCtrlUnit(
            new BlackBullCtrlUnit_WaveRingFire(m_blackBull0412Param, &position, 0));
        m_shotCount++;
        m_blackBull0412Param->m_motionAttribute = 0;
        m_speed = -m_blackBull0412Param->m_stageParams.waveringDropStep /
                  (m_blackBull0412Param->m_params.waveringBlendFrames / 60.0f);
        if (m_shotCount < m_blackBull0412Param->m_params.waveringShotCount) {
            MotionRange range;
            stMtnGetRange(m_blackBull0412Param->m_motion, 0, &range);
            stMtnPrepareBlendWithTarget(m_blackBull0412Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                        -1);
            stMtnRequestBlendFrame(m_blackBull0412Param->m_motion, 0,
                                   m_blackBull0412Param->m_params.waveringBlendFrames);
            stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                     m_blackBull0412Param->m_motionIdBase +
                                         BlackBull0412Motion::BKBOSS2C_FIREB);
            stMtnRequestCurrentFrame(m_blackBull0412Param->m_motion, 0,
                                     range.currentFrame -
                                         m_blackBull0412Param->m_params.waveringBlendFrames);
            return false;
        }
    }
    if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
    }
    return false;
}

BlackBull0412ModeCtrlUnit_ATK_BREATH::~BlackBull0412ModeCtrlUnit_ATK_BREATH() {
    m_blackBull0412Param->m_moveStopped = 0;
    m_blackBull0412Param->m_turnStopped = 0;
}

/* When the variables' m_motionAttribute is set, fires a fireball (KIND_EXPLOSION) from the
 * translation of model frame 5030 along its z axis (the negated third column of its matrix), at the
 * speed in m_params.fireBallSpeed. Requests WAIT when the motion ends. */
bool BlackBull0412ModeCtrlUnit_ATK_BREATH::Update(float arg) {
    if (m_blackBull0412Param->m_motionAttribute) {
        MotionTransform *transform = stMtnGetNodeTransform(m_blackBull0412Param->m_motion, 5030);
        Vector3 translation;
        MotionMatrixGetTranslation(&translation, &transform->matrix);
        Vector3 position;
        MotionVectorToVector3(&position, &translation);
        Vector3 velocity(transform->matrix.values[0][2], transform->matrix.values[1][2],
                         transform->matrix.values[2][2]);
        velocity = -velocity;
        velocity.Normalize();
        velocity *= m_blackBull0412Param->m_params.fireBallSpeed;
        m_blackBull0412Param->AddCtrlUnit(
            new BlackBullCtrlUnit_FireBall(m_blackBull0412Param, &position, &velocity,
                                           BlackBullCtrlUnit_FireBall::KIND_EXPLOSION));
        m_blackBull0412Param->m_motionAttribute = 0;
    }
    if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
    }
    return false;
}

BlackBull0412ModeCtrlUnit_DEATH::~BlackBull0412ModeCtrlUnit_DEATH() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

/* When m_motionAttribute is set, creates the effect of the variables' launch info at the boss's
 * position on the ground. Once within 60 frames of the motion's end, requests StageAction::Goal,
 * just once. */
bool BlackBull0412ModeCtrlUnit_DEATH::Update(float arg) {
    if (m_blackBull0412Param->m_motionAttribute) {
        m_effect = Effect::PJS::EffectManagerPJS::Instance()->Create(
            boost::shared_ptr<EffectLaunchInfo>(m_blackBull0412Param->m_effectLaunchInfo),
            BLACK_BULL_EFFECT_DEAD);
        boost::shared_ptr<EffectElement> effect = m_effect.lock();
        if (effect) {
            Vector3 position(m_blackBull0412Param->m_charInfo->m_position);
            position.y = 0.0f;
            effect->SetBasePosition(position);
            effect->SetTimeScaleSource(&g_gameState.frameTime.character.scale);
        }
        m_blackBull0412Param->m_motionAttribute = 0;
    }
    if (m_goalRequested == 0) {
        MotionRange range;
        stMtnGetRange(m_blackBull0412Param->m_motion, 0, &range);
        if (range.currentFrame > range.endFrame - 60.0f) {
            StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
            m_goalRequested = 1;
        }
    }
    return false;
}

BlackBull0412ModeCtrlUnit_BELOW_HALF::~BlackBull0412ModeCtrlUnit_BELOW_HALF() {
    m_blackBull0412Param->m_damageDisabled = 0;
    m_blackBull0412Param->m_neckTrackEnabled = 1;
    m_blackBull0412Param->m_battleActive = 1;
    MessageManager::Instance()->Enable();
    MessageManager::Instance()->EntryMessage(178, 2, 0, 0);
    MessageManager::Instance()->Disable();
}

/* Blends from BKBOSS2C_DAMAGE into BKBOSS2C_FLY when the first ends, and requests WAIT when the
 * second ends. */
bool BlackBull0412ModeCtrlUnit_BELOW_HALF::Update(float arg) {
    u16 motionId = m_blackBull0412Param->m_motionIdBase + BlackBull0412Motion::BKBOSS2C_DAMAGE;
    u16 current = stMtnGetMotionId(m_blackBull0412Param->m_motion, 0);
    if (motionId == current) {
        if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) !=
            0) {
            stMtnPrepareBlendWithTarget(m_blackBull0412Param->m_motion, ST_MTN_BLEND_TYPE_TRANS, -1,
                                        -1);
            stMtnRequestBlendFrame(m_blackBull0412Param->m_motion, 0, 20.0f);
            stMtnRequestSingleMotion(m_blackBull0412Param->m_motion,
                                     m_blackBull0412Param->m_motionIdBase +
                                         BlackBull0412Motion::BKBOSS2C_FLY);
        }
    } else {
        motionId = m_blackBull0412Param->m_motionIdBase + BlackBull0412Motion::BKBOSS2C_FLY;
        current = stMtnGetMotionId(m_blackBull0412Param->m_motion, 0);
        if (motionId == current && stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 6,
                                                        ST_MTN_FLAG_CTRL_READ) != 0) {
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        }
    }
    return false;
}

/* Clears the variables' m_damageDisabled and plays voice 181 (at or below half health) or 180 when
 * the hit count reached the limit in m_params.maxComboHits and no dizzy unit runs. */
BlackBull0412ModeCtrlUnit_GET_ATK::~BlackBull0412ModeCtrlUnit_GET_ATK() {
    m_blackBull0412Param->m_damageDisabled = 0;
    if (!m_blackBull0412Param->m_dizzyActive &&
        m_blackBull0412Param->m_comboHits >= m_blackBull0412Param->m_params.maxComboHits) {
        if (m_blackBull0412Param->m_hp / m_blackBull0412Param->m_fullHp <= 0.5f) {
            MessageManager::Instance()->EntryMessage(181, 2, 0, 0);
        } else {
            MessageManager::Instance()->EntryMessage(180, 2, 0, 0);
        }
    }
}

/* While the variables' m_damageDisabled is set, counts the time and, once it passes
 * m_params.hitInvincibleTime with the hit count below m_params.maxComboHits, clears
 * m_damageDisabled (the voice condition of the destructor cannot hold then). When the motion ends,
 * requests GET_COMBO; near its end it slows the motion down. */
bool BlackBull0412ModeCtrlUnit_GET_ATK::Update(float arg) {
    if (m_blackBull0412Param->m_damageDisabled) {
        m_time += g_gameState.frameTime.playFrameTime;
        if (m_time > m_blackBull0412Param->m_params.hitInvincibleTime &&
            m_blackBull0412Param->m_comboHits < m_blackBull0412Param->m_params.maxComboHits) {
            m_blackBull0412Param->m_damageDisabled = 0;
            if (!m_blackBull0412Param->m_dizzyActive &&
                m_blackBull0412Param->m_comboHits >= m_blackBull0412Param->m_params.maxComboHits) {
                if (m_blackBull0412Param->m_hp / m_blackBull0412Param->m_fullHp <= 0.5f) {
                    MessageManager::Instance()->EntryMessage(181, 2, 0, 0);
                } else {
                    MessageManager::Instance()->EntryMessage(180, 2, 0, 0);
                }
            }
        }
    }
    if (stMtnControlWorkFlag(m_blackBull0412Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        stMtnAbortBlend(m_blackBull0412Param->m_motion, 0);
        m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_GET_COMBO;
    } else {
        MotionRange range;
        stMtnGetRange(m_blackBull0412Param->m_motion, 0, &range);
        if (range.currentFrame > range.endFrame - 4.0f) {
            stMtnRequestNodeBlendRatio(m_blackBull0412Param->m_motion, 0, 5010, 0.0f,
                                       (range.endFrame - range.currentFrame) / 4.0f);
        }
    }
    return false;
}

BlackBull0412ModeCtrlUnit_GET_COMBO::~BlackBull0412ModeCtrlUnit_GET_COMBO() {}

/* Requests ESCAPE (clearing the hit count) once the hit count reaches m_params.maxComboHits, and
 * WAIT (clearing it too) when m_playerOnGround or m_playerGrinding is set. */
bool BlackBull0412ModeCtrlUnit_GET_COMBO::Update(float arg) {
    if (m_blackBull0412Param->m_comboHits >= m_blackBull0412Param->m_params.maxComboHits) {
        m_blackBull0412Param->m_comboHits = 0;
        m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_ESCAPE;
        return false;
    }
    if (m_blackBull0412Param->m_playerOnGround || m_blackBull0412Param->m_playerGrinding) {
        m_blackBull0412Param->m_comboHits = 0;
        m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
    }
    return false;
}

BlackBull0412ModeCtrlUnit_ESCAPE::~BlackBull0412ModeCtrlUnit_ESCAPE() {
    m_blackBull0412Param->m_neckTrackEnabled = 1;
}

/* While m_moveStopped is set, accelerates the boss upward by m_stageParams.escapeAccel; once its
 * height reaches m_stageParams.escapeHeight, clears m_moveStopped, keeps the speed in m_velocity.y,
 * and sends the boss home (m_homePosition). After that, requests WAIT (with m_skipWaitDelay set)
 * once m_goalDistance is below m_params.arrivalDistance. */
bool BlackBull0412ModeCtrlUnit_ESCAPE::Update(float arg) {
    if (m_blackBull0412Param->m_moveStopped) {
        m_speed += m_blackBull0412Param->m_stageParams.escapeAccel * arg;
        m_blackBull0412Param->m_charInfo->m_position.y += m_speed * arg;
        if (m_blackBull0412Param->m_charInfo->m_position.y >=
            m_blackBull0412Param->m_stageParams.escapeHeight) {
            m_blackBull0412Param->m_moveStopped = 0;
            m_blackBull0412Param->m_velocity.y = m_speed;
            m_blackBull0412Param->m_goalPosition = m_blackBull0412Param->m_homePosition;
        }
    } else if (m_blackBull0412Param->m_goalDistance <
               m_blackBull0412Param->m_params.arrivalDistance) {
        m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_WAIT;
        m_blackBull0412Param->m_skipWaitDelay = 1;
    }
    return false;
}

BlackBull0412ModeCtrlUnit_EDIT::~BlackBull0412ModeCtrlUnit_EDIT() {}

bool BlackBull0412ModeCtrlUnit_EDIT::Update(float arg) {
    return false;
}

BlackBull0412ModeCtrlUnit_WAIT::~BlackBull0412ModeCtrlUnit_WAIT() {}

/* Counts m_waitTimer down to 0, then chooses the next attack: once m_playerGrinding is set,
 * ATK_CHARGE at or below half health and ATK_WAVERING otherwise; else, once m_playerOnGround is
 * set, ATK_CLOSERANGE when m_targetDistance is below m_params.closeRangeDistance and ATK_BREATH
 * otherwise. */
bool BlackBull0412ModeCtrlUnit_WAIT::Update(float arg) {
    m_waitTimer -= arg;
    if (m_waitTimer < 0.0f) {
        m_waitTimer = 0.0f;
    }
    if (m_waitTimer > 0.0f) {
        return false;
    }
    if (m_blackBull0412Param->m_playerGrinding) {
        if (m_blackBull0412Param->m_hp / m_blackBull0412Param->m_fullHp <= 0.5f) {
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_ATK_CHARGE;
        } else {
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_ATK_WAVERING;
        }
    } else if (m_blackBull0412Param->m_playerOnGround) {
        if (m_blackBull0412Param->m_targetDistance <
            m_blackBull0412Param->m_params.closeRangeDistance) {
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_ATK_CLOSERANGE;
        } else {
            m_blackBull0412Param->m_nextMode = BlackBullCtrlUnit::MODE_ATK_BREATH;
        }
    }
    return false;
}

/* Modes 1, 4 and 6 to 14 select a unit; any other value, including MODE_NONE, MODE_WAIT,
 * MODE_CHASE, MODE_DIZZY and MODE_MOVETEST, gives WAIT. */
BossCtrlUnit *BlackBull0412ModeCtrlUnit::CreateUnit(int mode) {
    switch (mode) {
    default:
        return new BlackBull0412ModeCtrlUnit_WAIT(m_blackBull0412Param);
    case MODE_EDIT:
        return new BlackBull0412ModeCtrlUnit_EDIT(m_blackBull0412Param);
    case MODE_ESCAPE:
        return new BlackBull0412ModeCtrlUnit_ESCAPE(m_blackBull0412Param);
    case MODE_GET_COMBO:
        return new BlackBull0412ModeCtrlUnit_GET_COMBO(m_blackBull0412Param);
    case MODE_GET_ATK:
        return new BlackBull0412ModeCtrlUnit_GET_ATK(m_blackBull0412Param);
    case MODE_BELOW_HALF:
        return new BlackBull0412ModeCtrlUnit_BELOW_HALF(m_blackBull0412Param);
    case MODE_DEATH:
        return new BlackBull0412ModeCtrlUnit_DEATH(m_blackBull0412Param);
    case MODE_ATK_BREATH:
        return new BlackBull0412ModeCtrlUnit_ATK_BREATH(m_blackBull0412Param);
    case MODE_ATK_WAVERING:
        return new BlackBull0412ModeCtrlUnit_ATK_WAVERING(m_blackBull0412Param);
    case MODE_ATK_CLOSERANGE:
        return new BlackBull0412ModeCtrlUnit_ATK_CLOSERANGE(m_blackBull0412Param);
    case MODE_ATK_CHARGE:
        return new BlackBull0412ModeCtrlUnit_ATK_CHARGE(m_blackBull0412Param);
    case MODE_START:
        return new BlackBull0412ModeCtrlUnit_START(m_blackBull0412Param);
    }
}

BlackBull0412ModeCtrlUnit::~BlackBull0412ModeCtrlUnit() {}

bool BlackBull0412ModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
