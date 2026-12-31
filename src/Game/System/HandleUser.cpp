/* The functions that register a HandleUser in the handle table, remove it and find it by handle
 * (file name inferred). USA (GUPE8P) .text 0x800459CC..0x80045AD0, with the handle table's accessor
 * (0x80045A00), whose copy the link keeps from this file. Definitions are in reverse address order:
 * the compiler emits the last definition first. */
#include "Game/System/HandleUser.h"
#include "Game/System/HandleTable.h"

HandleUser *FindHandleUser(const Handle &handle) {
    return HandleTableSingleton::Instance()->Find(handle);
}

bool RegisterHandleUser(HandleUser &user) {
    return HandleTableSingleton::Instance()->Register(&user);
}

void UnregisterHandleUser(HandleUser &user) {
    HandleTableSingleton::Instance()->Unregister(&user.m_handle);
}
