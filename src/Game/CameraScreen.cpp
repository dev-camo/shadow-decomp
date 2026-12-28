/* SonicteamUSA::System::Camera::CameraScreen (described in Game/CameraScreen.h), the table of the
 * screens and the functions that read it. USA (GUPE8P) 0x80272BFC-0x802733C4. File name inferred
 * from the class: the North American Xbox release links the files of a folder in alphabetical
 * order, and this one (0x2CC20) stands between CameraRequest.cpp and CameraShake.cpp there.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/CameraScreen.h"
#include "Game/UnkScreen_80272E94.h"
#include "Game/CameraScreenManager.h"
#include "Game/Geometry.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

using namespace SonicteamUSA::System::Camera;

struct UnkScreenInfo_80584104 {
    UnkScreenInfo_80584104(int playerIdx, int splitMode, const UnkRect_80272E94<int> &r1,
                           const UnkRect_80272E94<int> &r2, const Vector2 &sc)
        : field_0x0(playerIdx), field_0x4(splitMode), rect1(r1), rect2(r2), scale(sc) {}
    ~UnkScreenInfo_80584104() {}

    /* 0x00 */ int field_0x0;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ UnkRect_80272E94<int> rect1;
    /* 0x18 */ UnkRect_80272E94<int> rect2;
    /* 0x28 */ Vector2 scale;
};
CHECK_SIZEOF(UnkScreenInfo_80584104, 0x30);

static const int s_mode0[2] = {0, -1};
static const int s_mode1[2] = {1, 2};
static const int s_mode2[2] = {3, 4};
static const int *s_screenTable[4] = {s_mode0, s_mode1, s_mode2, 0};

static UnkSize_80272EDC<int> s_screenSize1 = g_screenSize_805F0160;
static UnkSize_80272EDC<int> s_screenSize2 = g_screenSize_805F0160;
static Vector2 s_aspectScale(1.0f, 1.0714285f);

static UnkScreenInfo_80584104 s_screens[5] = {
    UnkScreenInfo_80584104(
        0, 0,
        UnkRect_80272E94<int>(UnkPoint_80272EDC<int>(0, 0),
                              UnkSize_80272EDC<int>(s_screenSize1.w, s_screenSize1.h)),
        UnkRect_80272E94<int>(UnkPoint_80272EDC<int>(0, 0),
                              UnkSize_80272EDC<int>(s_screenSize2.w, s_screenSize2.h)),
        Vector2(1.0f, 1.0f)),
    UnkScreenInfo_80584104(
        0, 1,
        UnkRect_80272E94<int>(UnkPoint_80272EDC<int>(0, 0),
                              UnkSize_80272EDC<int>(s_screenSize1.w / 2, s_screenSize1.h)),
        UnkRect_80272E94<int>(UnkPoint_80272EDC<int>(0, 0),
                              UnkSize_80272EDC<int>(s_screenSize2.w / 2, s_screenSize2.h)),
        Vector2(0.5f, 1.0f)),
    UnkScreenInfo_80584104(
        1, 1,
        UnkRect_80272E94<int>(UnkPoint_80272EDC<int>(s_screenSize1.w / 2, 0),
                              UnkSize_80272EDC<int>(s_screenSize1.w / 2, s_screenSize1.h)),
        UnkRect_80272E94<int>(UnkPoint_80272EDC<int>(s_screenSize2.w / 2, 0),
                              UnkSize_80272EDC<int>(s_screenSize2.w / 2, s_screenSize2.h)),
        Vector2(0.5f, 1.0f)),
    UnkScreenInfo_80584104(
        0, 2,
        UnkRect_80272E94<int>(UnkPoint_80272EDC<int>(0, 0),
                              UnkSize_80272EDC<int>(s_screenSize1.w, s_screenSize1.h / 2)),
        UnkRect_80272E94<int>(UnkPoint_80272EDC<int>(0, 0),
                              UnkSize_80272EDC<int>(s_screenSize2.w, s_screenSize2.h / 2)),
        Vector2(1.0f, 0.5f)),
    UnkScreenInfo_80584104(
        1, 2,
        UnkRect_80272E94<int>(UnkPoint_80272EDC<int>(0, s_screenSize1.h / 2),
                              UnkSize_80272EDC<int>(s_screenSize1.w, s_screenSize1.h / 2)),
        UnkRect_80272E94<int>(UnkPoint_80272EDC<int>(0, s_screenSize2.h / 2),
                              UnkSize_80272EDC<int>(s_screenSize2.w, s_screenSize2.h / 2)),
        Vector2(1.0f, 0.5f)),
};

namespace SonicteamUSA {
namespace System {
namespace Camera {

int GetScreenType(int mode, int userId) {
    return s_screenTable[mode][userId];
}

int GetScreenUserID(int screenType) {
    return s_screens[screenType].field_0x0;
}

UnkRect_80272E94<int> *GetScreenRectangle(int screenType) {
    return &s_screens[screenType].rect1;
}

UnkRect_80272E94<int> *Get2DDrawRectangle(int screenType) {
    return &s_screens[screenType].rect2;
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

/* Stores the rectangle in RenderWare's type. Matching workaround: an inferred inline function (name
 * and signature inferred). CameraScreen's constructor copies the table's whole rectangle before it
 * stores the four values (USA (GUPE8P) 0x80272D2C and 0x80272D3C; the PS2 release (SLUS-21261) does
 * so with a structure copy, 0x54CE64), as for a parameter passed by value. It also calls
 * GetScreenRectangle, which this compiler expands except in the arguments of an inline function
 * whose call is a statement of its own. Written in the constructor itself, or with the parameter by
 * reference, the statements do not match. Revisit if the original function is found. */
static inline void ToRwRect(RwRect *out, UnkRect_80272E94<int> rect) {
    out->x = rect.pos.x;
    out->y = rect.pos.y;
    out->w = rect.size.w;
    out->h = rect.size.h;
}

void fn_80272DB0(Vector2 *out, int screen) {
    if (screen != -1) {
        *out = s_screens[screen].scale;
        out->x *= s_aspectScale.x;
        out->y *= s_aspectScale.y;
        if (screen != 0) {
            *out = *out * 1.25f;
        }
    } else {
        *out = Vector2(1.0f, 1.0f);
    }
}

CameraScreen::CameraScreen(int screen) : m_screen(screen), m_frameBuffer(0), m_zBuffer(0) {
    if (m_screen != 0) {
        m_frameBuffer = RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERA);
        m_zBuffer = RwRasterCreate(0, 0, 0, rwRASTERTYPEZBUFFER);
        RwRect rwRect;
        ToRwRect(&rwRect, *GetScreenRectangle(m_screen));
        RwRasterSubRaster(m_frameBuffer, CameraScreenManager::Instance()->field_0x8, &rwRect);
        RwRasterSubRaster(m_zBuffer, CameraScreenManager::Instance()->field_0xC, &rwRect);
    } else {
        m_frameBuffer = CameraScreenManager::Instance()->field_0x4;
        m_zBuffer = CameraScreenManager::Instance()->field_0xC;
    }
}

CameraScreen::~CameraScreen() {
    if (m_frameBuffer != 0) {
        if (m_screen != 0) {
            RwRasterDestroy(m_frameBuffer);
            RwRasterDestroy(m_zBuffer);
        }
        m_frameBuffer = 0;
        m_zBuffer = 0;
    }
}

void CameraScreen::Apply() {
    CameraScreenManager *mgr = CameraScreenManager::Instance();
    mgr->field_0x0->frameBuffer = m_frameBuffer;
    mgr->field_0x0->zBuffer = m_zBuffer;
}
