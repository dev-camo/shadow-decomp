#ifndef GAME_GAMEINFO_GIGAMEOVER_H
#define GAME_GAMEINFO_GIGAMEOVER_H

#include "Game/System/Task.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Chao {
namespace CSD {
class CProject;
}
} // namespace Chao

class RednerDrawArgs;
class Render;

/* GiGameOver (class name from RTTI): the task of the game-over screen, the CSD project
 * csdFiles/GameOver with its "yes"/"no" choice, which StageAction::TryAgainAction drives through
 * the functions below. It draws through its own draw layer. Method and member names are inferred
 * (OnDraw's signature comes from the RTTI name of its draw callback's binder).
 *
 * The scene "GameOver" plays these motions, one state each (m_state, State values):
 * - STATE_GAMEOVER_OPEN: once "GameoverOpen" has stopped, plays "ContinueOpen". In two-player play
 *   (g_gameState.currentStage.isTwoPlayer set) the constructor starts with "ContinueOpen" and
 *   STATE_CONTINUE_OPEN.
 * - STATE_CONTINUE_OPEN: once that has stopped, plays "Select" (wrapping at its end) and clears
 *   m_busy.
 * - STATE_SELECT: once GiGameOver::Confirm has confirmed the choice, plays "On". For "yes" in
 *   one-player play it plays voice 0x2A (AudioManager::PlaySerif) and sets m_wait to 3.29
 *   (LANGUAGE_JAPANESE) or 1.97 (any other language); for "yes" in two-player play it sets m_wait
 *   to 0. For "no" it leaves m_wait as it is (0 from the constructor).
 * - STATE_CONFIRMED: subtracts dt from m_wait; once m_wait is below 0, plays "ContinueOpen"
 *   backwards from its end.
 * - STATE_CLOSE: once that has stopped, marks the task finished. Each update then colours the four
 *   corners of the chosen node 0xFFFFFFFF and those of the other 0x660000FF; while in STATE_SELECT
 *   it also clears the chosen node's tint and tints the other 0xFFFFFFFF. Last it updates the
 *   project.
 *
 * - How it must be used (from what the functions check and what they do not):
 * - Update checks the project only. It uses the "GameOver" scene and its "yes" and "no" nodes
 *   without a null check, so the project file must hold them; the constructor sets m_state only
 *   when it finds that scene. The scene must also hold readable frame-range entries for the motions
 *   whose start or end Update reads ("ContinueOpen", "Select" and "On"): for a motion it finds in a
 *   version 2 or later scene, GetMotionStart and GetMotionEnd index them directly.
 * - Only one task may exist at a time: the constructor overwrites the single instance without a
 *   check, so it must be created through GiGameOver::Create, which creates none while one exists.
 * - The draw callback holds the raw `this`: the layer must not draw after the task is destroyed.
 * - STATE_CONFIRMED ends only once m_wait falls below 0: that needs positive dt values, and a NaN
 *   dt keeps it waiting for good. */
class GiGameOver : public Task {
  public:
    /* Screen states stored in m_state (names follow the "GameOver" scene's CSD motions; m_state
     * stays s32 because Update increments it and the PS2 release SLUS-21261 stores words at
     * 0x60694C and 0x606968). */
    enum State {
        STATE_GAMEOVER_OPEN = 0,
        STATE_CONTINUE_OPEN = 1,
        STATE_SELECT = 2,
        STATE_CONFIRMED = 3,
        STATE_CLOSE = 4
    };

    /* Records this task as the single instance, loads the project and starts the scenes "GameOver"
     * and "Loop" (when they exist), and draws through a new layer in RenderLevel_OnFade. It
     * requires a live RenderLevelManager::Instance() object and a non-null layer from CreateRender.
     * When the project cannot be allocated, Update marks the task finished. */
    explicit GiGameOver(Task *parent);
    /* Deletes the project and clears the single instance. */
    virtual ~GiGameOver();
    /* Advances the states above. */
    virtual void Update(float dt);

    /* The draw callback: draws the project (when it exists). */
    void OnDraw(RednerDrawArgs &args);

    /* Static screen-control entry points over the single GiGameOver task (s_instance in
     * GiGameOver.cpp); each checks it for null. All five use cdecl in the North American Xbox
     * release (Create 0x288B80, Close 0x2880B0, IsBusy 0x2880D0, SetChoice 0x2880E0, Confirm
     * 0x288100), which does not distinguish static member functions from free functions; names and
     * static-member placement are inferred from their bodies and StageAction::TryAgainAction. */

    /* Returns false when the task exists. Otherwise allocates one under the Scene root and returns
     * true, also when the allocation fails (USA 0x802E3B64). */
    static bool Create();
    /* Marks the task finished and returns true, or returns false without a task (USA 0x802E3B3C).
     */
    static bool Close();
    /* Returns m_busy, or false without a task (USA 0x802E3B20). After a confirmation in
     * STATE_SELECT it stays true until the finished task is destroyed, because the destructor
     * clears the instance. */
    static bool IsBusy();
    /* Stores the choice, true for "yes" (USA 0x802E3B0C). */
    static void SetChoice(bool yes);
    /* Confirms the choice: sets m_confirmed and m_busy (USA 0x802E3AEC). It does so in any state;
     * TryAgainAction calls it only once IsBusy has returned false, which with a task means
     * STATE_SELECT (without one, after a failed allocation, this function does nothing). Called
     * earlier, the start of "Select" clears m_busy again and STATE_SELECT then acts on m_confirmed
     * at once. */
    static void Confirm();

    /* 0x28 */ Chao::CSD::CProject *m_project;
    /* 0x2C */ boost::shared_ptr<Render> m_layer;
    /* 0x34 */ float m_wait;     /* the time left in STATE_CONFIRMED */
    /* 0x38 */ s32 m_state;      /* State values */
    /* 0x3C */ bool m_yes;       /* the choice: true for "yes" */
    /* 0x3D */ bool m_confirmed; /* set by Confirm */
    /* 0x3E */ u8 field_0x3E;    /* not used by this file */
    /* 0x3F */ bool m_busy;      /* true until "Select" starts and again once confirmed */

  private:
    /* Not copyable: a copy would share m_project, which the destructor deletes. */
    GiGameOver(const GiGameOver &);
    GiGameOver &operator=(const GiGameOver &);
};
CHECK_SIZEOF(GiGameOver, 0x40);

#endif
