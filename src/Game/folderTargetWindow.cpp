/* folderTargetWindow (class name from RTTI): the part of the pause screen with the two target
 * windows. File name inferred from the class. Deferred inlining emits the out-of-line definitions
 * in reverse order. */
#include "Game/folderTargetWindow.h"
#include "Game/Mission.h"
#include "Game/TGameInfomation.h"
#include "Game/MissionManager.h"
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

/* The factor that DrawCount passes to SetHorizontalScale for the horizontal digit scale when the
 * mission's GetMaxCount returns 100 or more (name inferred). */
static float s_narrowScale = 0.8f;

/* The type of each window's mission (name inferred). */
static Mission::Type::Id s_missionTypes[2] = {Mission::Type::Dark, Mission::Type::Hero};

/* Matching workaround: both callers fetch the mission's type before calling
 * MissionManager::Instance. An inline lookup in the call gives the same temporary in both. A
 * subscript in the call reads the table after Instance and makes each function one word shorter; a
 * subscript kept in a local changes two words in DrawCount and six in Update. Revisit if the
 * original table interface is recovered. */
static inline Mission::Type::Id GetMissionType(int index) {
    return s_missionTypes[index];
}

/* Matching workaround: as in the display cleanup loops, the original copies the loop
 * counter's zero into the array offset. Writing the loop in the constructor loads zero twice
 * and changes four words. Revisit if a direct form reproduces the copy. */
inline void folderTargetWindow::ResetWindows() {
    for (int i = 0; i < 2; i++) {
        m_windows[i].scene.Stop();
        m_windows[i].state = Window::STATE_CLOSED;
        m_windows[i].isSelected = false;
        //! @bug The original leaves hasTarget unset in storage that operator new does not clear.
        /* Matching workaround: keep the original stores in matching builds. If the mission exists
         * and is selected but has not been in progress yet, Update reads this flag of the closed
         * window before writing it (USA (GUPE8P) 0x800BC214). Portable builds clear it. Revisit if
         * an earlier write is found. */
#ifndef SHADOW_MATCHING
        m_windows[i].hasTarget = false;
#endif
    }
}

folderTargetWindow::folderTargetWindow(CProject *project) {
    CreateScenes(project);
    ResetWindows();
}

folderTargetWindow::~folderTargetWindow() {}

/* Creates the "Root/TargetWindow" scenes and, when that gives a non-null scene list, gives each
 * window the scene that GetScene returns for the window's scene name (that result is not
 * tested). Then passes lbl_805EE68C and "ad_hpasc1" to the font's fn_800BCEA8, sets the font up
 * for a 64 by 64 texture with 16 by 18 texel glyphs in rows of four, and applies the windows'
 * text settings. The results of fn_800BCEA8 and fn_800BCC54 are not tested: without a matching
 * texture the font has no raster and draws nothing. */
void folderTargetWindow::CreateScenes(CProject *project) {
    m_scenes = project->CreateScenes("Root/TargetWindow", NULL);

    if (m_scenes != RCPtr<CSceneList>(NULL)) {
        for (int i = 0; i < 2; i++) {
            m_windows[i].scene.SetScene(m_scenes->GetScene(s_windowData[i].scene));
        }
    }

    /* The font borrows the texture and raster from TGameInfomation. */
    m_font.fn_800BCEA8(lbl_805EE68C, "ad_hpasc1");
    m_font.fn_800BCC54(64, 64, 16, 18, 4);
    SetupFont();
}

/* Draws "count/total" for the window's mission, when it exists, at the window's text position: its
 * GetCount for Mission::Counter::Success and its GetMaxCount. Before drawing it passes
 * s_narrowScale to SetHorizontalScale when GetMaxCount returns 100 or more, and 1 otherwise. index
 * selects the window and is not range-checked (Draw passes 0 or 1). sprintf writes into a 16-byte
 * buffer without a length limit, so the two numbers together must take at most 14 characters. */
void folderTargetWindow::DrawCount(int index) {
    boost::shared_ptr<Mission::Mission> mission =
        MissionManager::Instance()->GetMission(GetMissionType(index)).lock();

    if (mission) {
        char text[16];

        sprintf(text, "%d/%d", mission->GetCount(Mission::Counter::Success),
                mission->GetMaxCount());

        if (mission->GetMaxCount() >= 100) {
            SetHorizontalScale(s_narrowScale);
        } else {
            SetHorizontalScale(1.0f);
        }

        m_font.fn_800BC7BC(text, 0, s_windowData[index].text.x, s_windowData[index].text.y);
    }
}

/* Matching workaround: both transitions compute their own window address. With a signed
 * index or the two calls written directly in the loop, MWCC shares the earlier address and
 * drops three words. Revisit when the original motion interface is known. */
