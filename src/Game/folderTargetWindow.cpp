/* folderTargetWindow (class name from RTTI): the part of the pause screen with the two target
 * windows. File name inferred from the class. Helper names are inferred. Deferred inlining
 * emits the out-of-line definitions in reverse order. */
#include "Game/folderTargetWindow.h"
#include "Game/Mission.h"
#include "Game/TGameInfomation.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_8006D6A8.h"
#include "boost/shared_ptr.hpp"
#include <cstdio>

using Chao::CSD::CProject;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;

/* How a window's counts are drawn (names inferred). */
struct WindowText {
    /* 0x00 */ int x;
    /* 0x04 */ int y;
    /* 0x08 */ float scaleX;
    /* 0x0C */ float scaleY;
    /* 0x10 */ TGiNumberDisplay::Color colors[4];
    /* 0x50 */ float z; /* passed to TGiNumberDisplay::fn_800BCB2C, which does not read it */
    /* 0x54 */ float spacing;
    /* 0x58 */ int field_0x58; /* 1 in both entries; no code reads it */
};
CHECK_SIZEOF(WindowText, 0x5C);

/* A window's scene, the motions that open and close it and its text (names inferred). */
struct WindowData {
    /* 0x00 */ const char *scene;
    /* 0x04 */ const char *openMotion;
    /* 0x08 */ const char *closeMotion;
    /* 0x0C */ WindowText text;
};
CHECK_SIZEOF(WindowData, 0x68);

