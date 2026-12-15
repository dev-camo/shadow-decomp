#ifndef GAME_UNKSINGLETON_8000DCC0_H
#define GAME_UNKSINGLETON_8000DCC0_H

#include <dolphin/types.h>
#include "layout_check.h"

struct RwCamera;
struct RwRaster;

/* The object that fn_8000DCC0 returns: a static object (at 0x8056EE5C in the USA release) that the
 * function constructs and registers for destruction on first use (behaviour inferred, as for
 * the camera manager). The original class is unknown. */
class UnkSingleton_8000DCC0 {
  public:
    UnkSingleton_8000DCC0();
    ~UnkSingleton_8000DCC0();
    void fn_80271DB0();

    /* Returns the int at 0x805F0174 in the USA release without reading the object: the index that
     * fn_80271D28 stores there together with the first word of that record of the table at
     * 0x80584104 (lbl_805F0170). GiHPGaugeEnemyImpl passes it as the index of that table's record
     * (the current screen's, meaning inferred). Its three call sites call it through the object
     * that fn_8000DCC0 returns, so it is declared as a member (inferred). */
    int fn_800623A0();
    /* Returns lbl_805F0170, the entry index fn_8000F654 projects with, without reading the object
     * (USA (GUPE8P) 0x800623A8; declared as a member like fn_800623A0 because every caller passes
     * fn_8000DCC0() in r3). */
    int fn_800623A8();
    /* CameraMatrixChangeFor2D::Update calls fn_80271A68 when m_set2D is set (the task named
     * "CameraMatrix->Set2D") and fn_8027195C otherwise; names and return types not established. */
    void fn_8027195C();
    void fn_80271A68();

    /* A RenderWare camera: TFogSet passes it to the camera's near and far plane setters
     * (fn_80485550 and fn_8048560C) and stores its fog distance at 0x88. */
    /* 0x00 */ RwCamera *field_0x0;
    /* Main/parent frame and Z rasters used by UnkSubRaster_80272CB4 (offsets 0x04..0x0C). */
    /* 0x04 */ RwRaster *field_0x4;
    /* 0x08 */ RwRaster *field_0x8;
    /* 0x0C */ RwRaster *field_0xC;
    /* A raster whose width and height TMovieManager::UploadFrame uses as the screen size of the
     * movie quad (meaning otherwise unknown). */
    /* 0x10 */ RwRaster *field_0x10;
    /* 0x14 */ u8 field_0x14[0x6C - 0x14];
};
CHECK_OFFSETOF(UnkSingleton_8000DCC0, field_0x10, 0x10);
CHECK_SIZEOF(UnkSingleton_8000DCC0, 0x6C);

/* The pointer fn_8000DCC0 caches (placeholder name; USA (GUPE8P) 0x805EDFC8, Japan (GUPJ8P)
 * 0x805EE5C8, PAL (GUPP8P) 0x805EF068; defining file unknown). */
extern UnkSingleton_8000DCC0 *g_unkSingleton_8000DCC0;

extern "C" {
UnkSingleton_8000DCC0 *fn_8000DCC0(void);
/* Configures the active screen/viewport and camera mode on fn_8000DCC0's singleton (behaviour
 * inferred from their bodies and callers in RenderStatic.cpp; fn_80271D84 stores value at
 * offset 0x20 of the singleton). */
void fn_80271BA8(UnkSingleton_8000DCC0 *singleton, s32 mode);
void fn_80271D28(UnkSingleton_8000DCC0 *singleton, s32 index);
void fn_80271D84(UnkSingleton_8000DCC0 *singleton, s32 value);
/* Returns the screen table index for index in the singleton's split mode, the word at 0x20
 * (fn_80272EC0; behaviour from its body). Requires the mode in 0..2 and index in 0..1: the
 * lookup indexes the table without a check, and mode 3's table entry is null. The result is 0..4,
 * or -1 for slot 1 in mode 0, which has no second screen. PJSCamera::CameraModeGeneral passes the
 * result to fn_8000F57C and fn_80272DB0, which writes (1.0, 1.0) for -1. */
int fn_80271D8C(UnkSingleton_8000DCC0 *singleton, int index);
}

#endif
