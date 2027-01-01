#ifndef GAME_GAMEINFO_FOLDERTARGETWINDOW_H
#define GAME_GAMEINFO_FOLDERTARGETWINDOW_H

#include <dolphin/types.h>
#include "Game/CSD/csdmProject.h"
#include "Game/GameInfo/GiNumberDisplay.h"
#include "Game/Event/PjsSceneTour.h"
#include "layout_check.h"

/* folderTargetWindow (class name from RTTI: the type records of
 * boost::checked_deleter<folderTargetWindow> and of its counted-pointer record in TGiPause's file):
 * the part of the pause screen with the two target windows. Their scenes, "TargetDark" and
 * "TargetHero", come from the "Root/TargetWindow" scene list of TGiPause's target window project
 * ("CsdFiles/TWindow"). Each window belongs to one mission (the dark and the hero one); the window
 * that is open shows the mission's successes and the number that completes it as "count/total" in
 * digits. TGiPause creates the folder, calls Update from its update and Draw from its draw
 * callback. The names of the methods and members are inferred. */
class folderTargetWindow {
  public:
    /* The two windows, named after the missions that they belong to (names inferred). */
    enum WindowId { WINDOW_DARK, WINDOW_HERO, WINDOW_COUNT };

    folderTargetWindow(Chao::CSD::CProject *project);
    ~folderTargetWindow();

    /* TGiPause's update calls it and ignores the result. Updates the two windows' states, then
     * calls TPjsSceneTour::Update(false) on each window's TPjsSceneTour and returns whether either
     * call returned true. That call updates the window's CSD scene while a motion is playing or
     * when it starts a queued one, and leaves the scene alone when the current motion is over and
     * nothing is queued. */
    bool Update();
    /* TGiPause's draw callback calls it after the target window project's Draw. Draws the counts of
     * each open window. */
    void Draw();

  private:
    /* Reconstruction safeguards: the native copy contract is unknown, so copying and assignment
     * are declared private and left undefined. */
    folderTargetWindow(const folderTargetWindow &);
    folderTargetWindow &operator=(const folderTargetWindow &);

    void ResetWindows();
    bool UpdateScenes();

    void CreateScenes(Chao::CSD::CProject *project);
    void DrawCount(WindowId id);
    void SetupFont();
    void SetHorizontalScale(float scale);
    /* One target window (the struct's name is inferred; the original constructs and destroys the
     * two as an array of 0x1C-byte objects). */
    struct Window {
        /* The values of state (names inferred from the motions that Update queues at each change).
         * An enumeration in the original too: the PS2 release (SLUS-21261) loads a single byte
         * (0x479024). */
        enum State { STATE_CLOSED, STATE_OPENING, STATE_OPEN, STATE_CLOSING };

        /* 0x00 */ State state;
        /* Whether the window's mission is the selected one (MissionManager::m_selected); updated
         * only while the window is closed or open and the mission exists. */
        /* 0x04 */ bool isSelected;
        /* Whether the mission is one with a target window, judged by its number; set while the
         * mission is in progress, cleared when it does not exist (see Update). ResetWindows leaves
         * it unset in matching builds and sets it to false in portable builds. */
        /* 0x05 */ bool hasTarget;
        /* 0x08 */ TPjsSceneTour scene;
    };

    /* 0x000 */ Chao::CSD::RCPtr<Chao::CSD::CSceneList> m_scenes; /* "Root/TargetWindow" */
    /* 0x004 */ Window m_windows[WINDOW_COUNT];
    /* 0x03C */ TGiNumberDisplay m_font;
};
CHECK_SIZEOF_GC(folderTargetWindow, 0x51C);

#endif
