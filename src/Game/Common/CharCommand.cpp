/* CharCommand and its queueing function.
 * File name inferred from CharCommand (class name from RTTI). */
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharCommandManager.h"
#include "Game/System/AllocateMemory.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

void CharCommand::Execute(const boost::weak_ptr<CharInfo> &) {}

std::string CharCommand::GetDescription() const {
    return std::string(GetName());
}

const char *CharCommand::GetName() const {
    return "Unknown";
}

void *CharCommand::operator new(size_t size) {
    return AllocateMemory(size, HEAP_ETC);
}

void CharCommand::operator delete(void *command, size_t) {
    FreeMemory(command);
}

void SendCommand(boost::shared_ptr<CharCommandUnit> unit, CharCommand *command) {
    CharCommandManagerSingleton::Instance()->SendCommand(
        command, unit, CharCommand::FLAG_TO_UNIT,
        static_cast<u8>(~CharCommand::FLAG_THROUGH_HANDLE));
}
