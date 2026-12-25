/* RenderWare memory wrappers and two wrappers of the setters in Game/HeapAlignment.c (USA .text
 * 0x80049AF4..0x80049BC0). Definitions are in reverse address order because the C++ compiler emits
 * them in reverse definition order. */
#include "Game/UnkFileManager_800371D8.h"
#include "Game/HeapAlignment.h"
#include "rw/rwcore.h"

extern "C" {

void *fn_80049B90(u32 size, int kind) {
    return RwMalloc(size, kind + 0x32);
}

void *fn_80049B60(unsigned long count, unsigned long size, int kind) {
    return RwCalloc(count, size, kind + 0x28);
}

void fn_80049B34(void *data) {
    RwFree(data);
}

void fn_80049B14(s32 value) {
    SetHeapAlignment(value);
}

void fn_80049AF4(void) {
    ResetHeapAlignment();
}

} /* extern "C" */
