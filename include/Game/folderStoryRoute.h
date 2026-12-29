#ifndef GAME_FOLDERSTORYROUTE_H
#define GAME_FOLDERSTORYROUTE_H

#include <dolphin/types.h>
#include "Game/CSD/csdmProject.h"
#include "Game/TPauseManager.h"
#include "Game/StoryCheck.h"
#include "Game/TPjsSceneTour.h"
#include "layout_check.h"

/* folderStoryRoute (class name from RTTI: the type records of
 * boost::checked_deleter<folderStoryRoute> and of its counted-pointer record in TGiPause's file):
 * the story route chart of the pause screen, which works on the "Root/StoryRoute" scenes of
 * TGiPause's pause project. TGiPause creates it and updates it every frame. The method names are
 * placeholders; the scene members are named after their scenes and the other member names are
 * inferred. */
class folderStoryRoute {
  public:
    folderStoryRoute(Chao::CSD::CProject *project);
    ~folderStoryRoute();

    /* TGiPause's update calls it every frame. Returns whether any of the three scenes' updates
     * (TPjsSceneTour::Update) returned true. */
    bool fn_800BADF0();

  private:
    /* Reconstruction safeguards: the native copy contract is unknown, so copying and assignment
     * are declared private and left undefined. */
    folderStoryRoute(const folderStoryRoute &);
    folderStoryRoute &operator=(const folderStoryRoute &);

    void fn_800BBA1C(Chao::CSD::CProject *project);
    void fn_800BB7A4();
    void fn_800BB3B4();
    void fn_800BAF94();

    /* 0 closed, 1 opening, 2 open, 3 closing (meanings inferred from the motions that
     * fn_800BADF0 queues around each change). */
    /* 0x000 */ int m_state;
    /* 0x004 */ Chao::CSD::RCPtr<Chao::CSD::CSceneList> m_scenes; /* "Root/StoryRoute" */
    /* 0x008 */ TPjsSceneTour m_storyRoute;                       /* "StoryRoute" */
    /* 0x01C */ TPjsSceneTour m_iconsBG;                          /* "SRIconsBG" */
    /* 0x030 */ TPjsSceneTour m_icons;                            /* "SRIcons" */
    /* The TPauseManager's status that the folder last acted on (nothing in this file reads the
     * selections). */
    /* 0x044 */ UnkPauseStatus_800BADE8 m_status;
    /* 0x050 */ SavedataAnalyzer::StoryCheck m_storyCheck;
};
CHECK_SIZEOF(folderStoryRoute, 0x150);

#endif
