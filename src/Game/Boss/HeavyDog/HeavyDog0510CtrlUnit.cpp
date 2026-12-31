/* The control units of the HEAVY_DOG_0510 boss other than its mode units (class names from RTTI):
 * HeavyDog0510CtrlUnit_Move, HeavyDog0510CtrlUnit_Bomb and
 * HeavyDog0510CtrlUnit_FixLookCharCamera. File name inferred from the classes. Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Boss/BossCtrlUnit.h"
#include "Game/Boss/HeavyDog/HeavyDog0510.h"
#include "Game/Boss/HeavyDog/HeavyDog0510CtrlUnit.h"
#include "Game/Boss/HeavyDog/HeavyDog0510VarParam.h"
#include "Game/Boss/HeavyDog/HeavyDogCtrlUnit.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Common/ThrowBomb.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

HeavyDog0510CtrlUnit_Move::HeavyDog0510CtrlUnit_Move(HeavyDog0510VarParam *param)
    : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
}

HeavyDog0510CtrlUnit_Move::~HeavyDog0510CtrlUnit_Move() {}

/* While HeavyDogVarParam::m_moveStopped is zero, moves the boss for the step arg (behaviour from
 * the body; the meanings of the values are inferred):
 * - The vertical velocity m_velocity.y gains (m_destination.y - height) * m_params.moveSpring -
 *   velocity * m_params.moveDrag per unit time, and the height follows it.
 * - m_orbitRadius, set to the horizontal distance of the boss from the origin, takes the value of
 *   m_homeOrbitRadius when the magnitude of their difference is below the step
 *   arg * m_orbitRadiusSpeed, and otherwise moves by the step towards m_homeOrbitRadius. The
 *   step's sign is not checked: a negative step moves it away from m_homeOrbitRadius.
 * - The angular velocity m_orbitAngularSpeed gains angle * m_params.orbitSpring -
 *   m_orbitAngularSpeed * m_params.orbitDrag per unit time, where angle is m_destOrbitAngle -
 *   m_orbitAngle brought to a magnitude of at most pi by turns of 2 * pi; m_orbitAngle follows it
 *   and is wrapped the same way.
 * - The boss is placed at the distance m_orbitRadius and the angle m_orbitAngle around the origin,
 *   and the horizontal velocity is set to the angular part of that motion only
 *   (m_orbitAngularSpeed times the tangent at the distance m_orbitRadius); the change of
 *   m_orbitRadius is not included.
 * - m_acceleration gets the change of the velocity divided by arg, and m_travelDistance grows by
 *   the length of the velocity scaled by arg (a length, so it grows even for a negative arg).
 * - While the length of the velocity is greater than m_params.moveSpeedThreshold,
 *   SE_ZD067_BFHOVERING_LP is passed to AudioManager::Play at the position of the boss with this
 *   unit as its owner.
 * While m_moveStopped is not zero, m_velocity and m_acceleration are set to the zero vector
 * instead. Either way m_destinationDistance gets the magnitude of m_destination.y minus the
 * height, and the result is false. */
