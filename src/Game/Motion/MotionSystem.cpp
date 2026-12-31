/* MotionSystem (file name inferred from the class). Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/Motion/MotionSystem.h"

#include "Game/Motion/Bone.h"
#include "Game/Motion/MotionMemory.h"
#include "Game/Motion/MotionMatrix.h"
#include "Game/Motion/MotionByteOrder.h"
#include "Game/Motion/MotionLib.h"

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
    MotionSetAllocatorHooks(AllocateEventMemory, AllocateClearedEventMemory, ReleaseMemory);
    MotionSetMatrixStack(new MatrixStack(100));
    MotionLibStartup();
    BoneInit(0x80, 0xA00, 0x100, 0x1400);
    MotionSetAllocatorHooks(AllocateEtcMemory, AllocateClearedEtcMemory, ReleaseMemory);
    MotionSetByteOrder(1);
}

MotionSystem::~MotionSystem() {
    MotionSetAllocatorHooks(AllocateEventMemory, AllocateClearedEventMemory, ReleaseMemory);
    BoneShutdown();
    MotionLibShutdown();
    delete g_motionMatrixStack;
    MotionSetMatrixStack(0);
    MotionSetAllocatorHooks(0, 0, 0);
}

void MotionSystem::SetMemoryHeap(MemoryHeap heap) {
    switch (heap) {
    case HEAP_EVENT:
        MotionSetAllocatorHooks(AllocateEventMemory, AllocateClearedEventMemory, ReleaseMemory);
        break;
    default:
        MotionSetAllocatorHooks(AllocateEtcMemory, AllocateClearedEtcMemory, ReleaseMemory);
        break;
    }
}
