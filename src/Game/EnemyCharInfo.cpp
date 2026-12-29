/* EnemyCharInfo (class described in Game/EnemyCharInfo.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/EnemyCharInfo.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommand.h"
#include "Game/GameState.h"

/* Two angles that this file's static initialiser computes; no function in the game reads them
 * (placeholder names). */
static float lbl_805EF708 = DegreesToRadians(240.0f);
static float lbl_805EF70C = DegreesToRadians(120.0f);

EnemyCharInfo::EnemyCharInfo(Id id)
    : CharInfo(id), m_previousPosition(m_position), field_0x78(0.0f), field_0x7C(0.0f),
      field_0x80(-1.0f), field_0x84(0.0f), field_0x88(1.0f), field_0x8C(0.0f), field_0x90(1.0f),
      field_0x94(1.0f), field_0x98(1.0f), m_movementDelta(g_zeroVector), field_0xA8(10.0f),
      m_moveSpeed(50.0f), field_0xB0(50.0f), m_turnSpeed(6.0f),
      m_maxPitch(DegreesToRadians(30.0f)) {
    m_category = CATEGORY_ENEMY;
    m_rotateOrder = ROTATE_ORDER_ZXY;
}

EnemyCharInfo::~EnemyCharInfo() {}

boost::shared_ptr<EnemyCharInfo> CreateEnemyCharInfo(CharInfo::Id id) {
    boost::shared_ptr<EnemyCharInfo> info = boost::shared_ptr<EnemyCharInfo>(new EnemyCharInfo(id));
    return info;
}

float EnemyCharInfo::GetDeltaTime() {
    if (g_gameState.currentStage.IsCameraDemoActive()) {
        return 0.0f;
    }
    return GetFrameTime()->time;
}

void EnemyCharInfo::ReceiveCommand(CharCommand *command) {
    if (command == NULL) {
        return;
    }
    if (m_commandUnit) {
        switch (command->m_type) {
        case CharCommand::TYPE_BIND:
            DispatchCommand(command);
            delete command;
            break;
        default:
            SendCommand(m_commandUnit, command);
            break;
        }
    } else {
        delete command;
    }
}

void EnemyCharInfo::DispatchCommand(CharCommand *command) {
    m_commandUnit->m_handler(*command);
}

void EnemyCharInfo::SetCommandHandler(const CharCommandHandler &handler) {
    m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_commandUnit->m_handler = handler;
}

bool EnemyCharInfo::CanRecover() {
    return true;
}