bool HeavyDog0510CtrlUnit_Move::Update(float arg) {
    if (!m_heavyDog0510Param->m_moveStopped) {
        Vector3 previousVelocity(m_heavyDog0510Param->m_velocity);

        /* The acceleration takes two statements here and for the angle below: the original
         * subtracts the damping product from the finished first product (fnmsubs), where a
         * single expression computes the damping product first and folds the other product
         * into the subtraction (fmsubs). */
        float heightDifference =
            m_heavyDog0510Param->m_destination.y - m_heavyDog0510Param->m_charInfo->m_position.y;
        float acceleration = heightDifference * m_heavyDog0510Param->m_params.moveSpring;
        acceleration -= m_heavyDog0510Param->m_velocity.y * m_heavyDog0510Param->m_params.moveDrag;
        m_heavyDog0510Param->m_velocity.y += acceleration * arg;
        m_heavyDog0510Param->m_charInfo->m_position.y += m_heavyDog0510Param->m_velocity.y * arg;

        Vector3 horizontal(m_heavyDog0510Param->m_charInfo->m_position);
        horizontal.y = 0.0f;
        m_heavyDog0510Param->m_orbitRadius = horizontal.Length();

        float difference =
            m_heavyDog0510Param->m_homeOrbitRadius - m_heavyDog0510Param->m_orbitRadius;
        float step = arg * m_heavyDog0510Param->m_orbitRadiusSpeed;
        if (std::fabs(difference) < step) {
            m_heavyDog0510Param->m_orbitRadius = m_heavyDog0510Param->m_homeOrbitRadius;
        } else {
            /* The original compares with a double zero here (lfd from an eight-byte constant);
             * 0.0f changes the code and the constants. */
            m_heavyDog0510Param->m_orbitRadius += step * (difference > 0.0 ? 1.0f : -1.0f);
        }

        float angle = m_heavyDog0510Param->m_destOrbitAngle - m_heavyDog0510Param->m_orbitAngle;
        while (std::fabs(angle) > g_pi) {
            angle += angle > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }
        float angularAcceleration = angle * m_heavyDog0510Param->m_params.orbitSpring;
        angularAcceleration -=
            m_heavyDog0510Param->m_orbitAngularSpeed * m_heavyDog0510Param->m_params.orbitDrag;
        m_heavyDog0510Param->m_orbitAngularSpeed += angularAcceleration * arg;
        m_heavyDog0510Param->m_orbitAngle += m_heavyDog0510Param->m_orbitAngularSpeed * arg;
        while (std::fabs(m_heavyDog0510Param->m_orbitAngle) > g_pi) {
            m_heavyDog0510Param->m_orbitAngle +=
                m_heavyDog0510Param->m_orbitAngle > 0.0f ? -2.0f * g_pi : 2.0f * g_pi;
        }

        m_heavyDog0510Param->m_charInfo->m_position.x =
            -m_heavyDog0510Param->m_orbitRadius * std::sin(m_heavyDog0510Param->m_orbitAngle);
        m_heavyDog0510Param->m_charInfo->m_position.z =
            -m_heavyDog0510Param->m_orbitRadius * std::cos(m_heavyDog0510Param->m_orbitAngle);
        m_heavyDog0510Param->m_velocity.x = -m_heavyDog0510Param->m_orbitRadius *
                                            m_heavyDog0510Param->m_orbitAngularSpeed *
                                            std::cos(m_heavyDog0510Param->m_orbitAngle);
        m_heavyDog0510Param->m_velocity.z = m_heavyDog0510Param->m_orbitRadius *
                                            m_heavyDog0510Param->m_orbitAngularSpeed *
                                            std::sin(m_heavyDog0510Param->m_orbitAngle);

        m_heavyDog0510Param->m_acceleration =
            (m_heavyDog0510Param->m_velocity - previousVelocity) * (1.0f / arg);
        m_heavyDog0510Param->m_travelDistance += (m_heavyDog0510Param->m_velocity * arg).Length();

        if (m_heavyDog0510Param->m_velocity.Length() >
            m_heavyDog0510Param->m_params.moveSpeedThreshold) {
            AudioManager::Instance()->Play(SE_ZD067_BFHOVERING_LP,
                                           &m_heavyDog0510Param->m_charInfo->m_position, this,
                                           SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 3);
        }
    } else {
        m_heavyDog0510Param->m_velocity = g_zeroVector;
        m_heavyDog0510Param->m_acceleration = g_zeroVector;
    }

    m_heavyDog0510Param->m_destinationDistance = std::fabs(
        m_heavyDog0510Param->m_destination.y - m_heavyDog0510Param->m_charInfo->m_position.y);
    return false;
}

HeavyDog0510CtrlUnit_Bomb::HeavyDog0510CtrlUnit_Bomb(HeavyDog0510VarParam *param,
                                                     const Vector3 *position,
                                                     const Vector3 *velocity)
    : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param) {
    m_phase = PHASE_POST_MODE;
    m_bomb = CreateThrowBomb(m_heavyDog0510Param->m_bossTask, ThrowBomb::KIND_STANDARD);

    boost::shared_ptr<ThrowBomb> bomb(m_bomb.lock());
    if (bomb) {
        ThrowBombParam params(*position, *velocity, m_heavyDog0510Param->m_bombFuseTime, true);
        bomb->Launch(&params);
    }
}

HeavyDog0510CtrlUnit_Bomb::~HeavyDog0510CtrlUnit_Bomb() {
    boost::shared_ptr<ThrowBomb> bomb(m_bomb.lock());
    if (bomb) {
        bomb->Finish();
    }
}

/* Returns true once the bomb no longer exists. An if with two returns: the original converts
 * the comparison to bool a second time after it has destroyed lock()'s temporary, which
 * returning the comparison itself does not do. */
