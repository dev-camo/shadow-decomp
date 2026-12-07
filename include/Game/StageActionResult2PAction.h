#ifndef GAME_STAGEACTIONRESULT2PACTION_H
#define GAME_STAGEACTIONRESULT2PACTION_H

#include "Game/StageAction.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class UnkLayer_8004DFB0;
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
    /* Freezes players via fn_800A8D48, locks stage action requests, saves lbl_8057D6A0.field_0xD1,
     * sets fn_80074470()->field_0x14 = 1, registers OnDraw on layer level 21 (requires
     * fn_80046178() and its level-21 layer non-null), queues async loads of "csdFiles/2P_Result"
     * texlist and GNCP data (requires fn_800371D8() non-null), and resolves the 2P round outcome
     * from player death states and ring counts (requires fn_80074194() and fn_80079808() live, and
     * entries 0 and 1 of fn_80178B5C non-null when neither player is dead).
     *
     * Draw-callback lifetime: binds raw `this` to m_layer->m_drawCallback before m_project is
     * zeroed, and initializes m_timer only on the single-player-death path (state 4; state 7 also
     * sets m_timer = 3.8f before states 9/10 read it). The render layer must not dispatch OnDraw
     * until construction completes (single-threaded game loop: action creation runs before the
     * frame's render pass). */
    Result2PAction();
    /* Restores lbl_8057D6A0.field_0xD1, resumes players via fn_800A8DFC, deletes m_project, and
     * frees m_texListData and m_projectData via fn_80049B34 when non-null.
     *
     * Draw-callback teardown: deletes m_project without clearing m_layer->m_drawCallback; m_layer
     * is released when member destructors run afterward (removing the layer entry once its last
     * shared_ptr reference drops). Callers must not dispatch the render layer while
     * ~Result2PAction() is running, and no external owner may retain m_layer past
     * ~Result2PAction() with this callback installed. */
    ~Result2PAction();

    /* Drives the 12-state (0..11) 2P result sequence: creates m_project once both async loads
     * complete, plays "TimeUp"/"Draw"/"Winner" CSD motions, triggers the winner's victory event
     * and voice lines, and requests the next stage action (7 on draw, 11 on match end, 16 on next
     * round). Requires live sound manager, non-null fn_80074194(), fn_80074470(), fn_801723E0(),
     * live lbl_8051CE88[0] in state 7, and valid "Result"/"TimeUp" scenes in m_project. */
    virtual void fn_8017458C(); /* 0x803508EC */

    /* Draws m_project when non-null (name inferred). */
    void OnDraw(RednerDrawArgs &args); /* 0x803508C0 */

    /* Async file-load completion callbacks for m_texListData (fn_80350898) and m_projectData
     * (fn_80350870); require request and request->userData non-null. */
    static void OnTexListLoaded(UnkFileRequest_80045044 *request); /* 0x80350898 */
    static void OnProjectLoaded(UnkFileRequest_80045044 *request); /* 0x80350870 */

    /* 0x04 */ s32 m_waitFrames;                             /* name inferred */
    /* 0x08 */ u8 m_savedField0xD1;                          /* name inferred */
    /* 0x0C */ Chao::CSD::CProject *m_project;               /* name inferred */
    /* 0x10 */ boost::shared_ptr<UnkLayer_8004DFB0> m_layer; /* name inferred */
    /* 0x18 */ f32 m_timer;                                  /* name inferred */
    /* 0x1C */ void *m_texListData;                          /* name inferred */
    /* 0x20 */ u32 m_texListSize;                            /* name inferred */
    /* 0x24 */ bool m_texListLoadFailed;                     /* name inferred */
    /* 0x28 */ void *m_projectData;                          /* name inferred */
    /* 0x2C */ u32 m_projectSize;                            /* name inferred */
    /* 0x30 */ bool m_projectLoadFailed;                     /* name inferred */
    /* 0x34 */ s32 m_result; /* name inferred; 0=draw, 1=round, 2=match */
    /* 0x38 */ s32 m_state;  /* name inferred; 0..11 */

  private:
    Result2PAction(const Result2PAction &);
    Result2PAction &operator=(const Result2PAction &);
};
CHECK_SIZEOF(Result2PAction, 0x3C);

} // namespace StageAction

#endif
