#ifndef GAME_STAGE_ACTION_STAGEACTIONRESULT2PACTION_H
#define GAME_STAGE_ACTION_STAGEACTIONRESULT2PACTION_H

#include "Game/Stage/StageAction.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class Render;
class RednerDrawArgs;
struct FileRequest;

namespace Chao {
namespace CSD {
class CProject;
}
} // namespace Chao

namespace StageAction {

class Result2PAction : public IAction {
  public:
    /* 2P round outcome (names inferred from constructor and Update; 4-byte enumeration in GameCube
     * releases, single-byte enumeration in the PS2 release (SLUS-21261): sb at 0x660DC4, lbu at
     * 0x65FA80). */
    enum Result { RESULT_DRAW = 0, RESULT_ROUND_WIN = 1, RESULT_MATCH_WIN = 2 };

    /* 2P result sequence states (names inferred from constructor and Update; 4-byte enumeration in
     * GameCube releases, single-byte enumeration in the PS2 release (SLUS-21261): sb at 0x660DC8
     * and 0x65FA34, lbu at 0x65F974). */
    enum State {
        STATE_PLAY_TIME_UP = 0,
        STATE_WAIT_TIME_UP = 1,
        STATE_PLAY_DRAW = 2,
        STATE_WAIT_DRAW = 3,
        STATE_WAIT_DEATH_DELAY = 4,
        STATE_START_EVENT = 5,
        STATE_WAIT_EVENT_START = 6,
        STATE_WAIT_BLOCK_LOAD = 7,
        STATE_SHOW_RESULT = 8,
        STATE_WAIT_ROUND_RESULT = 9,
        STATE_WAIT_MATCH_RESULT = 10,
        STATE_FINISH = 11
    };

    /* Freezes players via PlayerManager::EndAwake, locks stage action requests
     * (StageActionManager::m_isLocked), saves g_gameState.sequence.canSkipEvent, registers OnDraw
     * on a layer in RenderLevel_SpriteFront (requires RenderLevelManager::Instance() and the layer
     * non-null), queues async loads of "csdFiles/2P_Result" texlist and GNCP data (requires
     * FileManager::Instance() non-null), and resolves the 2P round outcome from player death states
     * and ring counts (requires PlayerManager::Instance() and StageStatus::Instance() live).
     *
     * Initial state contract: m_state and m_result are assigned only if both player CharInfo
     * handles (players 0 and 1) lock to non-null, so both players must be live at construction
     * before the first Update().
     *
     * Async-load ordering and ownership: both LoadAsync requests carry raw `this` in userData, and
     * the constructor clears each result slot (data, size, load-failed flag) immediately after
     * queueing its request. Completions must therefore dispatch asynchronously after that
     * initialization, and must either finish while this action is live or be prevented from
     * dispatching after teardown begins. A rejected request leaves that buffer null with its
     * *LoadFailed flag false, while a null completion leaves that buffer null and sets its
     * *LoadFailed flag; in either case Update() keeps waiting for both buffers before creating
     * m_project.
     *
     * Draw-callback lifetime: binds raw `this` to m_layer->m_drawCallback before m_project is
     * zeroed. The render layer must not dispatch OnDraw until construction completes
     * (single-threaded game loop: action creation runs before the frame's render pass). */
    Result2PAction();
    /* Restores g_gameState.sequence.canSkipEvent, resumes players via PlayerManager::ShowPlayers,
     * deletes m_project, and frees delivered non-null m_texListData and m_projectData buffers via
     * FreeMemory.
     *
     * Draw-callback teardown: deletes m_project without clearing m_layer->m_drawCallback; m_layer
     * is released when member destructors run afterward (removing the layer entry once its last
     * shared_ptr reference drops). Callers must not dispatch the render layer while
     * ~Result2PAction() is running, and no external owner may retain m_layer past ~Result2PAction()
     * with this callback installed. */
    ~Result2PAction();

    /* Drives the 12-state (STATE_PLAY_TIME_UP..STATE_FINISH) 2P result sequence: creates m_project
     * once both async loads complete, plays "TimeUp"/"Draw"/"Winner" CSD motions, triggers the
     * winner's victory event and voice lines, and requests the next stage action
     * (StageAction::Restart on draw, StageAction::TryAgain on match end, StageAction::End on next
     * round).
     *
     * Preconditions and original timer behavior: requires live sound manager, non-null
     * PlayerManager::Instance(), StageActionManager::Instance(), EventControl::Instance(), a live
     * block manager in STATE_WAIT_BLOCK_LOAD, and valid "Result"/"TimeUp" scenes in m_project.
     * When both async buffers arrive, both `new CProject()` and `CreateTexList(0x2E525754)` must
     * succeed (both are dereferenced immediately without null checks). STATE_START_EVENT indexes
     * g_gameState.sequence.characters with g_gameState.roundWinner (0 or 1). Every call subtracts
     * g_gameState.frameTime.play.time from m_timer before switching on m_state, so the time-up
     * (STATE_PLAY_TIME_UP) and double-death (STATE_PLAY_DRAW) paths read and decrement m_timer
     * before any assignment; only STATE_WAIT_DEATH_DELAY (initialized to 1.0f in Result2PAction()
     * on single-player death) and STATE_WAIT_ROUND_RESULT/STATE_WAIT_MATCH_RESULT (initialized to
     * 3.8f in STATE_WAIT_BLOCK_LOAD) test m_timer < 0.0f to control a transition. */
    virtual void Update(); /* 0x803508EC */

    /* Draws m_project when non-null (name inferred). */
    void OnDraw(RednerDrawArgs &args); /* 0x803508C0 */

    /* Async file-load completion callbacks for m_texListData and m_projectData; require request and
     * request->userData non-null. */
    static void OnTexListLoaded(FileRequest *request); /* 0x80350898 */
    static void OnProjectLoaded(FileRequest *request); /* 0x80350870 */

    /* 0x04 */ s32 m_waitFrames;                  /* name inferred */
    /* 0x08 */ bool m_savedCanSkipEvent;          /* name inferred */
    /* 0x0C */ Chao::CSD::CProject *m_project;    /* name inferred */
    /* 0x10 */ boost::shared_ptr<Render> m_layer; /* name inferred */
    /* 0x18 */ f32 m_timer;                       /* name inferred */
    /* 0x1C */ void *m_texListData;               /* name inferred */
    /* 0x20 */ u32 m_texListSize;                 /* name inferred */
    /* 0x24 */ bool m_texListLoadFailed;          /* name inferred */
    /* 0x28 */ void *m_projectData;               /* name inferred */
    /* 0x2C */ u32 m_projectSize;                 /* name inferred */
    /* 0x30 */ bool m_projectLoadFailed;          /* name inferred */
    /* 0x34 */ Result m_result;                   /* name inferred */
    /* 0x38 */ State m_state;                     /* name inferred */

  private:
    Result2PAction(const Result2PAction &);
    Result2PAction &operator=(const Result2PAction &);
};
CHECK_SIZEOF_GC(Result2PAction, 0x3C);
CHECK_SIZEOF_PS2(Result2PAction, 0x34);

} // namespace StageAction

#endif
