/* TOneFileAsyncManager (USA 0x8004D3FC..0x8004DEDC). File name inferred from the class, without its
 * T (see VehicleCar.cpp). The archive loader instantiates the vector destructor and its helpers
 * immediately before this file when it creates the manager. */
#include "Game/System/OneFileAsyncManager.h"
#include "Game/System/Task.h"
#include "Game/System/InitManager.h"
#if defined(PLATFORM_PS2)
#include "ps2/kernel.h"
#elif !defined(VERSION_GUPE8P)
#include "Game/System/MemoryFunctions.h"
#endif

/* Set while Add or Remove uses the list (name inferred). Nothing in the GameCube releases reads it;
 * the PS2 releases wait until it is false (SLUS-21261, 0x471554 and 0x4717B4). */
static bool s_busy;

TOneFileAsyncManager::TOneFileAsyncManager() {
    m_list.reserve(0x80);
    m_list.clear();
}

/* The manager is registered with the InitManager while the list has elements. The USA versions
 * register and unregister it while s_busy is set, the other versions while it is not. */
bool TOneFileAsyncManager::Add(Task *item, TOneFile *, int) {
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
#ifdef PLATFORM_PS2
    while (s_busy) {
        DelayThread(1);
    }
#endif
    s_busy = true;
#endif
    if (IsEmpty()) {
        InitManagerSingleton::Instance()->Register(this, InitManager::KIND_1,
                                                   "TOneFileAsyncManager");
    }
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
#ifdef PLATFORM_PS2
    while (s_busy) {
        DelayThread(1);
    }
#else
    BeginCriticalRegion();
#endif
    s_busy = true;
#endif

    for (std::vector<ActiveLoad>::iterator it = m_list.begin(); it != m_list.end(); it++) {
        if (it->m_task == item) {
            s_busy = false;
#if !defined(VERSION_GUPE8P) && !defined(PLATFORM_PS2)
            EndCriticalRegion();
#endif
            return false;
        }
    }

    ActiveLoad load;
    load.m_task = item;
    m_list.push_back(load);
    s_busy = false;
#if !defined(VERSION_GUPE8P) && !defined(PLATFORM_PS2)
    EndCriticalRegion();
#endif
    return true;
}

bool TOneFileAsyncManager::Remove(Task *item) {
#if defined(PLATFORM_PS2)
    while (s_busy) {
        DelayThread(1);
    }
#elif !defined(VERSION_GUPE8P)
    BeginCriticalRegion();
#endif
    s_busy = true;

    for (std::vector<ActiveLoad>::iterator it = m_list.begin(); it != m_list.end(); it++) {
        if (it->m_task == item) {
            m_list.erase(it);
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
            s_busy = false;
#ifndef PLATFORM_PS2
            EndCriticalRegion();
#endif
#endif
            if (IsEmpty()) {
                InitManagerSingleton::Instance()->Unregister(this);
            }
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
            s_busy = false;
#endif
            return true;
        }
    }

    s_busy = false;
#if !defined(VERSION_GUPE8P) && !defined(PLATFORM_PS2)
    EndCriticalRegion();
#endif
    return false;
}
