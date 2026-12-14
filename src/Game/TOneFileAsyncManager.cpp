/* TOneFileAsyncManager (USA .text 0x8004D31C..0x8004DFB0). Tracks active TOneFileAsync tasks in a
 * std::vector and registers/unregisters with UnkManager_80014B90.
 *
 * NonMatching: all three non-template functions (fn_8004D3FC, fn_8004D52C,
 * __sinit_TOneFileAsyncManager_cpp) are instruction-identical in all three regions (differing only
 * in the std::vector call targets); the unit remains NonMatching because our MSL <vector> header
 * routes std::vector<void *> through a __vector_ptr<void> middle layer instead of the original
 * two-layer __vector_imp<void *>. */
#include "Game/TOneFileAsyncManager.h"
#include "Game/DebugDisp.h"
#include "Game/UnkManager_80014B90.h"
#include "Game/UnkScreen_80272E94.h"
#ifndef VERSION_GUPE8P
#include "Game/fn_80050BA0.h"
#endif

static bool lbl_805EE1A0;
static UnkPoint_80272EDC lbl_805EE1AC = MakePoint(0x16E, 0);
static UnkSize_80272EDC lbl_805EE1B4 = MakeSize(0x10C, 0x30);
static UnkDebugColor_802E0E84 lbl_805EE1BC[2] = {
    UnkDebugColor_802E0E84(0xFF, 0xFF, 0x00),
    UnkDebugColor_802E0E84(0xFF, 0x00, 0xFF),
};

extern "C" bool fn_8004D52C(TOneFileAsyncManager *manager, TOneFileAsync *item) {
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
    for (std::vector<void *>::iterator it = manager->m_list.begin(); it != manager->m_list.end();
         ++it) {
        if (*it == item) {
            lbl_805EE1A0 = false;
#ifndef VERSION_GUPE8P
            fn_80050BF8();
#endif
            return false;
        }
    }
    void *ptr = item;
    manager->m_list.push_back(ptr);
    lbl_805EE1A0 = false;
#ifndef VERSION_GUPE8P
    fn_80050BF8();
#endif
    return true;
}

extern "C" bool fn_8004D3FC(TOneFileAsyncManager *manager, TOneFileAsync *item) {
#ifndef VERSION_GUPE8P
    fn_80050C40();
#endif
    lbl_805EE1A0 = true;
    for (std::vector<void *>::iterator it = manager->m_list.begin(); it != manager->m_list.end();
         ++it) {
        if (*it == item) {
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
