#ifndef GAME_SYSTEM_FADE_H
#define GAME_SYSTEM_FADE_H

#include <dolphin/types.h>
#include "Game/System/Singleton.h"
#include "Game/System/Task.h"
#include "layout_check.h"
#include "rw/rwcore.h"

namespace SonicteamUSA {
namespace System {
namespace Fade {

/* The screen fade. It covers the screen with ten 64x480 triangle strips in m_color, drawn with an
 * alpha of 255 * m_alpha, and can draw the "logo" texture of FadeLogo.txd over a black fade. The
 * name and the namespace are inferred from the fade's two tasks, FadeTask and FadeDrawTask (RTTI,
 * in Fade.cpp), which update and draw it; the names of the functions and members are inferred
 * from their code. */
class FadeManager {
  public:
    /* What the fade is doing (names inferred). An enum: m_state takes four bytes here and one byte
     * in the PS2 release (SLUS-21261), where Update reads it at 0x465C64. */
    enum State { STATE_CLEAR = 0, STATE_COVERED = 1, STATE_FADING_IN = 2, STATE_FADING_OUT = 3 };

    FadeManager();
    ~FadeManager();

    /* Copies color (its alpha byte is not used) and recolours the strips (USA (GUPE8P)
     * 0x800445D0). */
    void SetColor(const RwRGBA *color);
    /* Sets m_alpha and recolours the strips. 0.0f makes the fade clear and 1.0f covered; another
     * value leaves m_state as it is (USA 0x80044648). */
    void SetAlpha(float alpha);
    /* Starts raising m_alpha to target and stores showLogo. With fromCurrent set it does nothing
     * more while the fade is covered or fading out and otherwise starts from the current alpha;
     * without it the fade restarts from 0.0f (USA 0x800446D0). The order of the parameters, here
     * and in FadeIn, is the one in which the North American Xbox release passes them on the stack
     * (0x19C70 and 0x19C20). */
    void FadeOut(BOOL showLogo, BOOL fromCurrent, float target);
    /* Starts lowering m_alpha to target and clears m_showLogo. With fromCurrent set it does nothing
     * more while the fade is clear or fading in; without it the fade restarts from 1.0f (USA
     * 0x800447B8). */
    void FadeIn(BOOL fromCurrent, float target);
    /* Draws the strips, then the logo while m_logoAlpha is above 0 and m_color is black (USA
     * 0x800448A0). */
    void Draw();
    /* Moves m_alpha by dt * m_rate towards m_target and the logo's alpha by 5 * dt (USA
     * 0x80044AD8). */
    void Update(float dt);
    /* Inline accessors (names inferred). The PS2 release has a copy of each, at 0x2D00A0 and
     * 0x4CF950. */
    State GetState() const {
        return m_state;
    }
    void SetDuration(float duration) {
        m_duration = duration;
        m_rate = 1.0f / duration;
    }

    /* Gives every strip vertex the colour of m_color and an alpha of 255 * m_alpha (name inferred).
     * Only Fade.cpp calls this function and LoadLogo. The compiler expands every call of them,
     * and the linker removed the two functions. The Xbox release has them at 0x19880 and 0x19940,
     * and the PS2 release has LoadLogo at 0x464B90. */
    void UpdateVertexColors();
    /* Reads FadeLogo.txd and keeps its "logo" texture's raster in m_logoRaster (name inferred). */
    void LoadLogo();

    /* 0x000 */ float m_alpha;    /* 0.0f: clear, 1.0f: covered */
    /* 0x004 */ float m_duration; /* seconds for a whole fade */
    /* 0x008 */ float m_rate;     /* 1.0f / m_duration */
    /* 0x00C */ float m_target;   /* the alpha a fade stops at; not set by the constructor */
    /* 0x010 */ RwRGBA m_color;
    /* 0x014 */ State m_state;
    /* 0x018 */ RwIm2DVertex m_vertices[40];
    /* Time the screen has stayed covered; the logo shows while it is 0.4f or more. */
    /* 0x3D8 */ float m_logoTimer;
    /* 0x3DC */ float m_logoAlpha;
    /* 0x3E0 */ RwRaster *m_logoRaster;
    /* 0x3E4 */ RwIm2DVertex m_logoVertices[4];
    /* 0x444 */ BOOL m_showLogo;
};
CHECK_SIZEOF_GC(FadeManager, 0x448);
CHECK_SIZEOF_PS2(FadeManager, 0xB40);

} // namespace Fade
} // namespace System
} // namespace SonicteamUSA

/* The accessor's copy that the link keeps is the one in Fade.cpp (USA 0x80044254). */
typedef Sonicteam::System::Singleton<
    SonicteamUSA::System::Fade::FadeManager,
    Sonicteam::System::CreateStatic<SonicteamUSA::System::Fade::FadeManager> >
    FadeManagerSingleton;

/* Creates the fade, a FadeTask under updateParent and a FadeDrawTask under drawParent (USA
 * 0x8004414C; the names of the function and its parameters are inferred). */
void InitializeFade(Task *updateParent, Task *drawParent);
/* Does nothing (USA 0x80044148); GameSystem calls it when it shuts down (name inferred). */
void FinalizeFade();

/* The functions through which most of the game uses the fade (names inferred); the others call the
 * manager's members. All five are inline: the PS2 release expands them in their callers, and the
 * only copy of each here stands behind the first function that calls it. */

/* What the fade is doing (USA 0x80044E10, in Fade.cpp). */
inline SonicteamUSA::System::Fade::FadeManager::State GetFadeState() {
    return FadeManagerSingleton::Instance()->GetState();
}

/* Uncovers the screen (USA 0x80173834, in PjsEventActionManager.cpp). The North American Xbox
 * release has copies of this function and of FadeOut, at 0x171260 and 0x171AF0; the order of their
 * parameters is from there. */
inline void FadeIn(BOOL fromCurrent, float target) {
    FadeManagerSingleton::Instance()->FadeIn(fromCurrent, target);
}

/* Covers the screen (USA 0x80173878, in PjsEventActionManager.cpp). */
inline void FadeOut(BOOL showLogo, BOOL fromCurrent, float target) {
    FadeManagerSingleton::Instance()->FadeOut(showLogo, fromCurrent, target);
}

/* Sets the colour that covers the screen (USA 0x80204874, in StageActionDeadAction.cpp). */
inline void SetFadeColor(const RwRGBA *color) {
    FadeManagerSingleton::Instance()->SetColor(color);
}

/* Sets how many seconds a whole fade takes (USA 0x802051F8, in StageActionGoalAction.cpp). */
inline void SetFadeDuration(float duration) {
    FadeManagerSingleton::Instance()->SetDuration(duration);
}

#endif