inline void folderTargetWindow::StartMotion(unsigned index, bool open) {
    const WindowData &data = s_windowData[index];
    m_windows[index].scene.AddMotion(open ? data.openMotion : data.closeMotion,
                                     TPjsSceneTour::REPEAT_ONCE);
    m_windows[index].state = open ? Window::STATE_OPENING : Window::STATE_CLOSING;
}

/* Matching workaround: the last loop copies the count's zero to the counter. Moving this loop into
 * Update changes four words. Declaring i in the for statement changes seven. Revisit if a direct
 * loop matches both the copy and the register order. */
inline bool folderTargetWindow::UpdateScenes() {
    int i;
    int count = 0;

    for (i = 0; i < 2; i++) {
        count += m_windows[i].scene.Update(false);
    }

    return count != 0;
}

/* For each window: looks its mission up and updates hasTarget from it, then, when the mission
 * exists, steps the window's state:
 * - STATE_CLOSED: updates isSelected; when isSelected and hasTarget are both set, opens the window
 *   (StartMotion);
 * - STATE_OPENING: enters STATE_OPEN once TPjsSceneTour::IsFinished returns true;
 * - STATE_OPEN: updates isSelected; unless isSelected and hasTarget are both set, closes the
 *   window;
 * - STATE_CLOSING: enters STATE_CLOSED once TPjsSceneTour::IsFinished returns true.
 * hasTarget becomes true when the mission's number is from 1 to 32, 34 or 35 and false for any
 * other, but only while the mission is in progress; without a mission it becomes false. */
bool folderTargetWindow::Update() {
    for (int i = 0; i < 2; i++) {
        Window *window = &m_windows[i];
        boost::shared_ptr<Mission::Mission> mission =
            MissionManager::Instance()->GetMission(GetMissionType(i)).lock();

        if (mission) {
            if (mission->IsInProgress()) {
                switch (mission->GetMissionId()) {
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
                    window->hasTarget = true;
                    break;
                default:
                    window->hasTarget = false;
                    break;
                }
            }
        } else {
            window->hasTarget = false;
        }

        if (mission) {
            switch (window->state) {
            case Window::STATE_CLOSED: {
                const MissionManager *manager = MissionManager::Instance();
                const Mission::Type::Id type = mission->m_type;

                if (manager->m_selected == type) {
                    window->isSelected = true;
                } else {
                    window->isSelected = false;
                }

                if (window->isSelected && window->hasTarget) {
                    StartMotion(i, true);
                }
                break;
            }
            case Window::STATE_OPENING:
                if (window->scene.IsFinished()) {
                    window->state = Window::STATE_OPEN;
                }
                break;
            case Window::STATE_OPEN: {
                const MissionManager *manager = MissionManager::Instance();
                const Mission::Type::Id type = mission->m_type;

                if (manager->m_selected != type) {
                    window->isSelected = false;
                } else {
                    window->isSelected = true;
                }

                if (!window->isSelected || !window->hasTarget) {
                    StartMotion(i, false);
                }
                break;
            }
            case Window::STATE_CLOSING:
                if (window->scene.IsFinished()) {
                    window->state = Window::STATE_CLOSED;
                }
                break;
            }
        }
    }

    return UpdateScenes();
}

/* Gives the font each window's colours, depth argument, scales and spacing in turn, so the
 * second window's settings are the ones that stay. */
void folderTargetWindow::SetupFont() {
    for (int i = 0; i < 2; i++) {
        const WindowText *text = &s_windowData[i].text;

        m_font.fn_800BCB7C(text->colors);
        m_font.fn_800BCB2C(text->z);
        m_font.SetScale(text->scaleX, text->scaleY);
        m_font.SetSpacing(text->spacing);
    }
}

/* Sets the font's scales from each window's text settings in turn, the horizontal one multiplied
 * by scale, so the second window's values are the ones that stay. */
void folderTargetWindow::SetHorizontalScale(float scale) {
    for (int i = 0; i < 2; i++) {
        const WindowText *text = &s_windowData[i].text;

        m_font.SetScale(text->scaleX * scale, text->scaleY);
    }
}

/* Draws the counts of each open window. The two empty cases are the original's: the code changes
 * without either of them, and the PS2 release (SLUS-21261) compares the state with these three
 * values (0x478DE0, 0x478DEC and 0x478DF8). */
void folderTargetWindow::Draw() {
    for (int i = 0; i < 2; i++) {
        switch (m_windows[i].state) {
        case Window::STATE_OPENING:
            break;
        case Window::STATE_OPEN:
            DrawCount(i);
            break;
        case Window::STATE_CLOSING:
            break;
        }
    }
}
