/* InitManager (USA (GUPE8P) 0x8025D104-0x8025D280). File named after the class from the North
 * American Xbox release message ("InitManager :: ...", 0x1AF10) and PS2 (SLUS-21261
 * 0x52CB60..0x52CDC4, with thread-collision checks at 0x52CBDC in Unregister and 0x52CCC4 in
 * Register), where InitManager is its own translation unit separate from
 * EventMovieManager.cpp. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/System/InitManager.h"
#if defined(PLATFORM_PS2)
#include "ps2/kernel.h"
#include <cstdio>
#elif !defined(VERSION_GUPE8P)
#include "Game/System/MemoryFunctions.h"
#endif
#include <cstring>

/* Set while Register or Unregister searches the records (name inferred; nothing in the GameCube
 * builds reads it, while the PS2 release SLUS-21261 spins on it to avoid thread collisions at
 * 0x52CBDC and 0x52CCC4). Register leaves it set when every record is taken. */
static bool s_searching;

InitManager::InitManager() {
    m_next = 0;
    memset(m_records, 0, sizeof(m_records));
}

bool InitManager::Register(void *owner, Kind kind, const char *name) {
#if defined(PLATFORM_PS2)
    while (s_searching) {
        /* "InitManager has a thread collision... waiting to avoid it" */
        std::printf("InitManagerがスレッド衝突...回避待ち\n");
        DelayThread(1);
    }
#elif !defined(VERSION_GUPE8P)
    BeginCriticalRegion();
#endif
    s_searching = true;
    int start = m_next;
    do {
        if (!m_records[m_next].m_used) {
            m_records[m_next].m_used = 1;
            Record *record = &m_records[m_next];
            record->m_owner = owner;
            record->m_kind = kind;
#if !defined(VERSION_GUPE8P) && !defined(PLATFORM_PS2)
            EndCriticalRegion();
#endif
            s_searching = false;
            return true;
        }
        m_next++;
        if (m_next >= 128) {
            m_next = 0;
        }
    } while (m_next != start);
#if !defined(VERSION_GUPE8P) && !defined(PLATFORM_PS2)
    EndCriticalRegion();
#endif
    return false;
}

bool InitManager::Unregister(void *owner) {
#if defined(PLATFORM_PS2)
    while (s_searching) {
        /* "InitManager has a thread collision... waiting to avoid it" */
        std::printf("InitManagerがスレッド衝突...回避待ち\n");
        DelayThread(1);
    }
#elif !defined(VERSION_GUPE8P)
    BeginCriticalRegion();
#endif
    s_searching = true;
    int start = m_next;
    do {
        Record *record = &m_records[m_next];
        if (record->m_used && record->m_owner == owner) {
            record->m_used = 0;
#if !defined(VERSION_GUPE8P) && !defined(PLATFORM_PS2)
            EndCriticalRegion();
#endif
            s_searching = false;
            return true;
        }
        m_next++;
        //! @bug Index 128 is one past the records; the next search reads past them once (the
        //! original compares with > here and with >= in Register). Builds without SHADOW_MATCHING
        //! wrap at 128.
#ifdef SHADOW_MATCHING
        if (m_next > 128) {
#else
        if (m_next >= 128) {
#endif
            m_next = 0;
        }
    } while (m_next != start);
#if !defined(VERSION_GUPE8P) && !defined(PLATFORM_PS2)
    EndCriticalRegion();
#endif
    s_searching = false;
    return false;
}

bool InitManager::HasActive(Kind kind) {
    for (int i = 0; i < 128; i++) {
        if (m_records[i].m_used && kind == m_records[i].m_kind) {
            return true;
        }
    }
    return false;
}
