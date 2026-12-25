#ifndef GAME_STAGEACTIONRESULT2PACTION_H
#define GAME_STAGEACTIONRESULT2PACTION_H

#include "Game/StageAction.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class Render;
class RednerDrawArgs;
struct UnkFileRequest_80045044;

namespace Chao {
namespace CSD {
class CProject;
}
} // namespace Chao

namespace StageAction {

class Result2PAction : public IAction {
  public:
    /* Freezes players via fn_800A8D48, locks stage action requests, saves
     * g_gameState.sequence.canSkipEvent, sets UnkManager_80074470::Instance()->field_0x14 = 1,
     * registers OnDraw on layer level 21 (requires UnkLayerManager_80046178::Instance() and its
     * level-21 layer non-null), queues async loads of "csdFiles/2P_Result" texlist and GNCP data
     * (requires UnkFileManager_800371D8::Instance() non-null), and resolves the 2P round outcome
     * from player death states and ring counts (requires UnkManager_80074194::Instance() and
     * UnkManager_80079808::Instance() live, and entries 0 and 1 of fn_80178B5C non-null when
     * neither player is dead).
     *
     * Initial state contract: m_state and m_result are assigned only if both player CharInfo
     * handles (players 0 and 1) lock to non-null, so both players must be live at construction
     * before the first fn_8017458C() update.
     *
     * Async-load ordering and ownership: both LoadAsync requests carry raw `this` in userData, and
     * the constructor clears each result slot (data, size, load-failed flag) immediately after
     * queueing its request. Completions must therefore dispatch asynchronously after that
     * initialization, and must either finish while this action is live or be prevented from
     * dispatching after teardown begins. A rejected request leaves that buffer null with its
     * *LoadFailed flag false, while a null completion leaves that buffer null and sets its
     * *LoadFailed flag; in either case fn_8017458C() keeps waiting for both buffers before creating
     * m_project.
     *
     * Draw-callback lifetime: binds raw `this` to m_layer->m_drawCallback before m_project is
     * zeroed. The render layer must not dispatch OnDraw until construction completes
     * (single-threaded game loop: action creation runs before the frame's render pass). */
    Result2PAction();
    /* Restores g_gameState.sequence.canSkipEvent, resumes players via fn_800A8DFC, deletes
     * m_project, and frees delivered non-null m_texListData and m_projectData buffers via
     * fn_80049B34.
     *
     * Draw-callback teardown: deletes m_project without clearing m_layer->m_drawCallback; m_layer
     * is released when member destructors run afterward (removing the layer entry once its last
     * shared_ptr reference drops). Callers must not dispatch the render layer while
     * ~Result2PAction() is running, and no external owner may retain m_layer past ~Result2PAction()
     * with this callback installed. */
    ~Result2PAction();

    /* Drives the 12-state (0..11) 2P result sequence: creates m_project once both async loads
     * complete, plays "TimeUp"/"Draw"/"Winner" CSD motions, triggers the winner's victory event and
     * voice lines, and requests the next stage action (StageAction::Restart on draw,
     * StageAction::TryAgain on match end, StageAction::End on next round).
     *
     * Preconditions and original timer behavior: requires live sound manager, non-null
     * UnkManager_80074194::Instance(), UnkManager_80074470::Instance(),
     * UnkObject_801723E0::Instance(), live lbl_8051CE88[0] in state 7, and valid "Result"/"TimeUp"
     * scenes in m_project. When both async buffers arrive, both `new CProject()` and
     * `CreateTexList(0x2E525754)` must succeed (both are dereferenced immediately without null
     * checks). State 5 indexes g_gameState.sequence.characters with g_gameState.roundWinner (0 or
     * 1). Every call subtracts g_gameState.frameTime.playFrameTime from m_timer before switching on
     * m_state, so the time-up (state 0) and double-death (state 2) paths read and decrement m_timer
     * before any assignment; only states 4 (initialized to 1.0f in Result2PAction() on
     * single-player death) and 9/10 (initialized to 3.8f in state 7) test m_timer < 0.0f to control
     * a transition. */
    virtual void fn_8017458C(); /* 0x803508EC */

    /* Draws m_project when non-null (name inferred). */
    void OnDraw(RednerDrawArgs &args); /* 0x803508C0 */

    /* Async file-load completion callbacks for m_texListData (fn_80350898) and m_projectData
     * (fn_80350870); require request and request->userData non-null. */
    static void OnTexListLoaded(UnkFileRequest_80045044 *request); /* 0x80350898 */
    static void OnProjectLoaded(UnkFileRequest_80045044 *request); /* 0x80350870 */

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
    /* 0x34 */ s32 m_result;                      /* name inferred; 0=draw, 1=round, 2=match */
    /* 0x38 */ s32 m_state;                       /* name inferred; 0..11 */

  private:
    Result2PAction(const Result2PAction &);
    Result2PAction &operator=(const Result2PAction &);
};
CHECK_SIZEOF(Result2PAction, 0x3C);

} // namespace StageAction

#endif
