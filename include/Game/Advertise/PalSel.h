#ifndef GAME_ADVERTISE_PALSEL_H
#define GAME_ADVERTISE_PALSEL_H

#include "layout_check.h"
#include "rw/rwcore.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Returns non-zero when the PAL (GUPP8P) selection screen, PalSel, ended with 50 Hz (behaviour
 * from its body and the screen's; name inferred). That is also the result without a choice: when
 * the screen cannot be allocated, or when its textures cannot be loaded and the initial selection
 * (50 Hz unless EURGB60 mode was set) stands. USA (GUPE8P) and Japan (GUPJ8P) have no such screen,
 * so it returns 0 there. The int type is provisional: its callers only test whether the result is
 * 0. */
int IsPal50Hz(void);

#ifdef __cplusplus
}

/* Parameters passed to PalSel::Execute (name inferred; the PAL caller in RsFramework.cpp fills it
 * in on a PAL TV after opening the engine). */
struct PalSelParams {
    /* The parameters the engine was opened with; the screen reopens it with them. */
    /* 0x0 */ RwEngineOpenParams *openParams;
    /* The video mode indices to reopen the engine in for 50 Hz and 60 Hz (the caller passes 0 and
     * 1). */
    /* 0x4 */ int mode50Hz;
    /* 0x8 */ int mode60Hz;
    /* An index into the screen's texture dictionary suffixes ("En", "En", "Fr", "Sp", "Ge", "It"),
     * which the caller looks up from OSGetLanguage. It is not checked. */
    /* 0xC */ int language;
};
CHECK_SIZEOF(PalSelParams, 0x10);

/* The PAL (GUPP8P) 50/60 Hz selection screen (class and file name inferred from its texture path
 * "palSel/PalSel%s.txd"). Only PAL builds this class; USA and Japan keep only IsPal50Hz. Not
 * virtual. Method, enum and member names are inferred from behaviour. */
class PalSel {
  public:
    enum Selection { SELECTION_60HZ = 0, SELECTION_50HZ = 1, SELECTION_TEST = 2 };

    enum State {
        STATE_MENU = 0,
        STATE_TEST = 1,
        STATE_RESULT = 2,
        /* Only entered when 60 Hz was chosen and the screen has faded out; for 50 Hz, Update
         * returns FALSE and leaves m_state unchanged. */
        STATE_DONE = 3
    };

    enum FadeState { FADE_IN = 0, FADE_HOLD = 1, FADE_OUT = 2 };

    /* Runs the screen, then stores Run's result (whether 50 Hz is selected) for IsPal50Hz. When
     * the screen cannot be allocated, the flag is set as for 50 Hz without running it. */
    static void Execute(const PalSelParams *params);

    PalSel(const PalSelParams *params);
    ~PalSel();

    BOOL Run();
    BOOL Load();
    void Release();
    void DestroyTexture();
    void SwitchVideoMode(int mode, BOOL standard);
    BOOL Update();
    void DrawFade();
    void DrawQuad(const RwRect *screen, const RwRGBA *color, const RwRect *uv, RwRaster *raster);
    void DrawMenu();
    void DrawMenuEntry(int index, RwRaster *raster);
    void DrawTest();
    void DrawResult();
    void ReadTextureFile();
    BOOL ReadTextures();
    void CreateRaster();

    /* 0x00 */ PalSelParams m_params;
    /* The highlighted entry (Selection: 60 Hz, 50 Hz, or 60 Hz test). */
    /* 0x10 */ int m_selection;
    /* Current screen phase (State). */
    /* 0x14 */ State m_state;
    /* Current fade phase (FadeState). */
    /* 0x18 */ FadeState m_fade;
    /* The frames counted in the current fade or state. */
    /* 0x1C */ int m_timer;
    /* The texture dictionary file read into memory (RwMalloc). */
    /* 0x20 */ RwMemory m_txd;
    /* 0x28 */ RwTexture *m_texture;
    /* 0x2C */ RwCamera *m_camera;
    /* 0x30 */ RwRaster *m_raster;
    /* 0x34 */ RwVideoMode m_videoMode;
    /* 0x4C */ RwRGBA m_white;
    /* 0x50 */ RwRGBA m_gray;

  private:
    /* Copying is disabled (inferred; no copy is found): the destructor releases the objects. */
    PalSel(const PalSel &);
    PalSel &operator=(const PalSel &);
};
CHECK_SIZEOF(PalSel, 0x54);
#endif

#endif
