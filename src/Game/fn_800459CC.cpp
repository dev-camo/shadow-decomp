/* The functions that register a HandleUser in the handle table, remove it and find it by handle
 * (placeholder name; the original source filename is unknown). USA (GUPE8P) .text
 * 0x800459CC..0x80045AD0, with the handle table's accessor (0x80045A00), whose copy the link keeps
 * from this file. Definitions are in reverse address order: the compiler emits the last definition
 * first. */
#include "Game/HandleUser.h"
#include "Game/UnkHandleTable_80045E58.h"

HandleUser *fn_80045A98(const UnkHandle_80039ED4 &handle) {
    return UnkHandleTableSingleton_80045A00::Instance()->Find(handle);
}

bool fn_80045A64(HandleUser &user) {
    return UnkHandleTableSingleton_80045A00::Instance()->Register(&user);
}

void fn_800459CC(HandleUser &user) {
    UnkHandleTableSingleton_80045A00::Instance()->Unregister(&user.field_0x4);
}
