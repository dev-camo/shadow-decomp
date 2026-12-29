/* The startup progressive mode question (class described in Game/ProgressiveSel.h),
 * USA (GUPE8P) 0x80332918-0x80333098 and Japan (GUPJ8P) 0x80332EC8-0x80333648. PAL (GUPP8P)
 * keeps only GetPadEntryState, which other files call; it shows PalSel instead. The file name is
 * inferred after PalSel. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). The texts are Shift-JIS byte escapes in the Japanese entries,
 * shown in UTF-8 comments. */
#include "Game/ProgressiveSel.h"
#include "Game/RsFramework.h"
#include "Game/DiscError.h"
#include "Game/PadManager.h"
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <dolphin/pad.h>
#include <dolphin/si.h>
#include <dolphin/vi.h>

using Sonicteam::System::Peripheral::PadEntry;
using Sonicteam::System::Peripheral::PadState;
using Sonicteam::System::Peripheral::SAMPLE_STATUS_OK;

/* Whether the question ended with progressive mode (name inferred). Execute stores it; no reader
 * is found. */
static BOOL s_isProgressive;

const PadState *GetPadEntryState(const PadEntry *entry) {
    return &entry->state;
}

BOOL ProgressiveSel::ReadInput(PadState *input) {
    BOOL found = FALSE;

    GetPadManager()->Update();
    for (unsigned int i = 0; i < GetPadManager()->GetCount(); i++) {
        PadEntry *entry = GetPadManager()->GetEntry(i);
        if (entry != NULL && entry->status == SAMPLE_STATUS_OK) {
            *input = *GetPadEntryState(entry);
            found = TRUE;
            break;
        }
    }
    return found;
}

/* Matching workaround: an empty destructor. With it, Execute's delete keeps its own null check
 * after Run (as in the original); without one the compiler drops that check. Revisit if the
 * class's real members show what the destructor did. */
inline ProgressiveSel::~ProgressiveSel() {}

inline ProgressiveSel::ProgressiveSel(RwEngineOpenParams *openParams, BOOL skipQuestion) {
    m_openParams = openParams;
    m_selection = SELECTION_YES;
    m_state = STATE_QUESTION;
    m_fade = FADE_IN;
    m_timer = 0;
    m_alpha = 0.0f;
    m_skipQuestion = skipQuestion;
    m_screenReady = FALSE;
}

void ProgressiveSel::Execute(RwEngineOpenParams *openParams) {
    /* Only a component cable can carry progressive video. */
    if (VIGetDTVStatus() == 0) {
        return;
    }

    /* When progressive mode is not set yet, the question is asked only while B is held. The scan
     * stops at the first controller that holds B. A transfer error on a controller scanned before
     * that reads all controllers again, and a B press already seen still counts. */
    if (OSGetProgressiveMode() == OS_PROGRESSIVE_MODE_OFF) {
        BOOL retry;
        BOOL buttonHeld = FALSE;

        do {
            PADStatus status[PAD_MAX_CONTROLLERS];

            retry = FALSE;
            PADRead(status);
            for (int i = 0; i < PAD_MAX_CONTROLLERS; i++) {
                if (status[i].err == PAD_ERR_NONE) {
                    if (status[i].button & PAD_BUTTON_B) {
                        buttonHeld = TRUE;
                        break;
                    }
                } else if (status[i].err != PAD_ERR_NO_CONTROLLER) {
                    retry = TRUE;
                }
            }
            OSYieldThread();
        } while (retry);

        if (!buttonHeld) {
            return;
        }
    }

    BOOL isProgressive = FALSE;
    /* After a restart (reset code bit 31) in progressive mode, the question is not asked
     * again. */
    BOOL restarted = OSGetResetCode() >> 31;
    BOOL skipQuestion = restarted & (OSGetProgressiveMode() == OS_PROGRESSIVE_MODE_ON);
    ProgressiveSel *screen = new ProgressiveSel(openParams, skipQuestion);

    if (screen != NULL) {
        isProgressive = screen->Run();
        delete screen;
    }
    if (isProgressive) {
        s_isProgressive = TRUE;
        return;
    }
    s_isProgressive = FALSE;
}

