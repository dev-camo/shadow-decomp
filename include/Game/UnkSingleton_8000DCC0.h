#ifndef GAME_UNKSINGLETON_8000DCC0_H
#define GAME_UNKSINGLETON_8000DCC0_H

#include <dolphin/types.h>
#include "Game/CameraScreen.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include "rw/rwcore.h"
#include <vector>

/* The object that fn_8000DCC0 returns: a static object (at 0x8056EE5C in the USA release) that the
 * function constructs and registers for destruction on first use (behaviour inferred, as for
 * the camera manager). The original class is unknown. */
class UnkSingleton_8000DCC0 {
  public:
    UnkSingleton_8000DCC0();
    ~UnkSingleton_8000DCC0();
    /* Replaces the screens with five new CameraScreen objects, one per screen index (behaviour
     * from its body). */
    void fn_80271DB0();
    /* Releases the RenderWare camera, its frame and the rasters that fn_802717C0 created, if
     * there is a camera (the constructor's failure path and the destructor share this code; an
     * inline function, name inferred). */
    inline void ReleaseCamera();
    /* Creates the RenderWare camera at field_0x0 when there is none: a frame, a camera raster and
     * a Z raster of g_screenSize_805F0160's size (also kept at field_0x10 and field_0xC, the
     * camera raster at field_0x4 and field_0x8), the view window lbl_805F0158 and the near and far
     * planes 1 and 30000. If the frame or a raster is missing it releases what it created and
     * leaves field_0x0 null (behaviour from its body). */
    void fn_802717C0();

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
     * "CameraMatrix->Set2D") and fn_8027195C otherwise (names not established). fn_80271A68 selects
     * screen 0, saves the camera frame's matrix and view window in field_0x38 and field_0x30 and
     * sets the full-screen view window lbl_805F0158 unless it is already (nearly) set;
     * fn_8027195C restores the saved matrix and, when it differs, the saved view window (behaviour
     * from their bodies). The camera and its frame must exist. */
    void fn_8027195C();
    void fn_80271A68();

    /* A RenderWare camera: TFogSet passes it to the camera's near and far plane setters
     * (fn_80485550 and fn_8048560C) and stores its fog distance at 0x88. */
    /* 0x00 */ RwCamera *field_0x0;
    /* Main/parent frame and Z rasters used by CameraScreen (offsets 0x04..0x0C). */
    /* 0x04 */ RwRaster *field_0x4;
    /* 0x08 */ RwRaster *field_0x8;
    /* 0x0C */ RwRaster *field_0xC;
    /* A raster whose width and height TMovieManager::UploadFrame uses as the screen size of the
     * movie quad (meaning otherwise unknown). */
    /* 0x10 */ RwRaster *field_0x10;
    /* The screens of the split-screen table, by index (fn_80271D28 applies one). */
    /* 0x14 */ std::vector<boost::shared_ptr<SonicteamUSA::System::Camera::CameraScreen> >
        m_screens;
    /* The split mode (fn_80271D84 stores it, fn_80271D8C maps it to screen indices). */
    /* 0x20 */ s32 field_0x20;
    /* The view angles that fn_80271BA8 last set the camera's view window from. */
    /* 0x24 */ Fn8040Vector2 field_0x24;
    /* 0x2C */ u8 field_0x2C[0x30 - 0x2C];
    /* The view window saved by fn_80271A68. */
    /* 0x30 */ Fn8040Vector2 field_0x30;
    /* The camera frame's matrix saved by fn_80271A68. */
    /* 0x38 */ Fn8040Matrix34 field_0x38;
    /* 0x68 */ u8 field_0x68[0x6C - 0x68];
};
CHECK_OFFSETOF(UnkSingleton_8000DCC0, field_0x10, 0x10);
CHECK_OFFSETOF(UnkSingleton_8000DCC0, m_screens, 0x14);
CHECK_OFFSETOF(UnkSingleton_8000DCC0, field_0x20, 0x20);
CHECK_OFFSETOF(UnkSingleton_8000DCC0, field_0x24, 0x24);
CHECK_OFFSETOF(UnkSingleton_8000DCC0, field_0x30, 0x30);
CHECK_OFFSETOF(UnkSingleton_8000DCC0, field_0x38, 0x38);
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
int fn_80271D8C(const UnkSingleton_8000DCC0 *singleton, int index);
}

#endif
