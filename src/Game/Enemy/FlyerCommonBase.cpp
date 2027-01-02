/* FlyerCommonBase (class described in FlyerCommonBase.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Enemy/FlyerCommonBase.h"
#include "Game/Enemy/EnemyCharInfo.h"
#include "Game/Enemy/EnemyCtrlFunc.h"
#include "Game/Enemy/EnemyParaFunc.h"
#include "Game/Enemy/EnemyStatFunc.h"

void FlyerCommonBase::CheckAppearance() {
    if (FollowsPath()) {
        if (!m_enemy->IsInBoundary(m_enemy->m_control->GetTargetPosition())) {
            m_enemy->m_status->SetAppeared(false);
            m_enemy->m_status->SetHidden(true);
            return;
        }
    }
    m_enemy->m_status->SetAppeared(true);
    m_enemy->m_status->SetHidden(false);
}

void FlyerCommonBase::ApplySetData(FlyerSetData *setData) {
    if (FollowsPath()) {
        m_path.Load(&m_enemy->GetHomePosition(), m_enemy->GetHomeRotation(),
                    static_cast<EnemyPath::PathId>(setData->directionOrPath),
                    setData->pathMirror != 0, 0);
        m_pathSpeed = setData->moveSpeedRatio * m_enemy->m_parameter->GetMoveSpeed();
        m_pathDistance = 0.0f;
        m_pathMovement.Clear();
        m_path.GetPose(0.0f, &m_enemy->GetPosition(), &m_enemy->GetRotation());
        if (CanAttack()) {
            m_attackStart = setData->attackStart * m_path.GetLength();
            m_attackEnd = setData->attackEnd * m_path.GetLength();
            if (m_pathSpeed > 0.1f) {
                float interval = setData->attackEnd - setData->attackStart;
                m_attackDuration = interval * m_path.GetLength() / m_pathSpeed;
            } else {
                m_attackDuration = 1.0f;
            }
        }
    } else {
        m_floatDirection = static_cast<FloatDirection>(setData->directionOrPath);
        m_floatWidth = setData->floatWidth;
    }
    m_pathState = PATH_STATE_FOLLOW;
}

bool FlyerCommonBase::IsInAttackSection() {
    if (CanAttack() && m_attackStart <= m_pathDistance && m_pathDistance <= m_attackEnd) {
        return true;
    }
    return false;
}

void FlyerCommonBase::MoveOnPath(float dt) {
    float step = m_pathSpeed * dt;
    m_pathDistance += step;
    Vector3 position;
    Angle3 rotation;
    switch (m_pathState) {
    case PATH_STATE_FOLLOW:
        if (!m_path.GetPose(m_pathDistance, &position, &rotation)) {
            m_pathMovement = position - m_enemy->GetPosition();
            if (m_pathMovement.LengthSquared() > step * step) {
                m_pathMovement = m_pathMovement.Normalized() * step;
            }
            m_enemy->GetMovementDelta() += m_pathMovement;
            if (!IsInAttackSection()) {
                if ((m_rotationBlend -= dt * m_rotationBlendRate) > 0.0f) {
                    /* The original constructs both rotations, which zeroes them, before it copies
                     * into them. */
                    Angle3 from;
                    from = rotation;
                    Angle3 to;
                    to = m_enemy->GetRotation();
                    rotation =
                        SlerpRotation(&from, &to, m_enemy->GetRotateOrder(), m_rotationBlend);
                }
                m_enemy->GetRotation() = rotation;
            } else {
                m_rotationBlend = 1.0f;
                m_rotationBlendRate = 1.0f;
            }
            if (m_pathDistance > m_path.GetLength()) {
                m_pathDistance -= m_path.GetLength();
            }
            break;
        }
        m_pathMovement.Normalize();
        m_pathState = PATH_STATE_LEAVE;
        // fall through
    case PATH_STATE_LEAVE:
        m_enemy->GetMovementDelta() += m_pathMovement * m_pathSpeed * dt;
        break;
    }
}

void FlyerCommonBase::GetAttackEndPosition(Vector3 *position) {
    m_path.GetPose(m_attackEnd, position, NULL);
}
