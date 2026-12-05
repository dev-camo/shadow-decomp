#ifndef GAME_FOLDERSTORYROUTE_H
#define GAME_FOLDERSTORYROUTE_H

#include <dolphin/types.h>
#include "Game/CSD/csdmProject.h"
#include "Game/UnkObject_800BADE8.h"
#include "Game/UnkObject_801AC1B4.h"
#include "Game/UnkSceneMotions_8003DD20.h"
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
     * (fn_8003D914) returned true. */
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
    /* 0x008 */ UnkSceneMotions_8003DD20 m_storyRoute;            /* "StoryRoute" */
    /* 0x01C */ UnkSceneMotions_8003DD20 m_iconsBG;               /* "SRIconsBG" */
    /* 0x030 */ UnkSceneMotions_8003DD20 m_icons;                 /* "SRIcons" */
    /* The value of field_0x30 of the object of fn_800BADE8 that the folder last acted on, and
     * the copy of its field_0x34 that the constructor takes (nothing in this file reads the
     * copy). */
    /* 0x044 */ s32 field_0x44;
    /* 0x048 */ UnkPair_800BADE8 field_0x48;
    /* 0x050 */ UnkObject_801AC1B4 field_0x50;
};
CHECK_SIZEOF(folderStoryRoute, 0x150);

#endif
