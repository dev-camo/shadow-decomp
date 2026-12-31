/* The functions of ActionButtons (file name from the class; StageStatus.h says why each part has a
 * file of its own). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Stage/Status/ActionButtons.h"

void ActionButtons::Reset() {
    m_commandX = COMMAND_X_NONE;
    m_commandA = COMMAND_A_NONE;
    m_commandB = COMMAND_B_NONE;
    m_weaponType = 0;
    m_weaponKind = Weapon::Kind::None;
    m_vehicleKind = Vehicle::Kind::None;
}

void ActionButtons::SetCommandX(CommandX command) {
    m_commandX = command;
}

void ActionButtons::SetCommandA(CommandA command) {
    m_commandA = command;
}

void ActionButtons::SetCommandB(CommandB command) {
    m_commandB = command;
}

void ActionButtons::SetCommandY(CommandY command) {
    m_commandY = command;
}

void ActionButtons::SetWeaponType(int type) {
    m_weaponType = type;
}

void ActionButtons::SetWeaponKind(Weapon::Kind::Id kind) {
    m_weaponKind = kind;
}

void ActionButtons::SetVehicleKind(Vehicle::Kind::Id kind) {
    m_vehicleKind = kind;
}

ActionButtons::CommandX ActionButtons::GetCommandX() const {
    return m_commandX;
}

ActionButtons::CommandB ActionButtons::GetCommandB() const {
    return m_commandB;
}

ActionButtons::CommandY ActionButtons::GetCommandY() const {
    return m_commandY;
}