BOOL ProgressiveSel::Run() {
    if (!m_skipQuestion) {
        m_fontEncode = OSGetFontEncode();
        m_screenReady = TRUE;
        if (InitDiscErrorDisplay()) {
            while (Update()) {
                HandleResetButton(false);
                if (m_state == STATE_QUESTION) {
                    DrawQuestion();
                } else if (m_state == STATE_RESULT) {
                    DrawResult();
                }
            }
        }
        if (m_screenReady) {
            ShutdownDiscErrorDisplay();
            m_screenReady = FALSE;
        }
    } else {
        m_selection = SELECTION_YES;
        SwitchVideoMode();
    }
    if (m_selection == SELECTION_YES) {
        return TRUE;
    }
    return FALSE;
}

BOOL ProgressiveSel::Update() {
    if (m_fade == FADE_IN) {
        if (m_timer++ >= 30) {
            m_fade = FADE_HOLD;
        }
        m_alpha = m_timer / 30.0f;
        m_alpha = m_alpha <= 1.0f ? m_alpha : 1.0f;
    } else if (m_fade == FADE_OUT) {
        m_timer++;
        m_alpha = 1.0f - m_timer / 30.0f;
        m_alpha = m_alpha >= 0.0f ? m_alpha : 0.0f;
        if (m_timer > 31) {
            if (m_selection == SELECTION_YES) {
                m_state = STATE_DONE;
            }
            return FALSE;
        }
    } else if (m_state == STATE_QUESTION) {
        PadState input;
        BOOL timedOut = FALSE;
        BOOL pressed = ReadInput(&input);

        /* After 600 frames without a choice, the highlighted answer is taken. */
        if (++m_timer >= 600) {
            timedOut = TRUE;
        }
        if (pressed || timedOut) {
            if ((input.pressed & (PadState::BUTTON_START | PadState::BUTTON_A)) || timedOut) {
                switch (m_selection) {
                case SELECTION_NO:
                    m_state = STATE_RESULT;
                    OSSetProgressiveMode(OS_PROGRESSIVE_MODE_OFF);
                    break;
                case SELECTION_YES:
                    m_state = STATE_RESULT;
                    OSSetProgressiveMode(OS_PROGRESSIVE_MODE_ON);
                    SwitchVideoMode();
                    break;
                }
                m_timer = 0;
            } else if (input.pressed & PadState::BUTTON_RIGHT) {
                if (m_selection < SELECTION_NO) {
                    m_selection++;
                }
                m_timer = 0;
            } else if (input.pressed & PadState::BUTTON_LEFT) {
                if (m_selection > SELECTION_YES) {
                    m_selection--;
                }
                m_timer = 0;
            }
        }
    } else if (m_state == STATE_RESULT) {
        if (m_timer++ >= 240) {
            m_fade = FADE_OUT;
            m_timer = 0;
        }
    }
    return TRUE;
}

/* Matching workaround: the three functions below are inferred, their names included. Run and Update
 * contain their code, SwitchVideoMode's both of them. No release has a copy; the linker removes
 * those that this file makes. That a function with the constant 255.0f stands behind Update follows
 * from the constant's place in front of Update's own (USA (GUPE8P) 0x805F9F28), because the
 * compiler generates the last function of a file first. Revisit when a release with a copy turns
 * up. */

/* Reopens the engine in the selected video mode, closing and restoring the disc error screen's
 * drawing setup around it when it is in place. */
