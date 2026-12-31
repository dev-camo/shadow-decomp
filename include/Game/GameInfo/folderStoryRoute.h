#ifndef GAME_GAMEINFO_FOLDERSTORYROUTE_H
#define GAME_GAMEINFO_FOLDERSTORYROUTE_H

#include <dolphin/types.h>
#include "Game/CSD/csdmProject.h"
#include "Game/Common/TPauseManager.h"
#include "Game/Common/StoryCheck.h"
#include "Game/Event/TPjsSceneTour.h"
#include "layout_check.h"

/* folderStoryRoute (class name from RTTI: the type records of
 * boost::checked_deleter<folderStoryRoute> and of its counted-pointer record in TGiPause's file):
 * the story route chart of the pause screen, which works on the "Root/StoryRoute" scenes of
 * TGiPause's pause project. TGiPause creates it and updates it every frame. The scene members are
 * named after their scenes; the names of the other members and of the methods are inferred. */
class folderStoryRoute {
  public:
    folderStoryRoute(Chao::CSD::CProject *project);
    ~folderStoryRoute();

    /* TGiPause's update calls it every frame. Returns whether any of the three scenes' updates
     * (TPjsSceneTour::Update) returned true. */
    bool Update();

  private:
    /* Reconstruction safeguards: the native copy contract is unknown, so copying and assignment
     * are declared private and left undefined. */
    folderStoryRoute(const folderStoryRoute &);
    folderStoryRoute &operator=(const folderStoryRoute &);

    void CreateScenes(Chao::CSD::CProject *project);
    void SetupIcons();
    void SetupLines();
    void SetupMarkers();

    /* The values of m_state (names inferred from the motions that Update queues around each
     * change). An enum: the PS2 release (SLUS-21261) loads a single byte (0x45AED4). */
    enum State { STATE_CLOSED, STATE_OPENING, STATE_OPEN, STATE_CLOSING };

    /* 0x000 */ State m_state;
    /* 0x004 */ Chao::CSD::RCPtr<Chao::CSD::CSceneList> m_scenes; /* "Root/StoryRoute" */
    /* 0x008 */ TPjsSceneTour m_storyRoute;                       /* "StoryRoute" */
    /* 0x01C */ TPjsSceneTour m_iconsBG;                          /* "SRIconsBG" */
    /* 0x030 */ TPjsSceneTour m_icons;                            /* "SRIcons" */
    /* The TPauseManager's status that the folder last acted on (nothing in this file reads the
     * selections). */
    /* 0x044 */ PauseStatus m_status;
    /* 0x050 */ SavedataAnalyzer::StoryCheck m_storyCheck;
};
CHECK_SIZEOF(folderStoryRoute, 0x150);

#endif
