#ifndef GAME_STAGE_STAGEMANAGER_H
#define GAME_STAGE_STAGEMANAGER_H

#include <dolphin/types.h>
#include "Game/Stage/StageEndMode.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class TFogSet;
class TMessageDisp;

namespace StageBase {

/* What a session is. An enumeration in the original too: the constructor stores a word in the
 * GameCube releases (USA (GUPE8P) 0x802D256C) and a single byte in the PS2 release (SLUS-21261,
 * 0x5B9554). The names are inferred; nothing reads the value. */
namespace Kind {
enum Id { RouteDisplay, Stage, Movie, Staffroll };
} // namespace Kind

/* StageBase::Base (class name from RTTI): the base class of the sessions that a stage sequence runs
 * one after the other: StageManager (a stage), StageMovie, StageStaffroll and StageRouteDisplay.
 * Constructor USA 0x802D2560. */
class Base {
  public:
    explicit Base(Kind::Id kind);
    virtual ~Base();
    /* Runs the session for one frame and returns EndMode::Running or, when it has ended, how it has
     * ended. The base class returns EndMode::None. (Name inferred, like RequestExit.) */
    virtual EndMode::Id Update();
    /* Asks the session to end early. The base class does nothing. */
    virtual void RequestExit();

    /* 0x04 */ Kind::Id m_kind; /* name inferred */
};
CHECK_SIZEOF(StageBase::Base, 0x8);

} // namespace StageBase

/* StageManager (class name from RTTI, base StageBase::Base, vtable at USA 0x8052BE04): one stage,
 * from its start to its end. The stage sequences (StageSequence::*::Phase) create it, call Update
 * each frame and RequestExit to leave the stage early. */
class StageManager : public StageBase::Base {
  public:
    /* What Update does next (names inferred). An enumeration in the original too: the value is a
     * word in the GameCube releases (USA (GUPE8P) 0x801786A8) and a single byte in the PS2 release
     * (SLUS-21261, 0x2FBC80). */
    enum State { STATE_INITIALIZE, STATE_START_LOADING, STATE_RUN, STATE_FINALIZE };

    StageManager(s32 stageNumber, bool isEventOnly);
    virtual ~StageManager();
    virtual StageBase::EndMode::Id Update();
    /* Sets the end mode to EndMode::Exit, disables the pause menu and requests an early exit (USA
     * 0x80178784). UpdateStage then requests StageAction::End once the running action allows it. */
    virtual void RequestExit();

    /* The constructor expands allInitialize and the destructor allFinalize. Their names are in the
     * messages that the North American Xbox release prints at the start and the end of each, in the
     * functions at 0x16FEF0 and 0x16FCE0. */
    void allInitialize();
    void allFinalize();

    /* The steps of Update and their helpers. The North American Xbox release names stageInitialize
     * and stageFinalize in the messages of the functions at 0x170850 and 0x170F30; the other names
     * are inferred. They are members because the original passes the manager in r3 to each,
     * including those whose bodies do not use it. */
    bool stageInitialize();
    bool StartLoading();
    bool UpdateStage();
    bool stageFinalize();
    /* Makes stageFinalize the next step. */
    void RequestFinalize();
    bool LoadStageData(bool background);
    /* Releases what StageDataCallback has loaded and kept: the paths. */
    void ReleaseStageData();
    void ReleasePathData();
    void LoadLights();
    void ReleaseLights();

    /* 0x08 */ State m_state;
    /* 0x0C */ bool m_exitRequested; /* Set by RequestExit (name inferred). */
    /* Nothing reads or writes it. The PS2 release has a place for it too: m_exitRequested is at 9
     * there and m_isInitialized at 0x10. */
    /* 0x10 */ s32 field_0x10;
    /* The stage is ready to be played: TStageInitalizeTask sets it when the blocks are loaded and
     * the players are in their places. */
    /* 0x14 */ bool m_isInitialized;
    /* The stage's fog, created by stageInitialize. */
    /* 0x18 */ boost::shared_ptr<TFogSet> m_fogSet;
    /* The stage's messages, or those that LoadStageMessageDisp has loaded in their place. */
    /* 0x20 */ boost::shared_ptr<TMessageDisp> m_messageDisp;
    /* StageDataCallback loads the stage's paths only while it is set. The constructor sets it and
     * nothing clears it. */
    /* 0x28 */ bool m_loadsPathData;
    /* The stage is loaded only as the scene of an event of the story: it is muted, its song does
     * not start, and the player is put far away. */
    /* 0x29 */ bool m_isEventOnly;
};
CHECK_OFFSETOF_GC(StageManager, m_exitRequested, 0x0C);
CHECK_OFFSETOF_GC(StageManager, m_isInitialized, 0x14);
CHECK_OFFSETOF_GC(StageManager, m_fogSet, 0x18);
CHECK_OFFSETOF_GC(StageManager, m_messageDisp, 0x20);
CHECK_OFFSETOF_GC(StageManager, m_loadsPathData, 0x28);
CHECK_SIZEOF_GC(StageManager, 0x2C);
CHECK_SIZEOF_PS2(StageManager, 0x28);

/* The functions through which the rest of the game asks for the running stage (names inferred). */

/* The running stage, or null without one. */
StageManager *GetStageManager();
/* Whether there is a running stage and it is ready to be played (m_isInitialized). */
bool IsStageInitialized();
/* Whether there is a running stage and its archive has been read. */
bool IsStageDataLoaded();
/* The messages of the running stage; an empty pointer without a running stage. */
boost::shared_ptr<TMessageDisp> GetStageMessageDisp();
/* Replaces the messages of the running stage by those called name, or by the stage's own
 * ("stgNNNN") when name is null, gives them to the managers that show messages and returns them. */
boost::shared_ptr<TMessageDisp> LoadStageMessageDisp(const char *name);
/* Closes the MessageManager and releases the messages of the running stage, which must exist. */
void ReleaseStageMessageDisp();

/* StageStaffroll (class name from RTTI, base StageBase::Base, vtable at USA 0x8055F5AC): 0x8-byte
 * credits/staffroll session (constructor USA 0x80353B90). */
class StageStaffroll : public StageBase::Base {
  public:
    StageStaffroll(int arg0, int arg1);
    virtual ~StageStaffroll();
    /* Polls StaffRollTask::IsFinished(); once non-zero, fades out (FadeOut) and returns
     * EndMode::Staffroll when the screen is covered (GetFadeState); otherwise it returns
     * EndMode::Running. */
    virtual StageBase::EndMode::Id Update();
};
CHECK_SIZEOF(StageStaffroll, 0x8);

#endif
