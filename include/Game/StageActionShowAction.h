#ifndef GAME_STAGEACTIONSHOWACTION_H
#define GAME_STAGEACTIONSHOWACTION_H

#include "Game/StageAction.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class Render;
class RednerDrawArgs;

namespace Chao {
namespace CSD {
class CProject;
}
} // namespace Chao

namespace StageAction {

class ShowAction : public IAction {
  public:
    /* Stops the play (CurrentStage::SetStopped), pauses sound in mode 1 (requires live sound
     * manager), clears g_gameState.splitScreen.screenMode and g_gameState.sequence.canSkipEvent,
     * registers OnDraw on a layer in RenderLevel_SpriteFront (requires
     * RenderLevelManager::Instance() and the layer non-null), loads "CsdFiles/2P_Start", clears
     * g_gameState.displayFlags.isShown[0], and stops BGM via AudioManager::StopBGM.
     *
     * Draw-callback lifetime: binds raw `this` to m_layer->m_drawCallback before m_project is
     * assigned and leaves m_sceneStarted uninitialized until the state-0 fn_8017458C() update sets
     * it to false. The render layer must therefore not dispatch OnDraw until after both
     * construction and the initial state-0 fn_8017458C() update complete (single-threaded game
     * loop: action creation and update run before the frame's render pass). */
    ShowAction();
    /* Resumes sound (requires live sound manager), sets g_gameState.sequence.canSkipEvent, deletes
     * m_project, sets g_gameState.displayFlags.isShown[0], and starts "sng_stg0800.adx" via
     * AudioManager::PlayBGM.
     *
     * Draw-callback teardown: deletes m_project without clearing m_layer->m_drawCallback; m_layer
     * is released when member destructors run afterward (removing the layer entry once its last
     * shared_ptr reference drops). Callers must not dispatch the render layer while ~ShowAction()
     * is running, and no external owner may retain m_layer past ~ShowAction() with this callback
     * installed. */
    ~ShowAction();

    /* Drives the 5-state 2P intro sequence (0..4): plays P1 intro event + "1P" CSD motion, then P2
     * intro event + "2P" CSD motion, then fades in and plays "Start" CSD motion before requesting
     * StageAction::Play. Requires live sound manager, non-null UnkObject_801723E0::Instance() (with
     * non-null field_0x0 immediately after StartEvent in states 0 and 1), non-null m_project,
     * non-null m_project->GetScene("Start") in state 3 when m_sceneStarted is true, and non-null
     * UnkManager_80074470::Instance() in state 4. */
    virtual void fn_8017458C(); /* 0x8034897C */

    /* Draws m_project when m_project is non-null and m_sceneStarted is set (name inferred). */
    void OnDraw(RednerDrawArgs &args); /* 0x8034893C */
    /* Plays the 2P intro voice for player (0 or 1) based on playedRoundCount of
     * g_gameState.sequence and g_gameState.roundWinner (requires live sound manager; name
     * inferred). */
    void PlayIntroVoice(int player); /* 0x8034888C */

    /* 0x04 */ s32 m_state;                       /* name inferred; 0..4 */
    /* 0x08 */ boost::shared_ptr<Render> m_layer; /* name inferred */
    /* 0x10 */ Chao::CSD::CProject *m_project;    /* name inferred */
    /* 0x14 */ bool m_sceneStarted;               /* name inferred */

  private:
    ShowAction(const ShowAction &);
    ShowAction &operator=(const ShowAction &);
};
CHECK_SIZEOF(ShowAction, 0x18);

} // namespace StageAction

#endif
