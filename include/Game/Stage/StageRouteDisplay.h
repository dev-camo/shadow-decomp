#ifndef GAME_STAGE_STAGEROUTEDISPLAY_H
#define GAME_STAGE_STAGEROUTEDISPLAY_H

#include "Game/Stage/StageManager.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Chao {
namespace CSD {
class CProject;
} // namespace CSD
} // namespace Chao

class Render;
struct RednerDrawArgs;

/* StageRouteDisplay (class name from RTTI, base StageBase::Base, vtable at USA 0x8055F560):
 * 0x1C-byte story route display session (constructor USA 0x80352448). */
class StageRouteDisplay : public StageBase::Base {
  public:
    /* m_state values (names inferred from Update and the constructor). */
    enum State { STATE_FADE_IN = 0, STATE_PLAYING = 1, STATE_FADE_OUT = 2 };

    /* Constructs a story route display for the stage with the number stageNumber. When stageNumber
     * >= 700 or (stageNumber % 100) / 10 != 0, leaves m_project null so Update() immediately
     * returns EndMode::Exit. Otherwise acquires a layer in RenderLevel_SpriteFront (requires
     * RenderLevelManager::Instance() and
     * CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_SpriteFront)) non-null),
     * loads "CsdFiles/RouteDisplay" into a new Chao::CSD::CProject (requires live CSD allocator and
     * scenes "IconsBG", "Pics", "Arrows" with their stage/line/cursor nodes), hides all 22 stage
     * picture nodes, cursor, and 45 arrow nodes, then unhides visited stages and arrows along the
     * story's route in the save data (StoryProgress; requires a clearedStageCount of at most 0x17
     * and entries of route that are stages, which GetRecord does not check), positions the cursor
     * on the latest visited stage, calls NowLoading::Hide(), and fades in (FadeIn). Leaves
     * m_elapsedTime uninitialized in matching builds; portable builds zero it. */
    explicit StageRouteDisplay(s32 stageNumber);
    /* Deletes m_project if non-null and releases m_layer. The bound draw callback holds a raw
     * StageRouteDisplay * and must not outlive ~StageRouteDisplay(). */
    virtual ~StageRouteDisplay();
    /* Advances the route display (returns EndMode::Running while active, EndMode::Exit when done):
     * - Returns EndMode::Exit immediately if m_project is null.
     * - Updates m_project and accumulates g_gameState.frameTime.play.time into m_elapsedTime before
     *   the state switch (in matching builds, STATE_FADE_IN reads and adds to the uninitialized
     *   m_elapsedTime before resetting it to 0.0f at fade-in completion; portable builds start from
     *   0.0f; STATE_PLAYING's cursor timing uses the reset value).
     * - STATE_FADE_IN: waits until the screen is clear (GetFadeState), then starts "IconsBG",
     *   "Pics", and "Arrows" at speed 1.0f, resets m_elapsedTime = 0.0f, and enters STATE_PLAYING.
     * - STATE_PLAYING: shows "cursor" in "Pics" once m_elapsedTime > 2.0f; once "Pics", "IconsBG",
     *   and "Arrows" are all paused (m_paused != 0), fades out (FadeOut) and enters STATE_FADE_OUT.
     * - STATE_FADE_OUT: once the screen is covered (GetFadeState), deletes m_project, clears
     *   m_project = 0, and returns EndMode::Exit. */
    virtual StageBase::EndMode::Id Update();

  private:
    void Draw(RednerDrawArgs &args);

    /* 0x08 */ boost::shared_ptr<Render> m_layer; /* name inferred */
    /* 0x10 */ Chao::CSD::CProject *m_project;    /* name inferred */
    /* 0x14 */ float m_elapsedTime;               /* name inferred */
    /* 0x18 */ State m_state;                     /* name inferred */
};
CHECK_SIZEOF(StageRouteDisplay, 0x1C);

#endif
