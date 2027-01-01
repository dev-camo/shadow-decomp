#ifndef GAME_SYSTEM_RENDERLEVEL_H
#define GAME_SYSTEM_RENDERLEVEL_H

/* The levels in which a frame is drawn, one after another. Each has a task, whose children draw in
 * it (RenderLevelManager::GetLevel). The enumerators are spelled like the names of these tasks. An
 * enumeration: the PS2 release (SLUS-21261) passes the level as one byte (0x2FBB60). */
enum RenderLevel {
    /* No level (name and value inferred): that byte is sign-extended, and CodeWarrior makes the
     * byte of an enumeration signed only when one of the enumerators is negative. */
    RenderLevel_None = -1,
    RenderLevel_PreRender,
    RenderLevel_OpeqWorld,
    RenderLevel_Opeq,
    RenderLevel_PunchWorld,
    RenderLevel_Punch,
    RenderLevel_TransWorld,
    RenderLevel_Trans,
    RenderLevel_AddWorld,
    RenderLevel_Add,
    RenderLevel_GlareWorld,
    RenderLevel_Glare,
    RenderLevel_PostGlare,
    RenderLevel_Sprite3D,
    RenderLevel_Last,
    RenderLevel_Sprite,
    RenderLevel_OnFade,
    RenderLevel_Gindows,
    RenderLevel_SpriteLast,
    RenderLevel_PostRender,
    /* The three parts of RenderLevel_Sprite. */
    RenderLevel_SpriteBack,
    RenderLevel_SpriteMiddle,
    RenderLevel_SpriteFront,
    RenderLevel_PostEffect,
    RenderLevel_Count
};

/* The tasks that the levels' tasks stand under, spelled like the names of these tasks. An
 * enumeration: the table of the levels in the PS2 release holds it in one byte (0x7E8A3D). */
enum RenderAttach {
    /* Of the levels whose parent the constructor chooses itself (name inferred). */
    RenderAttach_None = -1,
    RenderAttach_Start,
    RenderAttach_Div,
    RenderAttach_Static,
    RenderAttach_End,
    RenderAttach_Count
};

/* The flags of LandManager::SetRenderState (names inferred from what it does with them). */
enum RenderStateFlag {
    RENDER_STATE_LIGHT = 0x1,
    RENDER_STATE_FOG = 0x4,           /* fog, while the land manager has it enabled */
    RENDER_STATE_LINEAR_FILTER = 0x8, /* linear texture filtering */
    RENDER_STATE_NO_CULL = 0x10,      /* draws both sides of a polygon */
    /* One of these selects blending, depth test and alpha test. */
    RENDER_STATE_OPEQ = 0x20, /* not tested: it stands for the states without any other */
    RENDER_STATE_TRANS = 0x40,
    RENDER_STATE_ADD = 0x80,
    RENDER_STATE_INVERT = 0x100, /* source times inverse destination colour */
    RENDER_STATE_SPRITE = 0x400, /* like RENDER_STATE_TRANS, but without depth test */
    RENDER_STATE_PUNCH = 0x800
};

#endif