bool HeavyDog0510CtrlUnit_Bomb::Update(float arg) {
    if (!m_bomb.lock()) {
        return true;
    }
    return false;
}

HeavyDog0510CtrlUnit_FixLookCharCamera::HeavyDog0510CtrlUnit_FixLookCharCamera(
    HeavyDog0510VarParam *param)
    : BossCtrlUnit(param), HeavyDog0510CtrlUnit(param), BossCtrlUnit_FixLookCharCamera(param) {
    m_state = STATE_RESET;
}

/* The override of BossCtrlUnit_FixLookCharCamera::UpdateCondition (behaviour from the body). It
 * clears m_state to STATE_RESET and returns false when m_targetDistance is below
 * m_params.cameraDisableDist and m_playerPosition.y is below the height of the boss, or when the
 * boss is above m_cameraDisableHeight and m_playerPosition.y is below -52. Otherwise STATE_RESET
 * sets m_behindOffset, m_headOffset and m_offset from m_playerPosition.y and returns true: below
 * -52 they are 120, 30 and (0, -80, 0) and the state becomes STATE_LOW_PLAYER, above 200 they are
 * 120, 30 and the zero vector (STATE_HIGH_PLAYER), and otherwise 60, 16 and the zero vector
 * (STATE_MID_PLAYER). States STATE_HIGH_PLAYER to STATE_LOW_PLAYER return true until
 * m_playerPosition.y is below 200 (STATE_HIGH_PLAYER), above 200 or below -52 (STATE_MID_PLAYER)
 * or above -52 (STATE_LOW_PLAYER); they then reset the state to STATE_RESET and return false. The
 * two tests at the top read the variables through m_heavyDog0510Param and the states through
 * m_heavyDogParam, as the original does. */
bool HeavyDog0510CtrlUnit_FixLookCharCamera::UpdateCondition() {
    if (m_heavyDog0510Param->m_targetDistance < m_heavyDog0510Param->m_params.cameraDisableDist &&
        m_heavyDog0510Param->m_playerPosition.y < m_heavyDog0510Param->m_charInfo->m_position.y) {
        m_state = STATE_RESET;
        return false;
    }
    if (m_heavyDog0510Param->m_charInfo->m_position.y >
            m_heavyDog0510Param->m_cameraDisableHeight &&
        m_heavyDog0510Param->m_playerPosition.y < -52.0f) {
        m_state = STATE_RESET;
        return false;
    }

    switch (m_state) {
    case STATE_RESET:
        if (m_heavyDogParam->m_playerPosition.y < -52.0f) {
            m_behindOffset = 120.0f;
            m_headOffset = 30.0f;
            m_offset = g_zeroVector;
            m_offset.y = -80.0f;
            m_state = STATE_LOW_PLAYER;
        } else if (m_heavyDogParam->m_playerPosition.y > 200.0f) {
            m_behindOffset = 120.0f;
            m_headOffset = 30.0f;
            m_offset = g_zeroVector;
            m_state = STATE_HIGH_PLAYER;
        } else {
            m_behindOffset = 60.0f;
            m_headOffset = 16.0f;
            m_offset = g_zeroVector;
            m_state = STATE_MID_PLAYER;
        }
        break;
    case STATE_HIGH_PLAYER:
        if (m_heavyDogParam->m_playerPosition.y < 200.0f) {
            m_state = STATE_RESET;
            return false;
        }
        break;
    case STATE_MID_PLAYER:
        if (m_heavyDogParam->m_playerPosition.y > 200.0f ||
            m_heavyDogParam->m_playerPosition.y < -52.0f) {
            m_state = STATE_RESET;
            return false;
        }
        break;
    case STATE_LOW_PLAYER:
        if (m_heavyDogParam->m_playerPosition.y > -52.0f) {
            m_state = STATE_RESET;
            return false;
        }
        break;
    }
    return true;
}

HeavyDog0510CtrlUnit_FixLookCharCamera::~HeavyDog0510CtrlUnit_FixLookCharCamera() {}

/* The original defines this override although it only forwards to the second base's Update
 * (0x8026B718 in USA (GUPE8P), 0x24 bytes). */
bool HeavyDog0510CtrlUnit_FixLookCharCamera::Update(float arg) {
    return BossCtrlUnit_FixLookCharCamera::Update(arg);
}