static WindowData s_windowData[2] = {
    {
        "TargetDark",
        "DarkOpen",
        "DarkClose",
        {
            24,
            128,
            1.0f,
            1.0f,
            {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
            0.0f,
            -2.7f,
            1,
        },
    },
    {
        "TargetHero",
        "HeroOpen",
        "HeroClose",
        {
            545,
            128,
            1.0f,
            1.0f,
            {{255, 255, 255, 255}, {128, 128, 128, 255}, {64, 64, 64, 255}, {255, 255, 255, 255}},
            0.0f,
            -2.7f,
            1,
        },
    },
};

/* The factor that fn_800BC364 passes to fn_800BC004 for the horizontal digit scale when the
 * mission's fn_8016B238 returns 100 or more (name inferred). */
static float s_narrowScale = 0.8f;

/* The id of each window's mission for fn_800740E4 (name inferred). */
static int s_missionIds[2] = {0, 2};

/* Matching workaround: both callers fetch the mission id before calling
 * UnkManager_8006D6A8::Instance.
 * An inline lookup gives the same temporary in both. Direct subscripts change two words in
 * fn_800BC364 and six in fn_800BC0C0. Revisit if the original table interface is recovered. */
static inline int GetMissionId(int index) {
    return s_missionIds[index];
}

/* Matching workaround: as in the display cleanup loops, the original copies the loop
 * counter's zero into the array offset. Writing the loop in the constructor loads zero twice
 * and changes four words. Revisit if a direct form reproduces the copy. */
inline void folderTargetWindow::ResetWindows() {
    for (int i = 0; i < 2; i++) {
        m_windows[i].scene.fn_8003D9B0();
        m_windows[i].state = 0;
        m_windows[i].field_0x4 = false;
        //! @bug The original leaves field_0x5 unset in storage that operator new does not clear.
        /* Matching workaround: keep the original stores in matching builds. If the mission
         * exists with byte 0x14 still zero and its index is selected, state 0 reads this flag
         * before writing it (USA (GUPE8P) 0x800BC214). Start closed in portable builds.
         * Revisit if an earlier write is found. */
#ifndef SHADOW_MATCHING
        m_windows[i].field_0x5 = false;
#endif
    }
}

folderTargetWindow::folderTargetWindow(CProject *project) {
    fn_800BC4D0(project);
    ResetWindows();
}

folderTargetWindow::~folderTargetWindow() {}

/* Creates the "Root/TargetWindow" scenes and, when that gives a non-null scene list, gives each
 * window the scene that fn_8036F470 returns for the window's scene name (that result is not
 * tested). Then passes lbl_805EE68C and "ad_hpasc1" to the font's fn_800BCEA8, sets the font up
 * for a 64 by 64 texture with 16 by 18 texel glyphs in rows of four, and applies the windows'
 * text settings. The results of fn_800BCEA8 and fn_800BCC54 are not tested: without a matching
 * texture the font has no raster and draws nothing. */
void folderTargetWindow::fn_800BC4D0(CProject *project) {
    m_scenes = project->fn_8036D2FC("Root/TargetWindow", NULL);

    if (m_scenes != RCPtr<CSceneList>(NULL)) {
        for (int i = 0; i < 2; i++) {
            m_windows[i].scene.fn_800BAC10(m_scenes->fn_8036F470(s_windowData[i].scene));
        }
    }

    /* The font borrows the texture and raster from TGameInfomation. */
    m_font.fn_800BCEA8(lbl_805EE68C, "ad_hpasc1");
    m_font.fn_800BCC54(64, 64, 16, 18, 4);
    fn_800BC040();
}

/* Draws "count/total" (meaning inferred) for the window's mission, when it exists, at the window's
 * text position: the results of the mission's fn_8016B240(0) and fn_8016B238. Before drawing it
 * passes s_narrowScale to fn_800BC004 when a second call of fn_8016B238 returns 100 or more, and 1
 * otherwise. index selects the window and is not range-checked (fn_800BBF9C passes 0 or 1). sprintf
 * writes into a 16-byte buffer without a length limit, so the two numbers together must take at
 * most 14 characters. */
void folderTargetWindow::fn_800BC364(int index) {
    int id = GetMissionId(index);
    boost::shared_ptr<Mission::Mission> mission =
        fn_800740E4(UnkManager_8006D6A8::Instance(), id).lock();

    if (mission) {
        char text[16];

        sprintf(text, "%d/%d", mission->fn_8016B240(0), mission->fn_8016B238());

        if (mission->fn_8016B238() >= 100) {
            fn_800BC004(s_narrowScale);
        } else {
            fn_800BC004(1.0f);
        }

        m_font.fn_800BC7BC(text, 0, s_windowData[index].text.x, s_windowData[index].text.y);
    }
}

/* Matching workaround: both transitions compute their own window address. With a signed
 * index or the two calls written directly in the loop, MWCC shares the earlier address and
 * drops three words. Revisit when the original motion interface is known. */
inline void folderTargetWindow::StartMotion(unsigned index, bool open) {
    const WindowData &data = s_windowData[index];
    m_windows[index].scene.fn_8003DA58(open ? data.openMotion : data.closeMotion, 1);
    m_windows[index].state = open ? 1 : 3;
}

/* Matching workaround: the last loop copies the count's zero to the counter. Moving this
 * loop into fn_800BC0C0 changes four words. Declaring i in the for statement changes seven.
 * Revisit if a direct loop matches both the copy and the register order. */
inline bool folderTargetWindow::UpdateScenes() {
    int i;
    int count = 0;

    for (i = 0; i < 2; i++) {
        count += m_windows[i].scene.fn_8003D914(false);
    }

    return count != 0;
}

/* For each window: looks its mission up and updates field_0x5 from it, then, when the mission
 * exists, steps the window's state (a state other than 0 to 3 changes nothing):
 * - 0: updates field_0x4; when field_0x4 and field_0x5 are both set, queues the open motion and
 *   enters state 1;
 * - 1: enters state 2 once fn_8003DBB0 returns true;
 * - 2: updates field_0x4; unless field_0x4 and field_0x5 are both set, queues the close motion
 *   and enters state 3;
 * - 3: enters state 0 once fn_8003DBB0 returns true.
 * field_0x5 becomes true when the mission's word at 0x4 is from 1 to 32, 34 or 35 and false for
 * any other value, but only while the mission's byte at 0x14 is non-zero; without a mission it
 * becomes false. */
/* Matching workaround: keep the mission index local through both comparisons. With default
 * settings MWCC folds it into each test, changing six of 169 words. Reversing the operands
 * leaves two different compares. Disabling dead assignment elimination file-wide changes four
 * words in fn_800BC364. Revisit if the original index accessors or compiler options turn up. */
#pragma opt_dead_assignments off
bool folderTargetWindow::fn_800BC0C0() {
    for (int i = 0; i < 2; i++) {
        Window *window = &m_windows[i];
        int id = GetMissionId(i);
        boost::shared_ptr<Mission::Mission> mission =
            fn_800740E4(UnkManager_8006D6A8::Instance(), id).lock();

        if (mission) {
            if (mission->GetField0x14()) {
                switch (mission->GetField0x4()) {
                case 1:
                case 2:
                case 3:
                case 4:
                case 5:
                case 6:
                case 7:
                case 8:
                case 9:
                case 10:
                case 11:
                case 12:
                case 13:
                case 14:
                case 15:
                case 16:
                case 17:
                case 18:
                case 19:
                case 20:
                case 21:
                case 22:
                case 23:
                case 24:
                case 25:
                case 26:
                case 27:
                case 28:
                case 29:
                case 30:
                case 31:
                case 32:
                case 34:
                case 35:
                    window->field_0x5 = true;
                    break;
                default:
                    window->field_0x5 = false;
                    break;
                }
            }
        } else {
            window->field_0x5 = false;
        }

        if (mission) {
            switch (window->state) {
            case 0: {
                const UnkManager_8006D6A8 *manager = UnkManager_8006D6A8::Instance();
                const int missionIndex = mission->field_0x8;

                if (manager->field_0x20 == missionIndex) {
                    window->field_0x4 = true;
                } else {
                    window->field_0x4 = false;
                }

                if (window->field_0x4 && window->field_0x5) {
                    StartMotion(i, true);
                }
                break;
            }
            case 1:
                if (window->scene.fn_8003DBB0()) {
                    window->state = 2;
                }
                break;
            case 2: {
                const UnkManager_8006D6A8 *manager = UnkManager_8006D6A8::Instance();
                const int missionIndex = mission->field_0x8;

                if (manager->field_0x20 != missionIndex) {
                    window->field_0x4 = false;
                } else {
                    window->field_0x4 = true;
                }

                if (!window->field_0x4 || !window->field_0x5) {
                    StartMotion(i, false);
                }
                break;
            }
            case 3:
                if (window->scene.fn_8003DBB0()) {
                    window->state = 0;
                }
                break;
            }
        }
    }

    return UpdateScenes();
}
#pragma opt_dead_assignments reset

/* Gives the font each window's colours, depth argument, scales and spacing in turn, so the
 * second window's settings are the ones that stay. */
void folderTargetWindow::fn_800BC040() {
    for (int i = 0; i < 2; i++) {
        const WindowText *text = &s_windowData[i].text;

        m_font.fn_800BCB7C(text->colors);
        m_font.fn_800BCB2C(text->z);
        float scaleY = text->scaleY;
        float scaleX = text->scaleX;

        m_font.m_style.scaleX = scaleX;
        m_font.m_style.scaleY = scaleY;
        m_font.m_style.spacing = text->spacing;
    }
}

/* Sets the font's scales from each window's text settings in turn, the horizontal one multiplied
 * by scale, so the second window's values are the ones that stay. */
void folderTargetWindow::fn_800BC004(float scale) {
    for (int i = 0; i < 2; i++) {
        const WindowText *text = &s_windowData[i].text;

        float scaleX = text->scaleX * scale;
        float scaleY = text->scaleY;

        m_font.m_style.scaleX = scaleX;
        m_font.m_style.scaleY = scaleY;
    }
}

/* Draws the counts of each window whose state is 2. The empty cases are kept: with case 2
 * alone the compiler emits a single comparison, where the original has the comparisons of a
 * switch over several states. */
void folderTargetWindow::fn_800BBF9C() {
    for (int i = 0; i < 2; i++) {
        switch (m_windows[i].state) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            fn_800BC364(i);
            break;
        case 3:
            break;
        }
    }
}
