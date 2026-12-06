/* EnemyCharInfo (class described in Game/EnemyCharInfo.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/EnemyCharInfo.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommand.h"
#include "Game/UnkGlobal_8057D6A0.h"

/* Two angles that this file's static initialiser computes; no function in the game reads them
 * (placeholder names). */
static float lbl_805EF708 = DegreesToRadians(240.0f);
static float lbl_805EF70C = DegreesToRadians(120.0f);

EnemyCharInfo::EnemyCharInfo(int arg0)
    : CharInfo(arg0), field_0x6C(m_position), field_0x78(0.0f), field_0x7C(0.0f), field_0x80(-1.0f),
      field_0x84(0.0f), field_0x88(1.0f), field_0x8C(0.0f), field_0x90(1.0f), field_0x94(1.0f),
      field_0x98(1.0f), field_0x9C(lbl_805E07A0), field_0xA8(10.0f), field_0xAC(50.0f),
      field_0xB0(50.0f), field_0xB4(6.0f), field_0xB8(DegreesToRadians(30.0f)) {
    field_0x5C = 3;
    field_0x30 = 2;
}

EnemyCharInfo::~EnemyCharInfo() {}

boost::shared_ptr<EnemyCharInfo> fn_801A0030(int arg0) {
    boost::shared_ptr<EnemyCharInfo> info =
        boost::shared_ptr<EnemyCharInfo>(new EnemyCharInfo(arg0));
    return info;
}

float EnemyCharInfo::fn_8019FFE0() {
    if (fn_802039D8(&lbl_8057D6A0.field_0xA8)) {
        return 0.0f;
    }
    return *field_0x60;
}

void EnemyCharInfo::fn_801DC980(CharCommand *command) {
    if (command == NULL) {
        return;
    }
    if (field_0x64) {
        switch (command->m_type) {
        case 0x1A:
            fn_8019FED0(command);
            delete command;
            break;
        default:
            fn_801D9C0C(field_0x64, command);
            break;
        }
    } else {
        delete command;
    }
}

void fn_8019FEF8(const CharCommandHandler &handler, CharCommand *command) {
    if (!handler.empty()) {
        handler(*command);
    }
}

void EnemyCharInfo::fn_8019FED0(CharCommand *command) {
    fn_8019FEF8(field_0x64->m_handler.field_0x0, command);
}

void EnemyCharInfo::fn_8019FD64(const CharCommandHandler &handler) {
    field_0x64 = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    field_0x64->m_handler.field_0x0 = handler;
}

bool EnemyCharInfo::fn_80073634() {
    return true;
}
