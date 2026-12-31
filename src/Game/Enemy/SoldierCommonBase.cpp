/* SoldierCommonBase waiting points. File and method names are inferred. */
#include "Game/Enemy/SoldierCommonBase.h"
#include "Game/Enemy/GunSoldierStateData.h"
#include "Game/Math/Random.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Math/Geometry.h"

/* A signed radius covers both sides of the half turn. */
void SoldierCommonBase::SetRandomWaitPosition() {
    Vector3 &offset = m_waitPoints[WAIT_ACT_RANDOM_POS].position;
    offset.x = RandomRange(-m_randomMoveRange, m_randomMoveRange);
    offset.y = 0.0f;
    offset.z = 0.0f;
    offset = RotateY(offset, RandomRange(0.0f, g_pi));
    offset += GetHomePosition();
}

/* Pos1_WaitSec doubles as RandomMoveRange for random movement. */
void SoldierCommonBase::SetupWaitPoints(const SoldierSetData &parameters, const Vector3 &position) {
    m_hasShield = parameters.haveShield != 0;
    m_appearType = parameters.appearType;
    m_weaponType = parameters.weaponType;
    m_waitActMoveType = GetWaitActMoveType();

    SoldierWaitPoint &home = m_waitPoints[WAIT_ACT_POS0];
    home.position.x = position.x;
    home.position.y = position.y;
    home.position.z = position.z;
    home.waitSec = parameters.pos0WaitSec;
    home.moveSpeedRatio = parameters.pos0MoveSpeedRatio;
    home.waitType = parameters.pos0WaitType;

    switch (m_waitActMoveType) {
    case WAIT_ACT_MOVE_STAND:
        break;
    case WAIT_ACT_MOVE_TRIANGLE:
        m_waitPoints[WAIT_ACT_POS2].position = position;
        m_waitPoints[WAIT_ACT_POS2].position.x += parameters.pos2X;
        m_waitPoints[WAIT_ACT_POS2].position.z += parameters.pos2Z;
        m_waitPoints[WAIT_ACT_POS2].waitSec = parameters.pos2WaitSec;
        m_waitPoints[WAIT_ACT_POS2].moveSpeedRatio = parameters.pos2MoveSpeedRatio;
        m_waitPoints[WAIT_ACT_POS2].waitType = parameters.pos2WaitType;
        // fall through
    case WAIT_ACT_MOVE_LINEAR:
        m_waitPoints[WAIT_ACT_POS1].position = position;
        m_waitPoints[WAIT_ACT_POS1].position.x += parameters.pos1X;
        m_waitPoints[WAIT_ACT_POS1].position.z += parameters.pos1Z;
        m_waitPoints[WAIT_ACT_POS1].waitSec = parameters.pos1WaitSec;
        m_waitPoints[WAIT_ACT_POS1].moveSpeedRatio = parameters.pos1MoveSpeedRatio;
        m_waitPoints[WAIT_ACT_POS1].waitType = parameters.pos1WaitType;
        break;
    case WAIT_ACT_MOVE_RANDOM:
        m_randomMoveRange = parameters.pos1WaitSec;
        if (m_randomMoveRange > parameters.moveRange) {
            m_randomMoveRange = parameters.moveRange;
        }
        SetRandomWaitPosition();
        m_waitPoints[WAIT_ACT_RANDOM_POS].waitSec = parameters.pos0WaitSec;
        m_waitPoints[WAIT_ACT_RANDOM_POS].moveSpeedRatio = parameters.pos0MoveSpeedRatio;
        m_waitPoints[WAIT_ACT_RANDOM_POS].waitType = parameters.pos0WaitType;
        break;
    }
}
