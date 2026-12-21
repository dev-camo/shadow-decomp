/* TOneFileAsyncManager (class name from the string at USA 0x804ABD10; original source file name
 * unknown; USA .text 0x8004D31C..0x8004DFB0). Tracks active TOneFileAsync<T> tasks in a
 * std::vector and registers/unregisters with UnkManager_80014B90.
 *
 * NonMatching: all four non-template functions (TOneFileAsyncManager::TOneFileAsyncManager,
 * fn_8004D3FC, fn_8004D52C, __sinit_TOneFileAsyncManager_cpp) are instruction-identical in all
 * three regions (differing only in the std::vector call targets and JP/PAL .sbss placeholder
 * names). The vector's insert (USA 0x8004D848), reserve (0x8004DDD0) and their helpers are
 * instruction-identical (45/46 functions, 3,188/3,220 code bytes, in the native USA report).
 * Residuals:
 * - .text: the original calls empty() through a 0x20 forwarder (fn_8004D4D4) over the 0x10 leaf;
 *   this build calls the leaf directly. It also emits the vector storage's destructor and clear
 *   last, where the original emits them first, and adds weak copies of the vector's and
 *   __vector_obj's destructors that the original does not have.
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
    for (std::vector<UnkListEntry_8004D3FC>::iterator it = manager->m_list.begin();
         it != manager->m_list.end(); ++it) {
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
    for (std::vector<UnkListEntry_8004D3FC>::iterator it = manager->m_list.begin();
         it != manager->m_list.end(); ++it) {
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
