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
    UnkManager_80044254();
    ~UnkManager_80044254();

    /* Copies color (its alpha byte is not used) and recolours the strips (USA (GUPE8P)
     * 0x800445D0). */
    void SetColor(const RwRGBA *color);
    /* Sets m_alpha; sets m_state to 0 for 0.0f and to 1 for 1.0f, otherwise leaves it; recolours
     * the strips (USA 0x80044648). */
    void SetAlpha(float alpha);
    /* Starts raising m_alpha to target (state 3) and stores showLogo. With fromCurrent set it
     * does nothing more while the fade is in state 1 or 3 and otherwise starts from the current
     * alpha; without it the fade restarts from 0.0f (USA 0x800446D0). */
    void FadeOut(float target, BOOL showLogo, BOOL fromCurrent);
    /* Starts lowering m_alpha to target (state 2) and clears m_showLogo. With fromCurrent set it
     * does nothing more while the fade is in state 0 or 2; without it the fade restarts from 1.0f
     * (USA 0x800447B8). */
    void FadeIn(float target, BOOL fromCurrent);
    /* Draws the strips, then the logo while m_logoAlpha is above 0 and m_color is black
     * (USA 0x800448A0). */
    void Draw();
    /* Moves m_alpha by dt * m_rate towards m_target and the logo's alpha by 5 * dt (USA
     * 0x80044AD8). */
    void Update(float dt);
    /* Gives every strip vertex the colour of m_color and an alpha of 255 * m_alpha (name
     * inferred). Defined in Game/Fade.cpp, the only file that calls it, and inlined there. */
    inline void UpdateVertexColors();
    /* Reads FadeLogo.txd and keeps its "logo" texture's raster in m_logoRaster (name inferred).
     * Defined in Game/Fade.cpp and inlined into the constructor. */
    inline void LoadLogo();

    /* 255.0f, which scales m_alpha and m_logoAlpha to a vertex alpha (name inferred; defined at
     * the end of Game/Fade.cpp). */
    static const float s_colorScale;

    /* 0x000 */ float m_alpha;    /* 0.0f: clear, 1.0f: covered */
    /* 0x004 */ float m_duration; /* seconds for a whole fade; set with m_rate by fn_802051F8 */
    /* 0x008 */ float m_rate;     /* 1.0f / m_duration */
    /* 0x00C */ float m_target;   /* the alpha a fade stops at; not set by the constructor */
    /* 0x010 */ RwRGBA m_color;
    /* 0x014 */ s32 m_state; /* 0: clear, 1: covered, 2: fading in, 3: fading out */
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

/* Returns the fade's m_state (USA 0x80044E10). */
extern "C" inline s32 fn_80044E10(void) {
    return UnkManagerSingleton_80044254::Instance()->m_state;
}

#endif
