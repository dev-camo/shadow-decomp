/* CharCommand and its queueing function.
 * File name inferred from CharCommand (class name from RTTI). */
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/Singleton.h"
#include "Game/UnkCharCommandManager_8009978C.h"
#include "Game/UnkFileManager_800371D8.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

typedef Singleton<UnkCharCommandManager_8009978C, CreateStatic<UnkCharCommandManager_8009978C> >
    ManagerSingleton;

void CharCommand::fn_801D9CFC(boost::weak_ptr<CharInfo>) {}

std::string CharCommand::fn_801D9CB0() const {
    return std::string(fn_801D9CA8());
}

const char *CharCommand::fn_801D9CA8() const {
    return "Unknown";
}

void *CharCommand::operator new(size_t size) {
    return fn_80049B90(size, 2);
}

void CharCommand::operator delete(void *command, size_t) {
    fn_80049B34(command);
}

extern "C" void fn_801D9C0C(boost::shared_ptr<CharCommandUnit> unit, CharCommand *command) {
    ManagerSingleton::Instance()->fn_801D9F3C(command, unit, 4, 0xFE);
}
