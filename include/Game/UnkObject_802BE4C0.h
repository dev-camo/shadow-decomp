#ifndef GAME_UNKOBJECT_802BE4C0_H
#define GAME_UNKOBJECT_802BE4C0_H

#include "Game/CSD/csdmProject.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The CSD project of the loading screen, "csdFiles/Loading" with the language suffix (placeholder
 * class name, after its constructor). CNowLoadingThread draws it when the loading screen has no
 * other picture. In USA (GUPE8P) it holds the CProject itself, so it has a destructor; in Japan
 * (GUPJ8P) and PAL (GUPP8P) it holds a pointer to one that fn_802BE410 allocates (0x4C bytes,
 * through CBase's operator new) and fn_802BE810 deletes, and the object is 0xC bytes with no
 * destructor. */
class UnkObject_802BE4C0 {
  public:
    UnkObject_802BE4C0();

    /* Updates the project by one frame of the current video mode (1 / g_gameState.refreshRate
     * seconds) and draws it, then stores the time of the call in seconds at field_0x4, when the
     * project is loaded; returns m_loaded (behaviour from its body). */
    bool fn_802BE374();
    /* Loads the project for the current language and sets m_loaded to whether the file loaded; when
     * it did, the project's scene list is built and released at once (CreateScenes without a
     * creator). Returns m_loaded. Japan and PAL first unload a loaded project as fn_802BE810 does,
     * and return false without loading when the allocation fails (behaviour from its body). The
     * path is formatted into a 32-byte buffer without a bound: the language in
     * g_gameState.languageSettings must be one of the six and its suffix shorter than 16
     * characters. */
    bool fn_802BE410();
#if !defined(VERSION_GUPE8P)
    /* Japan and PAL only (named after its Japan address; PAL 0x802BE804): deletes the project
     * through its virtual destructor when there is one, then clears the pointer and m_loaded. */
    void fn_802BE810();
#endif

    /* Whether the project file loaded (name inferred). */
    /* 0x0 */ bool m_loaded;
    /* The time of the last fn_802BE374 call that drew, in seconds (0 from the constructor;
     * nothing in this file reads it). */
    /* 0x4 */ float field_0x4;
#if defined(VERSION_GUPE8P)
    /* 0x8 */ Chao::CSD::CProject m_project;
#else
    /* 0x8 */ Chao::CSD::CProject *m_project;
#endif
};
#if defined(VERSION_GUPE8P)
CHECK_SIZEOF(UnkObject_802BE4C0, 0x54);
#else
CHECK_SIZEOF(UnkObject_802BE4C0, 0xC);
#endif

#endif
