/* CharCommand and its queueing function.
 * File name inferred from CharCommand (class name from RTTI). */
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/Singleton.h"
#include "Game/CharCommandManager.h"
#include "Game/AllocateMemory.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

typedef Singleton<CharCommandManager, CreateStatic<CharCommandManager> > ManagerSingleton;

void CharCommand::fn_801D9CFC(boost::weak_ptr<CharInfo>) {}

std::string CharCommand::fn_801D9CB0() const {
    return std::string(fn_801D9CA8());
}

const char *CharCommand::fn_801D9CA8() const {
    return "Unknown";
}

void *CharCommand::operator new(size_t size) {
    return AllocateMemory(size, HEAP_ETC);
}

void CharCommand::operator delete(void *command, size_t) {
    FreeMemory(command);
}

void SendCommand(boost::shared_ptr<CharCommandUnit> unit, CharCommand *command) {
    ManagerSingleton::Instance()->SendCommand(command, unit, 4, 0xFE);
}
