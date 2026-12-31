#ifndef GAME_MOTION_MOTIONSYSTEM_H
#define GAME_MOTION_MOTIONSYSTEM_H

#include "Game/System/AllocateMemory.h"
#include "Game/System/Singleton.h"

/* Starts the motion library and shuts it down: the functions with which it allocates memory, the
 * stack of matrices, the tables for loaded files and the playback. The class has no RTTI; its name
 * and that of its function are inferred. The allocations are not checked: MatrixStack writes to the
 * first of its 100 matrices at once. */
class MotionSystem : public Sonicteam::System::Singleton<MotionSystem> {
  public:
    MotionSystem();
    ~MotionSystem();

    /* Makes the library allocate from HEAP_EVENT or, with any other value, from HEAP_ETC, which is
     * also the setting after the constructor. The actors of the event scenes use HEAP_EVENT while
     * they create their motions. */
    void SetMemoryHeap(MemoryHeap heap);
};

#endif
