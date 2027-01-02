#ifndef GAME_ADVERTISE_LOADINGCSDPROJECT_H
#define GAME_ADVERTISE_LOADINGCSDPROJECT_H

#include "Game/CSD/csdmProject.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The CSD project of the loading screen, "csdFiles/Loading" with the language suffix (class,
 * member, method and file names inferred). CNowLoadingThread draws it when the loading screen has
 * no other picture. In the USA versions it holds the CProject itself, so it has a destructor;
 * outside the USA it holds a pointer to one that Load allocates (0x4C bytes, through CBase's
 * operator new) and Unload deletes, and the object is 0xC bytes with no destructor. */
class LoadingCsdProject {
  public:
    LoadingCsdProject();

    /* Updates the project by one frame of the current video mode (1 / g_gameState.refreshRate
     * seconds) and draws it, then stores the time of the call in seconds at m_lastDrawTime, when
     * the project is loaded; returns m_loaded (behaviour from its body). */
    bool UpdateAndDraw();
    /* Loads the project for the current language and sets m_loaded to whether the file loaded; when
     * it did, the project's scene list is built and released at once (CreateScenes without a
     * creator). Returns m_loaded. Outside the USA it first unloads a loaded project as Unload does,
     * and returns false without loading when the allocation fails (behaviour from its body). The
     * path is formatted into 32 bytes without a bound: g_gameState.languageSettings.language must
     * be one of the six and its suffix shorter than 16 characters. */
    bool Load();
#if !defined(VERSION_GUPE8P) && !defined(VERSION_SLUS_212_61)
    /* Not in the USA versions (Japan (GUPJ8P) 0x802BE810, PAL (GUPP8P) 0x802BE804): deletes the
     * project through its virtual destructor when there is one, then clears the pointer and
     * m_loaded. */
    void Unload();
#endif

    /* Whether the project file loaded (name inferred). */
    /* 0x0 */ bool m_loaded;
    /* The time of the last UpdateAndDraw call that drew, in seconds (0 from the constructor;
     * nothing in this file reads it; name inferred). */
    /* 0x4 */ float m_lastDrawTime;
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
    /* 0x8 */ Chao::CSD::CProject m_project;
#else
    /* 0x8 */ Chao::CSD::CProject *m_project;
#endif
};
#if defined(VERSION_GUPE8P) || defined(VERSION_SLUS_212_61)
CHECK_SIZEOF(LoadingCsdProject, 0x54);
#else
CHECK_SIZEOF(LoadingCsdProject, 0xC);
#endif

#endif
