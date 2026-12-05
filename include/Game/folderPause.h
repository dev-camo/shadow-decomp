#ifndef GAME_FOLDERPAUSE_H
#define GAME_FOLDERPAUSE_H

#include <dolphin/types.h>
#include "Game/CSD/csdmProject.h"
#include "Game/UnkObject_800BADE8.h"
#include "Game/UnkSceneMotions_8003DD20.h"
#include "layout_check.h"

/* folderPause (class name from RTTI: the type records of boost::checked_deleter<folderPause> and of
 * its counted-pointer record in TGiPause's file): the part of the pause screen with the mission
 * icons, the mission board and the pause text, which works on the "Root/Pause" scenes of
 * TGiPause's pause project. TGiPause creates it, updates it every frame and calls it from its draw
 * callback. The method names are placeholders; the scene members are named after their scenes and
 * the other member names are inferred. */
class folderPause {
  public:
    folderPause(Chao::CSD::CProject *project);
    ~folderPause();

    /* TGiPause's update calls it every frame. Returns whether any of the nine scenes' updates
     * (fn_8003D914) returned true. */
    bool fn_800B9D04();
    /* TGiPause's draw callback calls it after the pause project's Draw. */
    void fn_800B9B2C();

  private:
    /* Reconstruction safeguards: the native copy contract is unknown, so copying and assignment
     * are declared private and left undefined. */
    folderPause(const folderPause &);
    folderPause &operator=(const folderPause &);

    void fn_800BA734(Chao::CSD::CProject *project);
    void fn_800BA1A8();
    void fn_800BA110();
    void fn_800B9FAC();

    /* 0 closed, 1 opening, 2 open, 3 closing (meanings inferred from the motions that
     * fn_800B9D04 queues around each change). */
    /* 0x00 */ int m_state;
    /* Whether opening and closing queue the "SROpen" and "SRClose" motions of m_srText
     * (fn_800BA734 decides it). Whatever its value, m_srText takes the "SRText" scene from the
     * scene list (when there is one), the constructor resets it once, and fn_800B9D04 calls its
     * fn_8003D914(false), which updates the scene while the current motion is running even when
     * nothing is queued. */
    /* 0x04 */ bool field_0x4;
    /* 0x08 */ Chao::CSD::RCPtr<Chao::CSD::CSceneList> m_scenes; /* "Root/Pause" */
    /* 0x0C */ UnkSceneMotions_8003DD20 m_mission;               /* "Mission" */
    /* 0x20 */ UnkSceneMotions_8003DD20 m_iconHero;              /* "MIconHero" */
    /* 0x34 */ UnkSceneMotions_8003DD20 m_iconNormal;            /* "MIconNormal" */
    /* 0x48 */ UnkSceneMotions_8003DD20 m_iconDark;              /* "MIconDark" */
    /* 0x5C */ UnkSceneMotions_8003DD20 m_missionBoard;          /* "Mission_Board" */
    /* 0x70 */ UnkSceneMotions_8003DD20 m_changeMission;         /* "ChangeMission" */
    /* 0x84 */ UnkSceneMotions_8003DD20 m_pause;                 /* "Pause" */
    /* 0x98 */ UnkSceneMotions_8003DD20 m_pauseText;             /* "PauseText" */
    /* 0xAC */ UnkSceneMotions_8003DD20 m_srText;                /* "SRText" */
    /* The values of field_0x30 and field_0x34 of the object of fn_800BADE8 that the folder last
     * acted on. */
    /* 0xC0 */ s32 field_0xC0;
    /* 0xC4 */ UnkPair_800BADE8 field_0xC4;
};
CHECK_SIZEOF(folderPause, 0xCC);

#endif
