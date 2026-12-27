#ifndef GAME_TPJSEVENTACTIONFADE_H
#define GAME_TPJSEVENTACTIONFADE_H

#include "Game/Task.h"
#include "Game/Render.h"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"
#include "layout_check.h"

/* TPjsEventActionFade (class name from RTTI): a task that the event code creates through
 * TPjsEventActionFade::Create. What it does depends on the kind its constructor receives (behaviour
 * inferred):
 * - kind 1 is a white flash: the constructor fades out to (255, 255, 255, 255) with the duration
 *   1/6 (FadeOut). Once the screen is covered (GetFadeState), Update fades in again (FadeIn), and
 *   once it is clear, it finishes the task.
 * - kind 2 starts to fade out to black: the constructor does the same with the duration 1/12 and
 *   the colour (0, 0, 0, 0), and the first Update finishes the task.
 * - kind 3: the constructor creates a draw layer whose callback, OnDraw, fills the screen
 *   (g_gameState.screenWidth and screenHeight) with the colour (255, 128, 0, 64); Update does
 *   nothing.
 * - any other kind: the constructor does nothing more and the first Update finishes the task.
 * While the file's stop flag is set (Stop), Update finishes a task of any kind but 3 before
 * anything else. The destructor calls ResetFade for every kind but 3. Create (0x228540) and Stop
 * (0x228260) use cdecl in the North American Xbox release (which does not distinguish static
 * members from free functions); member, method and static-member names and placement are
 * inferred. */
class TPjsEventActionFade : public Task {
  public:
    TPjsEventActionFade(Task *parent, int kind);
    virtual ~TPjsEventActionFade();
    virtual void Update(float dt);

    /* The draw layer's callback: when the kind is 3, draws m_rect in the colour (255, 128, 0, 64)
     * with Display2DSquare, without a texture (name inferred). */
    void OnDraw(RednerDrawArgs &args);

    /* Unless the stop flag is set, creates a TPjsEventActionFade of the given kind under the event
     * action manager, when there is one (behaviour inferred from its body). */
    static void Create(int kind);
    /* Sets the stop flag, which makes Create do nothing and Update finish tasks of every kind but
     * 3, then calls ResetFade (behaviour inferred from its body). */
    static void Stop();
    /* Clears the stop flag. */
    static void Allow();
    /* Gives the fade its usual duration, 1.0f, and its usual colour, black (SetFadeDuration,
     * SetFadeColor). */
    static void ResetFade();

    /* s32 (not int) so Update reloads m_kind before the switch, matching the original code. */
    /* 0x28 */ s32 m_kind;
    /* The duration of the fade, in seconds, of the kinds 1 and 2; the other kinds leave it
     * unset. */
    /* 0x2C */ float m_duration;
    /* Kind 1 only: true until the screen is covered, when Update clears it and fades in again. */
    /* 0x30 */ bool m_isFadingOut;
    /* Set only by kind 3. */
    /* 0x34 */ RwRect m_rect;
    /* Kind 3's draw layer; null for the other kinds. */
    /* 0x44 */ boost::shared_ptr<Render> m_layer;
};
CHECK_SIZEOF(TPjsEventActionFade, 0x50);

#endif
