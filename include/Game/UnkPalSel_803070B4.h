#ifndef GAME_UNKPALSEL_803070B4_H
#define GAME_UNKPALSEL_803070B4_H

/* Only PAL (GUPP8P) has this screen. */
#include "rw/rwcore.h"

/* What the screen is run with (placeholder name; the PAL caller at 0x800517D0 fills it in on a
 * PAL TV after opening the engine). */
struct UnkPalSelParams_803070B4 {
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
CHECK_SIZEOF(UnkPalSelParams_803070B4, 0x10);

/* The PAL (GUPP8P) 50/60 Hz selection screen (placeholder name; its textures come from
 * "palSel/PalSel%s.txd"). Not virtual. Method names are inferred from behaviour. */
class UnkPalSel_803070B4 {
  public:
    /* Runs the screen, then stores Run's result (whether 50 Hz is selected) for fn_80305BE8. When
     * the screen cannot be allocated, the flag is set as for 50 Hz without running it. */
    static void Execute(const UnkPalSelParams_803070B4 *params);

    UnkPalSel_803070B4(const UnkPalSelParams_803070B4 *params);
    ~UnkPalSel_803070B4();

    BOOL Run();
    BOOL Load();
    void Release();
    void SwitchVideoMode(int mode, BOOL standard);
    BOOL Update();
    void DrawFade();
    void DrawQuad(const RwRect *screen, const RwRGBA *color, const RwRect *uv, RwRaster *raster);
    void DrawMenu();
    inline void DrawMenuEntry(int index, RwRaster *raster);
    void DrawTest();
    inline void DrawResult();
    inline void ReadTextureFile();
    inline BOOL ReadTextures();
    inline void CreateRaster();

    /* 0x00 */ UnkPalSelParams_803070B4 m_params;
    /* The highlighted entry: 0 for 60 Hz, 1 for 50 Hz, 2 for the 60 Hz test. */
    /* 0x10 */ int m_selection;
    /* 0 while the menu is shown, 1 while the 60 Hz test pattern is shown, 2 while the result of the
     * choice is shown (3 once 60 Hz was chosen and the screen faded out). */
    /* 0x14 */ int m_state;
    /* 0 while fading in, 1 while shown, 2 while fading out. */
    /* 0x18 */ int m_fade;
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
    UnkPalSel_803070B4(const UnkPalSel_803070B4 &);
    UnkPalSel_803070B4 &operator=(const UnkPalSel_803070B4 &);
};
CHECK_SIZEOF(UnkPalSel_803070B4, 0x54);

#endif
