/* MotionSystem (file name inferred from the class). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/MotionSystem.h"

#include "Game/fn_80410630_pack.h"
#include "Game/fn_804110EC_allocator_hooks.h"
#include "Game/fn_8041116C_matrix_stack.h"
#include "Game/fn_8042_name_registry.h"

/* The memory functions for the library (names inferred). */
static void *AllocateEventMemory(unsigned long size) {
    return AllocateMemory(size, HEAP_EVENT);
}

static void *AllocateClearedEventMemory(unsigned long count, unsigned long size) {
    return AllocateClearedMemory(count, size, HEAP_EVENT);
}

static void *AllocateEtcMemory(unsigned long size) {
    return AllocateMemory(size, HEAP_ETC);
}

static void *AllocateClearedEtcMemory(unsigned long count, unsigned long size) {
    return AllocateClearedMemory(count, size, HEAP_ETC);
}

static void ReleaseMemory(void *block) {
    FreeMemory(block);
}

MotionSystem::MotionSystem() {
    fn_804110EC(AllocateEventMemory, AllocateClearedEventMemory, ReleaseMemory);
    fn_804116F8(new MatrixStack(100));
    MotionLibStartup();
    fn_804107C0(0x80, 0xA00, 0x100, 0x1400);
    fn_804110EC(AllocateEtcMemory, AllocateClearedEtcMemory, ReleaseMemory);
    MotionSetByteOrder(1);
}

MotionSystem::~MotionSystem() {
    fn_804110EC(AllocateEventMemory, AllocateClearedEventMemory, ReleaseMemory);
    fn_80410774();
    MotionLibShutdown();
    delete lbl_805F13A8;
    fn_804116F8(0);
    fn_804110EC(0, 0, 0);
}

void MotionSystem::SetMemoryHeap(MemoryHeap heap) {
    switch (heap) {
    case HEAP_EVENT:
        fn_804110EC(AllocateEventMemory, AllocateClearedEventMemory, ReleaseMemory);
        break;
    default:
        fn_804110EC(AllocateEtcMemory, AllocateClearedEtcMemory, ReleaseMemory);
        break;
    }
}
