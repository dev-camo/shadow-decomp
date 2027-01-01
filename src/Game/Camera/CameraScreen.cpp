/* SonicteamUSA::System::Camera::CameraScreen (described in CameraScreen.h), the table of the
 * screens and the functions that read it. USA (GUPE8P) 0x80272BFC-0x802733C4. File name inferred
 * from the class: the North American Xbox release links this part of the folder in alphabetical
 * order, and this one (0x2CC20) stands between CameraRequest.cpp and CameraShake.cpp there.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Camera/CameraScreen.h"
#include "Game/Camera/CameraScreenManager.h"
#include "Game/Math/Geometry.h"
#include "rw/rwcore.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* What the table says about a screen (names inferred). */
struct ScreenInfo {
    ScreenInfo(int userId_, int screenMode_, const Rect<int> &screenRect_,
               const Rect<int> &draw2DRect_, const Vector2 &viewAngleScale_)
        : userId(userId_), screenMode(screenMode_), screenRect(screenRect_),
          draw2DRect(draw2DRect_), viewAngleScale(viewAngleScale_) {}
    ~ScreenInfo() {}

    /* 0x00 */ int userId;
    /* Nothing reads the mode. */
    /* 0x04 */ int screenMode;
    /* 0x08 */ Rect<int> screenRect;
    /* 0x18 */ Rect<int> draw2DRect;
    /* 0x28 */ Vector2 viewAngleScale;
};
CHECK_SIZEOF(ScreenInfo, 0x30);

static const Size<int> s_screenSize = g_screenSize;
static const Size<int> s_draw2DSize = g_screenSize;
/* 1.0714285 is 480/448. */
static const Vector2 s_viewAngleScale(1.0f, 1.0714285f);

/* The screens of the two users in each screen mode. */
static const int s_singleScreens[2] = {ScreenType::Full, ScreenType::None};
static const int s_leftRightScreens[2] = {ScreenType::Left, ScreenType::Right};
static const int s_upperLowerScreens[2] = {ScreenType::Upper, ScreenType::Lower};
static const int *s_userScreens[4] = {s_singleScreens, s_leftRightScreens, s_upperLowerScreens, 0};

/* By ScreenType. */
static ScreenInfo s_screens[5] = {
    ScreenInfo(0, ScreenMode::Single,
               Rect<int>(Point<int>(0, 0), Size<int>(s_screenSize.w, s_screenSize.h)),
               Rect<int>(Point<int>(0, 0), Size<int>(s_draw2DSize.w, s_draw2DSize.h)),
               Vector2(1.0f, 1.0f)),
    ScreenInfo(0, ScreenMode::LeftRight,
               Rect<int>(Point<int>(0, 0), Size<int>(s_screenSize.w / 2, s_screenSize.h)),
               Rect<int>(Point<int>(0, 0), Size<int>(s_draw2DSize.w / 2, s_draw2DSize.h)),
               Vector2(0.5f, 1.0f)),
    ScreenInfo(
        1, ScreenMode::LeftRight,
        Rect<int>(Point<int>(s_screenSize.w / 2, 0), Size<int>(s_screenSize.w / 2, s_screenSize.h)),
        Rect<int>(Point<int>(s_draw2DSize.w / 2, 0), Size<int>(s_draw2DSize.w / 2, s_draw2DSize.h)),
        Vector2(0.5f, 1.0f)),
    ScreenInfo(0, ScreenMode::UpperLower,
               Rect<int>(Point<int>(0, 0), Size<int>(s_screenSize.w, s_screenSize.h / 2)),
               Rect<int>(Point<int>(0, 0), Size<int>(s_draw2DSize.w, s_draw2DSize.h / 2)),
               Vector2(1.0f, 0.5f)),
    ScreenInfo(
        1, ScreenMode::UpperLower,
        Rect<int>(Point<int>(0, s_screenSize.h / 2), Size<int>(s_screenSize.w, s_screenSize.h / 2)),
        Rect<int>(Point<int>(0, s_draw2DSize.h / 2), Size<int>(s_draw2DSize.w, s_draw2DSize.h / 2)),
        Vector2(1.0f, 0.5f)),
};

int GetScreenType(int screenMode, int userId) {
    return s_userScreens[screenMode][userId];
}

int GetScreenUserID(int screenType) {
    return s_screens[screenType].userId;
}

Rect<int> *GetScreenRectangle(int screenType) {
    return &s_screens[screenType].screenRect;
}

Rect<int> *Get2DDrawRectangle(int screenType) {
    return &s_screens[screenType].draw2DRect;
}

/* Stores the rectangle in RenderWare's type. Matching workaround: an inferred inline function (name
 * and signature inferred). CameraScreen's constructor copies the table's whole rectangle before it
 * stores the four values (USA (GUPE8P) 0x80272D2C and 0x80272D3C; the PS2 release (SLUS-21261) does
 * so with a structure copy, 0x54CE64), as for a parameter passed by value. It also calls
 * GetScreenRectangle, which this compiler expands except in the arguments of an inline function
 * whose call is a statement of its own. Written in the constructor itself, or with the parameter by
 * reference, the statements do not match. Revisit if the original function is found. */
static inline void ToRwRect(RwRect *out, Rect<int> rect) {
    out->x = rect.pos.x;
    out->y = rect.pos.y;
    out->w = rect.size.w;
    out->h = rect.size.h;
}

void GetViewAngleScale(Vector2 *scale, int screenType) {
    if (screenType != ScreenType::None) {
        *scale = s_screens[screenType].viewAngleScale;
        scale->x *= s_viewAngleScale.x;
        scale->y *= s_viewAngleScale.y;
        if (screenType != ScreenType::Full) {
            *scale = *scale * 1.25f;
        }
    } else {
        *scale = Vector2(1.0f, 1.0f);
    }
}

CameraScreen::CameraScreen(int screenType)
    : m_screenType(screenType), m_frameBuffer(0), m_zBuffer(0) {
    if (m_screenType != ScreenType::Full) {
        m_frameBuffer = RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERA);
        m_zBuffer = RwRasterCreate(0, 0, 0, rwRASTERTYPEZBUFFER);
        RwRect rect;
        ToRwRect(&rect, *GetScreenRectangle(m_screenType));
        RwRasterSubRaster(m_frameBuffer, CameraScreenManager::Instance()->m_parentFrameBuffer,
                          &rect);
        RwRasterSubRaster(m_zBuffer, CameraScreenManager::Instance()->m_zBuffer, &rect);
    } else {
        m_frameBuffer = CameraScreenManager::Instance()->m_frameBuffer;
        m_zBuffer = CameraScreenManager::Instance()->m_zBuffer;
    }
}

CameraScreen::~CameraScreen() {
    if (m_frameBuffer) {
        if (m_screenType != ScreenType::Full) {
            RwRasterDestroy(m_frameBuffer);
            RwRasterDestroy(m_zBuffer);
        }
        m_frameBuffer = 0;
        m_zBuffer = 0;
    }
}

void CameraScreen::Apply() {
    CameraScreenManager *screenManager = CameraScreenManager::Instance();
    screenManager->m_camera->frameBuffer = m_frameBuffer;
    screenManager->m_camera->zBuffer = m_zBuffer;
}

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA
