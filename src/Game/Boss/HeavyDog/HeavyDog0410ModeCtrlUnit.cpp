/* HeavyDog0410ModeCtrlUnit (class name from RTTI): the mode control unit of the HEAVY_DOG_0410
 * boss, and the units it creates for each mode, HeavyDog0410ModeCtrlUnit_WAIT to _MOVETEST (see
 * HeavyDog0410ModeCtrlUnit.h). File name inferred from the classes. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Boss/HeavyDog/HeavyDog0410ModeCtrlUnit.h"
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/BossMotionId.h"
#include "Game/Gadget/Common/DebugMissionClearCollision.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Boss/HeavyDog/HeavyDog0410CtrlUnit.h"
#include "Game/Boss/HeavyDog/HeavyDogVarParam.h"
#include "Game/Motion/MotionUtility.h"
#include "Game/Math/SharedConstants.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Math/Geometry.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Motion/MotionRange.h"
#include "Game/Common/MessageManager.h"
#include "boost/shared_ptr.hpp"
#include <cmath>

using Effect::System::EffectElement;

HeavyDog0410ModeCtrlUnit_MOVETEST::~HeavyDog0410ModeCtrlUnit_MOVETEST() {}

bool HeavyDog0410ModeCtrlUnit_MOVETEST::Update(float arg) {
    m_heavyDog0410Param->m_destination = m_heavyDog0410Param->m_targetPosition;
    m_heavyDog0410Param->m_destination.y = 0.0f;
    m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
    return false;
}

HeavyDog0410ModeCtrlUnit_ATK_MINE::~HeavyDog0410ModeCtrlUnit_ATK_MINE() {}

bool HeavyDog0410ModeCtrlUnit_ATK_MINE::Update(float arg) {
    m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
    return false;
}

HeavyDog0410ModeCtrlUnit_ATK_BARRIER::~HeavyDog0410ModeCtrlUnit_ATK_BARRIER() {
    m_heavyDog0410Param->m_energy = 0.0f;
}

bool HeavyDog0410ModeCtrlUnit_ATK_BARRIER::Update(float arg) {
    m_heavyDog0410Param->m_destination = m_heavyDog0410Param->m_charInfo->m_position;
    m_timer += arg;

    switch (m_state) {
    case STATE_WAIT:
        if (m_timer > 1.5f && m_heavyDog0410Param->m_velocity.Length() <
                                  m_heavyDog0410Param->m_params.moveSpeedThreshold) {
            Vector3 position(m_heavyDog0410Param->m_charInfo->m_position);
            if (m_heavyDog0410Param->m_playerPosition.y > 40.0f) {
                position.y = 0.5f * m_heavyDog0410Param->m_params.barrierHeight + 40.0f;
            } else {
                position.y = 0.5f * m_heavyDog0410Param->m_params.barrierHeight;
            }
            m_heavyDog0410Param->AddCtrlUnit(
                new HeavyDogCtrlUnit_Barrier(m_heavyDog0410Param, &position, true));
            m_heavyDog0410Param->m_energy = -1.0f;
            m_state = STATE_ACTIVE;
            m_timer = 0.0f;
        }
        break;
    case STATE_ACTIVE:
        m_heavyDog0410Param->m_travelDistance = 0.0f;
        if (m_timer > m_heavyDog0410Param->m_params.barrierDuration) {
            MessageManager::Instance()->EntryMessage(227, 0, 0, 0);
            m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
        }
        break;
    }
    return false;
}

HeavyDog0410ModeCtrlUnit_ATK_ROCKET::~HeavyDog0410ModeCtrlUnit_ATK_ROCKET() {}

bool HeavyDog0410ModeCtrlUnit_ATK_ROCKET::Update(float arg) {
    m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
    return false;
}

HeavyDog0410ModeCtrlUnit_DESTROY::~HeavyDog0410ModeCtrlUnit_DESTROY() {
    boost::shared_ptr<EffectElement> effect = m_effect.lock();
    if (effect) {
        effect->RequestStop();
        effect.reset();
    }
}

bool HeavyDog0410ModeCtrlUnit_DESTROY::Update(float arg) {
    if (m_goalRequested == 0) {
        MotionRange range;
        stMtnGetRange(m_heavyDog0410Param->m_motion, 0, &range);
        if (range.currentFrame > range.endFrame - 60.0f) {
            StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
            m_goalRequested = 1;
        }
    }
    return false;
}

HeavyDog0410ModeCtrlUnit_BELOW_HALF::~HeavyDog0410ModeCtrlUnit_BELOW_HALF() {
    stMtnRequestSingleMotion(m_heavyDog0410Param->m_motion,
                             m_heavyDog0410Param->m_motionIdBase +
                                 HeavyDog0410Motion::BOSSHEAVYDOG0410);
    m_heavyDog0410Param->m_damageDisabled = 0;
    m_heavyDog0410Param->m_battleActive = 1;
    m_heavyDog0410Param->m_maxEnergy *= 0.5f;
    m_heavyDog0410Param->m_energy = m_heavyDog0410Param->m_maxEnergy;
}

bool HeavyDog0410ModeCtrlUnit_BELOW_HALF::Update(float arg) {
    if (stMtnControlWorkFlag(m_heavyDog0410Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
    }
    return false;
}

HeavyDog0410ModeCtrlUnit_START::~HeavyDog0410ModeCtrlUnit_START() {
    stMtnRequestSingleMotion(m_heavyDog0410Param->m_motion,
                             m_heavyDog0410Param->m_motionIdBase +
                                 HeavyDog0410Motion::BOSSHEAVYDOG0410);
    m_heavyDog0410Param->m_damageDisabled = 0;
    m_heavyDog0410Param->m_battleActive = 1;
}

bool HeavyDog0410ModeCtrlUnit_START::Update(float arg) {
    if (stMtnControlWorkFlag(m_heavyDog0410Param->m_motion, 0, 3, ST_MTN_FLAG_CTRL_READ) != 0) {
        m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
    }
    return false;
}

HeavyDog0410ModeCtrlUnit_GET_ATK::~HeavyDog0410ModeCtrlUnit_GET_ATK() {
    m_heavyDog0410Param->m_damageDisabled = 0;
}

bool HeavyDog0410ModeCtrlUnit_GET_ATK::Update(float arg) {
    if (m_heavyDog0410Param->m_damageDisabled != 0) {
        m_timer += g_gameState.frameTime.play.time;
        if (m_timer > m_heavyDog0410Param->m_params.hitInvincibleTime) {
            m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
        }
    }
    return false;
}

HeavyDog0410ModeCtrlUnit_ESCAPE::~HeavyDog0410ModeCtrlUnit_ESCAPE() {}

bool HeavyDog0410ModeCtrlUnit_ESCAPE::Update(float arg) {
    Vector3 corners[4] = {
        Vector3(300.0f, 0.0f, 300.0f),
        Vector3(300.0f, 0.0f, -300.0f),
        Vector3(-300.0f, 0.0f, -300.0f),
        Vector3(-300.0f, 0.0f, 300.0f),
    };
    Vector3 target;
    Vector3 offset;
    Vector3 cornerOffset;
    int chosen = -1;
    int nearest = -1;
    float bestDot;
    float nearestDistance = 10000.0f;
    int i;

    for (i = 0; i < 4; i++) {
        offset = corners[i] - m_heavyDog0410Param->m_playerPosition;
        offset.y = 0.0f;
        float distance = offset.Length();
        if (distance < nearestDistance) {
            nearest = i;
            nearestDistance = distance;
        }
    }

    bestDot = -1.0f;
    for (i = 0; i < 4; i++) {
        if (i != nearest) {
            offset =
                m_heavyDog0410Param->m_charInfo->m_position - m_heavyDog0410Param->m_playerPosition;
            offset.y = 0.0f;
            offset.Normalize();
            cornerOffset = corners[i] - m_heavyDog0410Param->m_playerPosition;
            cornerOffset.y = 0.0f;
            cornerOffset.Normalize();
            float dot = Dot(offset, cornerOffset);
            if (dot > bestDot) {
                chosen = i;
                bestDot = dot;
            }
        }
    }

    if (chosen != -1) {
        target = corners[chosen];
        offset = target - m_heavyDog0410Param->m_charInfo->m_position;
        offset.y = 0.0f;
        float angle = std::atan2(-offset.x, -offset.z);

        /* From here to the store in m_destination, the steps of CHASE's Update with another angle
         * and distance. They are written out in both places, as is the creation of the mine below
         * (the steps of ATK_MINE's constructor): an inline function holding either block, which
         * uses the inline vector operators, stays an out-of-line call under the one-level
         * inlining this code is built with, and the original makes no call there. */
        Vector3 direction(g_zeroVector);
        if (angle > 0.5f * g_pi) {
            direction.x = -1.0f;
            direction.z = 1.0f;
        } else if (angle > 0.0f) {
            direction.x = -1.0f;
            direction.z = -1.0f;
        } else if (angle > 0.5f * -g_pi) {
            direction.x = 1.0f;
            direction.z = -1.0f;
        } else {
            direction.x = 1.0f;
            direction.z = 1.0f;
        }
        direction *= m_heavyDog0410Param->m_params.escapeStepDistance;
        m_heavyDog0410Param->m_destination =
            m_heavyDog0410Param->m_charInfo->m_position + direction;
    }

    if (m_heavyDog0410Param->m_energy >= m_heavyDog0410Param->m_maxEnergy) {
        m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_WAIT;
        MessageManager::Instance()->EntryMessage(228, 0, 0, 0);
    }

    if (m_heavyDog0410Param->m_targetDistance < m_heavyDog0410Param->m_params.barrierRadius) {
        if (m_heavyDog0410Param->m_travelDistance > m_heavyDog0410Param->m_mineDropDistance) {
            Matrix34 matrix;
            MotionTransform *transform = stMtnGetNodeTransform(m_heavyDog0410Param->m_motion, 4500);
            MotionMatrixToMatrix34(&matrix, &transform->matrix);
            Vector3 nodePosition4500 = GetTranslation(&matrix);
            transform = stMtnGetNodeTransform(m_heavyDog0410Param->m_motion, 4010);
            MotionMatrixToMatrix34(&matrix, &transform->matrix);
            Vector3 nodePosition4010 = GetTranslation(&matrix);
            Vector3 minePoint = m_heavyDog0410Param->m_playerPosition - nodePosition4010;
            minePoint = minePoint.Normalized() * m_heavyDog0410Param->m_mineTargetDistance +
                        nodePosition4010;
            Vector3 mineVector = m_heavyDog0410Param->m_playerPosition - nodePosition4010;
            mineVector.y = 0.0f;
            mineVector = mineVector.Normalized() * m_heavyDog0410Param->m_mineHorizontalSpeed;
            mineVector.y = m_heavyDog0410Param->m_mineVerticalSpeed;
            mineVector += m_heavyDog0410Param->m_velocity;
            m_heavyDog0410Param->AddCtrlUnit(new HeavyDog0410CtrlUnit_Mine(
                m_heavyDog0410Param, &nodePosition4500, &mineVector, &minePoint));
            m_heavyDog0410Param->m_travelDistance = 0.0f;
        }
    } else {
        m_heavyDog0410Param->m_launchers[m_heavyDog0410Param->m_selectedLauncher].fireRequested = 1;
    }
    return false;
}

HeavyDog0410ModeCtrlUnit_CHASE::~HeavyDog0410ModeCtrlUnit_CHASE() {}

bool HeavyDog0410ModeCtrlUnit_CHASE::Update(float arg) {
    m_timer += arg;

    Vector3 direction(g_zeroVector);
    if (m_heavyDog0410Param->m_targetAngle > 0.5f * g_pi) {
        direction.x = -1.0f;
        direction.z = 1.0f;
    } else if (m_heavyDog0410Param->m_targetAngle > 0.0f) {
        direction.x = -1.0f;
        direction.z = -1.0f;
    } else if (m_heavyDog0410Param->m_targetAngle > 0.5f * -g_pi) {
        direction.x = 1.0f;
        direction.z = -1.0f;
    } else {
        direction.x = 1.0f;
        direction.z = 1.0f;
    }
    direction *= m_heavyDog0410Param->m_params.chaseStepDistance;
    m_heavyDog0410Param->m_destination = m_heavyDog0410Param->m_charInfo->m_position + direction;

    if (m_timer > 1.5f && m_heavyDog0410Param->m_targetDistance <
                              m_heavyDog0410Param->m_params.barrierRadius - 30.0f) {
        m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_ATK_BARRIER;
    }
    m_heavyDog0410Param->m_launchers[m_heavyDog0410Param->m_selectedLauncher].fireRequested = 1;
    return false;
}

