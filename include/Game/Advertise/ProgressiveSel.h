#ifndef GAME_ADVERTISE_PROGRESSIVESEL_H
#define GAME_ADVERTISE_PROGRESSIVESEL_H

/* Only USA (GUPE8P) and Japan (GUPJ8P) have this screen; PAL (GUPP8P) shows PalSel instead, and
 * its linker drops this code. */
#include "Game/Peripheral/PadState.h"
#include "layout_check.h"
#include "rw/rwcore.h"

/* The startup screen that asks whether to show the game in progressive mode (class and file name
 * inferred after PalSel; file ProgressiveSel.cpp). It draws with the disc error screen's font
 * and frame helpers (DiscError.h). Not virtual. Method, enum and member names are inferred
 * from behaviour. */
class ProgressiveSel {
  public:
    enum Selection { SELECTION_YES = 0, SELECTION_NO = 1 };

    enum State {
        STATE_QUESTION = 0,
        STATE_RESULT = 1,
        /* Only entered when yes was chosen and the screen has faded out; for no, Update returns
         * FALSE and leaves m_state unchanged. */
        STATE_DONE = 2
    };

    enum FadeState { FADE_IN = 0, FADE_HOLD = 1, FADE_OUT = 2 };

    /* Asks the question when the console is connected by component cable and either progressive
     * mode is already set or B is held on a controller. Skips the question and only reopens the
     * engine in progressive mode after a restart in progressive mode. Then stores whether
     * progressive mode was chosen. */
    static void Execute(RwEngineOpenParams *openParams);

    inline ProgressiveSel(RwEngineOpenParams *openParams, BOOL skipQuestion);
    inline ~ProgressiveSel();

    /* Shows the question until it fades out, or only switches to progressive mode when the
     * question is skipped. Returns whether progressive mode was chosen. */
    BOOL Run();
    /* Advances the fades and the question by one frame. Returns FALSE when the screen has faded
     * out. */
    BOOL Update();
    /* Copies the input of the first element whose status is 0 into input. Returns whether one was
     * found. */
    static BOOL ReadInput(Sonicteam::System::Peripheral::PadState *input);
    void SwitchVideoMode();
    void DrawQuestion();
    void DrawResult();

    /* The parameters the engine was opened with; the screen reopens it with them. */
    /* 0x00 */ RwEngineOpenParams *m_openParams;
    /* OSGetFontEncode's result, which selects the English (0) or Japanese (1) text. Set by Run
     * before the question is shown. */
    /* 0x04 */ int m_fontEncode;
    /* The highlighted answer (Selection: yes or no). */
    /* 0x08 */ int m_selection;
    /* Current screen phase (State). */
    /* 0x0C */ State m_state;
    /* Current fade phase (FadeState). */
    /* 0x10 */ FadeState m_fade;
    /* The frames counted in the current fade or state. */
    /* 0x14 */ int m_timer;
    /* The text's opacity, from 0 to 1. */
    /* 0x18 */ float m_alpha;
    /* Set when the question is skipped (see Execute). */
    /* 0x1C */ BOOL m_skipQuestion;
    /* Set while the disc error screen's drawing setup (InitDiscErrorDisplay) is in place. */
    /* 0x20 */ BOOL m_screenReady;

  private:
    /* Copying is disabled (inferred; no copy is found). */
    ProgressiveSel(const ProgressiveSel &);
    ProgressiveSel &operator=(const ProgressiveSel &);
};
CHECK_SIZEOF_GC(ProgressiveSel, 0x24);

#endif
