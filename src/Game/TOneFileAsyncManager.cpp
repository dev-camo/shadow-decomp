/* TOneFileAsyncManager (class name from the string at USA 0x804ABD10; original source file name
 * unknown; USA .text 0x8004D31C..0x8004DFB0). Tracks active TOneFileAsync<T> tasks in a
 * std::vector and registers/unregisters with UnkManager_80014B90.
 *
 * NonMatching: all four non-template functions (TOneFileAsyncManager::TOneFileAsyncManager,
 * fn_8004D3FC, fn_8004D52C, __sinit_TOneFileAsyncManager_cpp) are instruction-identical in all
 * three regions (differing only in the std::vector call targets and JP/PAL .sbss placeholder
 * names). Residuals:
 * - .text/.rodata: the original vector has two-layer wrappers (0x20 over 0x8/0x14/0x10 leaves) and
 *   its own insert (0x8004D848, 0x310) and reserve (0x8004DDD0, 0x10C) instantiations whose error
 *   strings ("vector::insert length error", "Memory allocation failure", "vector::reserve length
 *   error") make .rodata 0x78 bytes; our MSL <vector> routes std::vector<void *> through a
 *   __vector_ptr<void> layer and binds to external __vector_imp<void *> copies (0x238/0xCC), so
 *   our .rodata is 0x15 bytes.
 * - .sbss: the original object (USA 0x805EE1A0..0x805EE1C8, 0x28 bytes) has an unreferenced word
 *   at +0x4 between lbl_805EE1A0 (+0x0) and lbl_805EE1A8 (+0x8); ours omits that word, placing
 *   lbl_805EE1A8 at +0x4. */
#include "Game/TOneFileAsyncManager.h"
#include "Game/DebugDisp.h"
#include "Game/Task.h"
#include "Game/UnkManager_80014B90.h"
#include "Game/UnkScreen_80272E94.h"
#ifndef VERSION_GUPE8P
#include "Game/fn_80050BA0.h"
#endif

/* Busy flag set around vector operations; written here and never read in any region. */
static bool lbl_805EE1A0;
float lbl_805EE1A8;
/* Debug-draw layout and colours initialized by __sinit; never read in the release build. */
static UnkPoint_80272EDC lbl_805EE1AC = MakePoint(0x16E, 0);
static UnkSize_80272EDC lbl_805EE1B4 = MakeSize(0x10C, 0x30);
static UnkDebugColor_802E0E84 lbl_805EE1BC[2] = {
    UnkDebugColor_802E0E84(0xFF, 0xFF, 0x00),
    UnkDebugColor_802E0E84(0xFF, 0x00, 0xFF),
};

TOneFileAsyncManager::TOneFileAsyncManager() {
    m_list.reserve(0x80);
    m_list.clear();
}

extern "C" bool fn_8004D52C(TOneFileAsyncManager *manager, Task *item, UnkFile_8004CFB0 *, int) {
#ifdef VERSION_GUPE8P
    lbl_805EE1A0 = true;
    if (manager->m_list.empty()) {
        fn_8025D1C4(UnkManagerSingleton_80014B90::Instance(), manager, 1, "TOneFileAsyncManager");
    }
#else
    if (manager->m_list.empty()) {
        fn_8025D1C4(UnkManagerSingleton_80014B90::Instance(), manager, 1, "TOneFileAsyncManager");
    }
    fn_80050C40();
    lbl_805EE1A0 = true;
#endif
    for (std::vector<UnkListEntry_8004D3FC>::iterator it = manager->m_list.begin(); it != manager->m_list.end();
         ++it) {
        if (it->m_task == item) {
            lbl_805EE1A0 = false;
#ifndef VERSION_GUPE8P
            fn_80050BF8();
#endif
            return false;
        }
    }
    /* Matching workaround: push_back takes its element by const reference; building the entry in
     * a local stores item only before push_back, matching the original, where passing item
     * directly spilled the parameter at entry (measured with the former void * element). */
    UnkListEntry_8004D3FC ptr(item);
    manager->m_list.push_back(ptr);
    lbl_805EE1A0 = false;
#ifndef VERSION_GUPE8P
    fn_80050BF8();
#endif
    return true;
}

extern "C" bool fn_8004D3FC(TOneFileAsyncManager *manager, Task *item) {
#ifndef VERSION_GUPE8P
    fn_80050C40();
#endif
    lbl_805EE1A0 = true;
    for (std::vector<UnkListEntry_8004D3FC>::iterator it = manager->m_list.begin(); it != manager->m_list.end();
         ++it) {
        if (it->m_task == item) {
            manager->m_list.erase(it);
#ifdef VERSION_GUPE8P
            if (manager->m_list.empty()) {
                fn_8025D144(UnkManagerSingleton_80014B90::Instance(), manager);
            }
            lbl_805EE1A0 = false;
#else
            lbl_805EE1A0 = false;
            fn_80050BF8();
            if (manager->m_list.empty()) {
                fn_8025D144(UnkManagerSingleton_80014B90::Instance(), manager);
            }
#endif
            return true;
        }
    }
    lbl_805EE1A0 = false;
#ifndef VERSION_GUPE8P
    fn_80050BF8();
#endif
    return false;
}
