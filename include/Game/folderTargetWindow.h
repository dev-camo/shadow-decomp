#ifndef GAME_FOLDERTARGETWINDOW_H
#define GAME_FOLDERTARGETWINDOW_H

#include <dolphin/types.h>
#include "Game/CSD/csdmProject.h"
#include "Game/TGiNumberDisplay.h"
#include "Game/TPjsSceneTour.h"
#include "layout_check.h"

/* folderTargetWindow (class name from RTTI: the type records of
 * boost::checked_deleter<folderTargetWindow> and of its counted-pointer record in TGiPause's file):
 * the part of the pause screen with the two target windows. Their scenes, "TargetDark" and
 * "TargetHero", come from the "Root/TargetWindow" scene list of TGiPause's target window project
 * ("CsdFiles/TWindow"). Each window belongs to one mission (the dark and the hero one); the window
 * that is open shows the mission's successes and the number that completes it as "count/total" in
 * digits. TGiPause creates the folder, calls fn_800BC0C0 from its update and fn_800BBF9C from its
 * draw callback. Private helper and member names are inferred. */
class folderTargetWindow {
  public:
    folderTargetWindow(Chao::CSD::CProject *project);
    ~folderTargetWindow();

    /* TGiPause's update calls it and ignores the result. Updates the two windows' states, then
     * calls TPjsSceneTour::Update(false) on each window's TPjsSceneTour and returns whether either
     * call returned true. That call updates the window's CSD scene while a motion is playing or
     * when it starts a queued one, and leaves the scene alone when the current motion is over and
     * nothing is queued. */
    bool fn_800BC0C0();
    /* TGiPause's draw callback calls it after the target window project's Draw. Draws the counts
     * of each window whose state is 2. */
    void fn_800BBF9C();

  private:
    /* Reconstruction safeguards: the native copy contract is unknown, so copying and assignment
     * are declared private and left undefined. */
    folderTargetWindow(const folderTargetWindow &);
    folderTargetWindow &operator=(const folderTargetWindow &);

    void ResetWindows();
    void StartMotion(unsigned index, bool open);
    bool UpdateScenes();

    void fn_800BC4D0(Chao::CSD::CProject *project);
    void fn_800BC364(int index);
    void fn_800BC040();
    void fn_800BC004(float scale);
    /* One target window (the struct's name is inferred; the original constructs and destroys the
     * two as an array of 0x1C-byte objects). */
    struct Window {
        /* 0 closed, 1 opening, 2 open, 3 closing (meanings inferred from the motions that
         * fn_800BC0C0 queues at each change). */
        /* 0x00 */ int state;
        /* Whether the window's mission is the selected one (MissionManager::m_selected); updated
         * only in the states 0 and 2, while the mission exists. */
        /* 0x04 */ bool field_0x4;
        /* Whether the mission is one with a target window, judged by its number; set while the
         * mission is in progress, cleared when it does not exist (see fn_800BC0C0). ResetWindows
         * leaves it unset in matching builds and sets it to false in portable builds. */
        /* 0x05 */ bool field_0x5;
        /* 0x08 */ TPjsSceneTour scene;
    };

    /* 0x000 */ Chao::CSD::RCPtr<Chao::CSD::CSceneList> m_scenes; /* "Root/TargetWindow" */
    /* 0x004 */ Window m_windows[2];
    /* 0x03C */ TGiNumberDisplay m_font;
};
CHECK_SIZEOF(folderTargetWindow, 0x51C);

#endif
