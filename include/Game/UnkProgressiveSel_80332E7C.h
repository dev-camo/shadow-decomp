#ifndef GAME_UNKPROGRESSIVESEL_80332E7C_H
#define GAME_UNKPROGRESSIVESEL_80332E7C_H

/* Only USA (GUPE8P) and Japan (GUPJ8P) have this screen; PAL (GUPP8P) shows UnkPalSel_803070B4
 * instead, and its linker drops this code. */
#include "Game/fn_8040DB6C.h"
#include "layout_check.h"
#include "rw/rwcore.h"

/* The startup screen that asks whether to show the game in progressive mode (placeholder name
 * after Execute's address in USA (GUPE8P); file Game/fn_80332918.cpp). It draws with the disc
 * error screen's font and frame helpers (Game/fn_8032BAE0.h). Not virtual. Method names are
 * inferred from behaviour. */
class UnkProgressiveSel_80332E7C {
  public:
    /* Asks the question when the console is connected by component cable and either progressive
     * mode is already set or B is held on a controller. Skips the question and only reopens the
     * engine in progressive mode after a restart in progressive mode. Then stores whether
     * progressive mode was chosen. */
    static void Execute(RwEngineOpenParams *openParams);

    inline UnkProgressiveSel_80332E7C(RwEngineOpenParams *openParams, BOOL skipQuestion);
    inline ~UnkProgressiveSel_80332E7C();

    /* Shows the question until it fades out, or only switches to progressive mode when the
     * question is skipped. Returns whether progressive mode was chosen. */
    BOOL Run();
    /* Advances the fades and the question by one frame. Returns FALSE when the screen has faded
     * out. */
    BOOL Update();
    /* Copies the input of the first element whose word at 0x28 is 0 into input. Returns whether
     * one was found. */
    static BOOL ReadInput(Fn8040DD24State *input);
    inline void SwitchVideoMode();
    inline void DrawQuestion();
    inline void DrawResult();

    /* The parameters the engine was opened with; the screen reopens it with them. */
    /* 0x00 */ RwEngineOpenParams *m_openParams;
    /* OSGetFontEncode's result, which selects the English (0) or Japanese (1) text. Set by Run
     * before the question is shown. */
    /* 0x04 */ int m_fontEncode;
    /* The highlighted answer: 0 for yes (progressive mode), 1 for no. */
    /* 0x08 */ int m_selection;
    /* 0 while the question is shown, 1 while the result of the choice is shown, 2 once yes was
     * chosen and the screen has faded out. */
    /* 0x0C */ int m_state;
    /* 0 while fading in, 1 while shown, 2 while fading out. */
    /* 0x10 */ int m_fade;
    /* The frames counted in the current fade or state. */
    /* 0x14 */ int m_timer;
    /* The text's opacity, from 0 to 1. */
    /* 0x18 */ float m_alpha;
    /* Set when the question is skipped (see Execute). */
    /* 0x1C */ BOOL m_skipQuestion;
    /* Set while the disc error screen's drawing setup (fn_8032C190) is in place. */
    /* 0x20 */ BOOL m_screenReady;

  private:
    /* 255.0f, which scales m_alpha to a text alpha (name inferred; defined at the end of
     * Game/fn_80332918.cpp). */
    static const float s_colorScale;

    /* Copying is disabled (inferred; no copy is found). */
    UnkProgressiveSel_80332E7C(const UnkProgressiveSel_80332E7C &);
    UnkProgressiveSel_80332E7C &operator=(const UnkProgressiveSel_80332E7C &);
};
CHECK_SIZEOF(UnkProgressiveSel_80332E7C, 0x24);

#endif
