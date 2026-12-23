#ifndef GAME_UNKMANAGER_80044254_H
#define GAME_UNKMANAGER_80044254_H

#include <dolphin/types.h>
#include "Game/Singleton.h"
#include "Game/Task.h"
#include "layout_check.h"
#include "rw/rwcore.h"

/* The screen fade (placeholder name; the class has no RTTI and its name is unknown). It covers the
 * screen with ten 64x480 triangle strips in m_color, drawn with an alpha of 255 * m_alpha, and
 * can draw the "logo" texture of FadeLogo.txd over a black fade. Game/Fade.cpp defines it and its
 * two tasks, SonicteamUSA::System::Fade::FadeTask and FadeDrawTask, which update and draw it.
 * Member and method names are inferred from the code. */
class UnkManager_80044254 {
  public:
    /* What the fade is doing (names inferred). An enum: m_state takes four bytes here and one byte
     * in the PS2 release (SLUS-21261), where Update reads it at 0x465C64. */
    enum State {
        STATE_CLEAR = 0,
        STATE_COVERED = 1,
        STATE_FADING_IN = 2,
        STATE_FADING_OUT = 3,
    };

    UnkManager_80044254();
    ~UnkManager_80044254();

    /* Copies color (its alpha byte is not used) and recolours the strips (USA (GUPE8P)
     * 0x800445D0). */
    void SetColor(const RwRGBA *color);
    /* Sets m_alpha and recolours the strips. 0.0f makes the fade clear and 1.0f covered; another
     * value leaves m_state as it is (USA 0x80044648). */
    void SetAlpha(float alpha);
    /* Starts raising m_alpha to target and stores showLogo. With fromCurrent set it does nothing
     * more while the fade is covered or fading out and otherwise starts from the current alpha;
     * without it the fade restarts from 0.0f (USA 0x800446D0). */
    void FadeOut(float target, BOOL showLogo, BOOL fromCurrent);
    /* Starts lowering m_alpha to target and clears m_showLogo. With fromCurrent set it does
     * nothing more while the fade is clear or fading in; without it the fade restarts from 1.0f
     * (USA 0x800447B8). */
    void FadeIn(float target, BOOL fromCurrent);
    /* Draws the strips, then the logo while m_logoAlpha is above 0 and m_color is black
     * (USA 0x800448A0). */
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
     * Only Game/Fade.cpp calls this function and LoadLogo. The compiler expands every call of
     * them, and the linker removed the two functions. The Xbox release (NA) has them at 0x19880
     * and 0x19940, and the PS2 release has LoadLogo at 0x464B90. */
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
CHECK_SIZEOF(UnkManager_80044254, 0x448);

/* The accessor's copy that the link keeps is the one in Game/Fade.cpp (USA 0x80044254). */
typedef Sonicteam::System::Singleton<UnkManager_80044254,
                                     Sonicteam::System::CreateStatic<UnkManager_80044254> >
    UnkManagerSingleton_80044254;

extern "C" {
/* Does nothing (USA 0x80044148); GameSystem calls it when it shuts down. */
void fn_80044148(void);
/* Creates the fade, a FadeTask under updateParent and a FadeDrawTask under drawParent (USA
 * 0x8004414C; parameter names inferred). */
void fn_8004414C(Task *updateParent, Task *drawParent);
}

/* Functions through which most of the game uses the fade (placeholder names); the others call its
 * members. All five are inline: the PS2 release expands them in their callers, and the only copy of
 * each here stands behind the first function that calls it. */
extern "C" {
/* Returns what the fade is doing (USA 0x80044E10, in Game/Fade.cpp). */
inline UnkManager_80044254::State fn_80044E10(void) {
    return UnkManagerSingleton_80044254::Instance()->GetState();
}

/* Calls FadeIn (USA 0x80173834, in Game/TPjsEventActionManager.cpp). The float and the integer
 * arrive in different registers, so the code does not show which parameter comes first; the same
 * holds for fn_80173878. */
inline void fn_80173834(float target, BOOL fromCurrent) {
    UnkManagerSingleton_80044254::Instance()->FadeIn(target, fromCurrent);
}

/* Calls FadeOut (USA 0x80173878, in Game/TPjsEventActionManager.cpp). */
inline void fn_80173878(float target, BOOL showLogo, BOOL fromCurrent) {
    UnkManagerSingleton_80044254::Instance()->FadeOut(target, showLogo, fromCurrent);
}

/* Calls SetColor (USA 0x80204874, in Game/StageActionDeadAction.cpp). */
inline void fn_80204874(const RwRGBA *color) {
    UnkManagerSingleton_80044254::Instance()->SetColor(color);
}

/* Calls SetDuration (USA 0x802051F8, in Game/StageActionGoalAction.cpp). */
inline void fn_802051F8(float duration) {
    UnkManagerSingleton_80044254::Instance()->SetDuration(duration);
}
}

#endif
