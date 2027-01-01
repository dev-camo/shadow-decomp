#ifndef GAME_GAMEINFO_FOLDERPAUSE_H
#define GAME_GAMEINFO_FOLDERPAUSE_H

#include <dolphin/types.h>
#include "Game/CSD/csdmProject.h"
#include "Game/Common/PauseManager.h"
#include "Game/Event/PjsSceneTour.h"
#include "layout_check.h"

/* folderPause (class name from RTTI: the type records of boost::checked_deleter<folderPause> and of
 * its counted-pointer record in TGiPause's file): the part of the pause screen with the mission
 * icons, the mission board and the pause text, which works on the "Root/Pause" scenes of TGiPause's
 * pause project. TGiPause creates it, updates it every frame and calls it from its draw callback.
 * The scene members are named after their scenes; the names of the other members and of the methods
 * are inferred. */
class folderPause {
  public:
    folderPause(Chao::CSD::CProject *project);
    ~folderPause();

    /* TGiPause's update calls it every frame. Returns whether any of the nine scenes' updates
     * (TPjsSceneTour::Update) returned true. */
    bool Update();
    /* TGiPause's draw callback calls it after the pause project's Draw. */
    void Draw();

  private:
    /* Reconstruction safeguards: the native copy contract is unknown, so copying and assignment
     * are declared private and left undefined. */
    folderPause(const folderPause &);
    folderPause &operator=(const folderPause &);

    void CreateScenes(Chao::CSD::CProject *project);
    void Open();
    void ShowSelectedEntry();
    void ShowSelectedMission();

    /* The values of m_state (names inferred from the motions that Update queues around each
     * change). An enum, as in the other two parts of the pause screen: the PS2 release (SLUS-21261)
     * loads a single byte (0x458FC4). */
    enum State { STATE_CLOSED, STATE_OPENING, STATE_OPEN, STATE_CLOSING };

    /* 0x00 */ State m_state;
    /* Whether opening and closing queue the "SROpen" and "SRClose" motions of m_srText
     * (CreateScenes decides it). Whatever its value, m_srText takes the "SRText" scene from the
     * scene list (when there is one), the constructor stops it once, and Update calls its
     * Update(false), which updates the scene while the current motion is running even when nothing
     * is queued. */
    /* 0x04 */ bool m_hasStoryRoute;
    /* 0x08 */ Chao::CSD::RCPtr<Chao::CSD::CSceneList> m_scenes; /* "Root/Pause" */
    /* 0x0C */ TPjsSceneTour m_mission;                          /* "Mission" */
    /* 0x20 */ TPjsSceneTour m_iconHero;                         /* "MIconHero" */
    /* 0x34 */ TPjsSceneTour m_iconNormal;                       /* "MIconNormal" */
    /* 0x48 */ TPjsSceneTour m_iconDark;                         /* "MIconDark" */
    /* 0x5C */ TPjsSceneTour m_missionBoard;                     /* "Mission_Board" */
    /* 0x70 */ TPjsSceneTour m_changeMission;                    /* "ChangeMission" */
    /* 0x84 */ TPjsSceneTour m_pause;                            /* "Pause" */
    /* 0x98 */ TPjsSceneTour m_pauseText;                        /* "PauseText" */
    /* 0xAC */ TPjsSceneTour m_srText;                           /* "SRText" */
    /* The TPauseManager's status that the folder last acted on. */
    /* 0xC0 */ PauseStatus m_status;
};
CHECK_SIZEOF_GC(folderPause, 0xCC);
CHECK_SIZEOF_PS2(folderPause, 0xC8);

#endif
