#ifndef GAME_EVENT_TPJSEVENTACTIONFADE_H
#define GAME_EVENT_TPJSEVENTACTIONFADE_H

#include "Game/System/Task.h"
#include "Game/System/Render.h"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"
#include "layout_check.h"

/* TPjsEventActionFade (class name from RTTI): a task that the event code creates through
 * TPjsEventActionFade::Create. What it does depends on the kind its constructor receives (behaviour
 * inferred):
 * - KIND_FLASH, a white flash: the constructor fades out to (255, 255, 255, 255) with the duration
 *   1/6 (FadeOut). Once the screen is covered (GetFadeState), Update fades in again (FadeIn), and
 *   once it is clear, it finishes the task.
 * - KIND_FADE_OUT starts to fade out to black: the constructor does the same with the duration 1/12
 *   and the colour (0, 0, 0, 0), and the first Update finishes the task.
 * - KIND_TINT lays an orange sheet over the picture: the constructor creates a draw layer whose
 *   callback, OnDraw, fills the screen (g_gameState.screenWidth and screenHeight) with the colour
 *   (255, 128, 0, 64); Update does nothing. The events 5403, 6302, 6401 and 8005 use it.
 * - any other kind: the constructor does nothing more and the first Update finishes the task. The
 *   script of event 5022 asks for such a kind, 36.
 * While the file's stop flag is set (Stop), Update finishes a task of any kind but KIND_TINT before
 * anything else. The destructor calls ResetFade for every kind but KIND_TINT. Create (0x228540) and
 * Stop (0x228260) use cdecl in the North American Xbox release (which does not distinguish static
 * members from free functions); member, method and static-member names and placement are
 * inferred. */
class TPjsEventActionFade : public Task {
  public:
    /* The kinds that do something (names inferred). */
    enum Kind { KIND_FLASH = 1, KIND_FADE_OUT = 2, KIND_TINT = 3 };

    TPjsEventActionFade(Task *parent, int kind);
    virtual ~TPjsEventActionFade();
    virtual void Update(float dt);

    /* The draw layer's callback: for KIND_TINT, draws m_rect in the colour (255, 128, 0, 64) with
     * Display2DSquare, without a texture (name inferred). */
    void OnDraw(RednerDrawArgs &args);

    /* Unless the stop flag is set, creates a TPjsEventActionFade of the given kind under the event
     * action manager, when there is one (behaviour inferred from its body). */
    static void Create(int kind);
    /* Sets the stop flag, which makes Create do nothing and Update finish tasks of every kind but
     * KIND_TINT, then calls ResetFade (behaviour inferred from its body). */
    static void Stop();
    /* Clears the stop flag. */
    static void Allow();
    /* Gives the fade its usual duration, 1.0f, and its usual colour, black (SetFadeDuration,
     * SetFadeColor). */
    static void ResetFade();

    /* A Kind. The PS2 release (SLUS-21261) stores a word (0x630840), not the byte that an
     * enumeration takes there. s32 (not int) so Update reloads m_kind before the switch, matching
     * the original code. */
    /* 0x28 */ s32 m_kind;
    /* The duration of the fade, in seconds, for KIND_FLASH and KIND_FADE_OUT; the other kinds leave
     * it unset. */
    /* 0x2C */ float m_duration;
    /* KIND_FLASH only: true until the screen is covered, when Update clears it and fades in
     * again. */
    /* 0x30 */ bool m_isFadingOut;
    /* Set only for KIND_TINT. */
    /* 0x34 */ RwRect m_rect;
    /* KIND_TINT's draw layer; null for the other kinds. */
    /* 0x44 */ boost::shared_ptr<Render> m_layer;
};
CHECK_SIZEOF(TPjsEventActionFade, 0x50);

#endif