HeavyDog0410ModeCtrlUnit_EDIT::~HeavyDog0410ModeCtrlUnit_EDIT() {
    m_heavyDog0410Param->m_moveStopped = 0;
    m_heavyDog0410Param->m_turnStopped = 0;
}

bool HeavyDog0410ModeCtrlUnit_EDIT::Update(float arg) {
    return false;
}

HeavyDog0410ModeCtrlUnit_WAIT::~HeavyDog0410ModeCtrlUnit_WAIT() {}

bool HeavyDog0410ModeCtrlUnit_WAIT::Update(float arg) {
    if (m_heavyDog0410Param->m_energy >= m_heavyDog0410Param->m_maxEnergy) {
        m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_CHASE;
    } else {
        m_heavyDog0410Param->m_nextMode = HeavyDogCtrlUnit::MODE_ESCAPE;
    }
    AudioManager::Instance()->Play(SE_ZD063_HDSTARTMOVING,
                                   &m_heavyDog0410Param->m_charInfo->m_position, 0,
                                   SE_OPTION_POSITION);
    return false;
}

/* Modes 1 and 3 to 12 select a unit; any other value, including MODE_NONE and MODE_WAIT, gives
 * WAIT. */
BossCtrlUnit *HeavyDog0410ModeCtrlUnit::CreateUnit(int mode) {
    switch (mode) {
    default:
        return new HeavyDog0410ModeCtrlUnit_WAIT(m_heavyDog0410Param);
    case MODE_EDIT:
        return new HeavyDog0410ModeCtrlUnit_EDIT(m_heavyDog0410Param);
    case MODE_CHASE:
        return new HeavyDog0410ModeCtrlUnit_CHASE(m_heavyDog0410Param);
    case MODE_ESCAPE:
        return new HeavyDog0410ModeCtrlUnit_ESCAPE(m_heavyDog0410Param);
    case MODE_GET_ATK:
        return new HeavyDog0410ModeCtrlUnit_GET_ATK(m_heavyDog0410Param);
    case MODE_START:
        return new HeavyDog0410ModeCtrlUnit_START(m_heavyDog0410Param);
    case MODE_BELOW_HALF:
        return new HeavyDog0410ModeCtrlUnit_BELOW_HALF(m_heavyDog0410Param);
    case MODE_DESTROY:
        return new HeavyDog0410ModeCtrlUnit_DESTROY(m_heavyDog0410Param);
    case MODE_ATK_ROCKET:
        return new HeavyDog0410ModeCtrlUnit_ATK_ROCKET(m_heavyDog0410Param);
    case MODE_ATK_BARRIER:
        return new HeavyDog0410ModeCtrlUnit_ATK_BARRIER(m_heavyDog0410Param);
    case MODE_ATK_MINE:
        return new HeavyDog0410ModeCtrlUnit_ATK_MINE(m_heavyDog0410Param);
    case MODE_MOVETEST:
        return new HeavyDog0410ModeCtrlUnit_MOVETEST(m_heavyDog0410Param);
    }
}

HeavyDog0410ModeCtrlUnit::~HeavyDog0410ModeCtrlUnit() {}

bool HeavyDog0410ModeCtrlUnit::Update(float arg) {
    return BossModeCtrlUnit::Update(arg);
}