void ProgressiveSel::SwitchVideoMode() {
    if (m_screenReady) {
        ShutdownDiscErrorDisplay();
    }
    RwEngineStop();
    RwEngineClose();
    RwGameCubeDeviceConfig *display =
        static_cast<RwGameCubeDeviceConfig *>(m_openParams->displayID);
    if (m_selection == SELECTION_YES) {
        display->renderMode = &GXNtsc480Prog;
    } else {
        display->renderMode = &GXNtsc480IntDf;
    }
    RsEventHandler(RS_EVENT_ATTACH_PLUGINS, NULL);
    RwEngineOpen(m_openParams);
    RwEngineStart();
    if (m_screenReady) {
        InitDiscErrorDisplay();
    }
    InstallResetPreRetraceCallback();
    SISetSamplingRate(0);
}

/* Draws the question with the two answers; the highlighted one is yellow. */
void ProgressiveSel::DrawQuestion() {
    const u8 alpha = 255.0f * m_alpha;
    const char *questions[] = {
        "Do you want to display the game in\n"
        "Progressive Mode?",
        /* プログレッシブモードで表示しますか？ */
        "\x83\x76\x83\x8D\x83\x4F\x83\x8C\x83\x62\x83\x56\x83\x75\x83\x82\x81\x5B\x83\x68\x82\xC5"
        "\x95\x5C\x8E\xA6\x82\xB5\x82\xDC\x82\xB7\x82\xA9\x81\x48",
    };
    const char *yes[] = {
        "Yes",
        /* はい */
        "\x82\xCD\x82\xA2",
    };
    const char *no[] = {
        "No",
        /* いいえ */
        "\x82\xA2\x82\xA2\x82\xA6",
    };
    const char *question = questions[m_fontEncode];
    const char *yesText = yes[m_fontEncode];
    const char *noText = no[m_fontEncode];
    u32 white = 0xFFFFFF00 | alpha;
    u32 yellow = 0xFFFF0000 | alpha;
    u32 yesColor;
    u32 noColor;

    InvalidateDiscErrorCache();
    DrawDiscErrorText(question, white, 0, -70);
    if (m_selection == SELECTION_NO) {
        yesColor = white;
        noColor = yellow;
    } else {
        yesColor = yellow;
        noColor = white;
    }
    DrawDiscErrorText(yesText, yesColor, -100, 50);
    DrawDiscErrorText(noText, noColor, 100, 50);
    PresentDiscErrorFrame();
}

/* Draws the mode the screen was set to. */
void ProgressiveSel::DrawResult() {
    const u8 alpha = 255.0f * m_alpha;
    const char *progressive[] = {
        "Screen has been set to\n"
        "Progressive Mode.",
        /* 画面表示モードはプログレッシブモード / にセットされました。 */
        "\x89\xE6\x96\xCA\x95\x5C\x8E\xA6\x83\x82\x81\x5B\x83\x68\x82\xCD\x83\x76\x83\x8D\x83\x4F"
        "\x83\x8C\x83\x62\x83\x56\x83\x75\x83\x82\x81\x5B\x83\x68\n"
        "\x82\xC9\x83\x5A\x83\x62\x83\x67\x82\xB3\x82\xEA\x82\xDC\x82\xB5\x82\xBD\x81\x42",
    };
    const char *interlaced[] = {
        "Progressive Mode has been turned off.",
        /* 画面表示モードはインターレースモード / にセットされました。 */
        "\x89\xE6\x96\xCA\x95\x5C\x8E\xA6\x83\x82\x81\x5B\x83\x68\x82\xCD\x83\x43\x83\x93\x83\x5E"
        "\x81\x5B\x83\x8C\x81\x5B\x83\x58\x83\x82\x81\x5B\x83\x68\n"
        "\x82\xC9\x83\x5A\x83\x62\x83\x67\x82\xB3\x82\xEA\x82\xDC\x82\xB5\x82\xBD\x81\x42",
    };
    u32 white = 0xFFFFFF00 | alpha;
    const char *text;

    InvalidateDiscErrorCache();
    if (m_selection == SELECTION_NO) {
        text = interlaced[m_fontEncode];
    } else {
        text = progressive[m_fontEncode];
    }
    DrawDiscErrorText(text, white, 0, 0);
    PresentDiscErrorFrame();
}
