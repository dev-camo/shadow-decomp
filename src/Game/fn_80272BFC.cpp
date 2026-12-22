/* Split-screen viewport table and sub-raster helper (USA (GUPE8P) 0x80272BFC..0x802733C4;
 * original file name unknown). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/CameraScreen.h"
#include "Game/UnkScreen_80272E94.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/fn_8040_vector_types.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

using namespace SonicteamUSA::System::Camera;

struct UnkScreenInfo_80584104 {
    UnkScreenInfo_80584104(int playerIdx, int splitMode, const UnkRect_80272E94 &r1,
                           const UnkRect_80272E94 &r2, const Fn8040Vector2 &sc)
        : field_0x0(playerIdx), field_0x4(splitMode), rect1(r1), rect2(r2), scale(sc) {}
    UnkScreenInfo_80584104(const UnkScreenInfo_80584104 &other)
        : field_0x0(other.field_0x0), field_0x4(other.field_0x4), rect1(other.rect1),
          rect2(other.rect2), scale(other.scale) {}
    ~UnkScreenInfo_80584104() {}

    /* 0x00 */ int field_0x0;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ UnkRect_80272E94 rect1;
    /* 0x18 */ UnkRect_80272E94 rect2;
    /* 0x28 */ Fn8040Vector2 scale;
};
CHECK_SIZEOF(UnkScreenInfo_80584104, 0x30);

static const int s_mode0[2] = {0, -1};
static const int s_mode1[2] = {1, 2};
static const int s_mode2[2] = {3, 4};
static const int *s_screenTable[4] = {s_mode0, s_mode1, s_mode2, 0};

static UnkSize_80272EDC s_screenSize1 = g_screenSize_805F0160;
static UnkSize_80272EDC s_screenSize2 = g_screenSize_805F0160;
static Fn8040Vector2 s_aspectScale(1.0f, 1.0714285f);

static UnkScreenInfo_80584104 s_screens[5] = {
    UnkScreenInfo_80584104(0, 0,
                           UnkRect_80272E94(UnkPoint_80272EDC(0, 0),
                                            UnkSize_80272EDC(s_screenSize1.w, s_screenSize1.h)),
                           UnkRect_80272E94(UnkPoint_80272EDC(0, 0),
                                            UnkSize_80272EDC(s_screenSize2.w, s_screenSize2.h)),
                           Fn8040Vector2(1.0f, 1.0f)),
    UnkScreenInfo_80584104(0, 1,
                           UnkRect_80272E94(UnkPoint_80272EDC(0, 0),
                                            UnkSize_80272EDC(s_screenSize1.w / 2, s_screenSize1.h)),
                           UnkRect_80272E94(UnkPoint_80272EDC(0, 0),
                                            UnkSize_80272EDC(s_screenSize2.w / 2, s_screenSize2.h)),
                           Fn8040Vector2(0.5f, 1.0f)),
    UnkScreenInfo_80584104(1, 1,
                           UnkRect_80272E94(UnkPoint_80272EDC(s_screenSize1.w / 2, 0),
                                            UnkSize_80272EDC(s_screenSize1.w / 2, s_screenSize1.h)),
                           UnkRect_80272E94(UnkPoint_80272EDC(s_screenSize2.w / 2, 0),
                                            UnkSize_80272EDC(s_screenSize2.w / 2, s_screenSize2.h)),
                           Fn8040Vector2(0.5f, 1.0f)),
    UnkScreenInfo_80584104(0, 2,
                           UnkRect_80272E94(UnkPoint_80272EDC(0, 0),
                                            UnkSize_80272EDC(s_screenSize1.w, s_screenSize1.h / 2)),
                           UnkRect_80272E94(UnkPoint_80272EDC(0, 0),
                                            UnkSize_80272EDC(s_screenSize2.w, s_screenSize2.h / 2)),
                           Fn8040Vector2(1.0f, 0.5f)),
    UnkScreenInfo_80584104(1, 2,
                           UnkRect_80272E94(UnkPoint_80272EDC(0, s_screenSize1.h / 2),
                                            UnkSize_80272EDC(s_screenSize1.w, s_screenSize1.h / 2)),
                           UnkRect_80272E94(UnkPoint_80272EDC(0, s_screenSize2.h / 2),
                                            UnkSize_80272EDC(s_screenSize2.w, s_screenSize2.h / 2)),
                           Fn8040Vector2(1.0f, 0.5f)),
};

int fn_80272EC0(int mode, int index) {
    return s_screenTable[mode][index];
}

int fn_80272EAC(int screen) {
    return s_screens[screen].field_0x0;
}

UnkRect_80272E94 *fn_80272E94(int screen) {
    return &s_screens[screen].rect1;
}

UnkRect_80272E94 *fn_80272E7C(int screen) {
    return &s_screens[screen].rect2;
}

static inline RwRect ToRwRect(const UnkRect_80272E94 &rect) {
    RwRect r;
    r.x = rect.pos.x;
    r.y = rect.pos.y;
    r.w = rect.size.w;
    r.h = rect.size.h;
    return r;
}

void fn_80272DB0(Fn8040Vector2 *out, int screen) {
    if (screen != -1) {
        *out = s_screens[screen].scale;
        out->x *= s_aspectScale.x;
        out->y *= s_aspectScale.y;
        if (screen != 0) {
            *out = fn_80033934(*out, 1.25f);
        }
    } else {
        *out = Fn8040Vector2(1.0f, 1.0f);
    }
}

CameraScreen::CameraScreen(int screen) : m_screen(screen), m_frameBuffer(0), m_zBuffer(0) {
    if (m_screen != 0) {
        m_frameBuffer = fn_80489E74(0, 0, 0, rwRASTERTYPECAMERA);
        m_zBuffer = fn_80489E74(0, 0, 0, rwRASTERTYPEZBUFFER);
        RwRect rwRect = ToRwRect(*fn_80272E94(m_screen));
        fn_80489DC4(m_frameBuffer, UnkSingleton_8000DCC0::Instance()->field_0x8, &rwRect);
        fn_80489DC4(m_zBuffer, UnkSingleton_8000DCC0::Instance()->field_0xC, &rwRect);
    } else {
        m_frameBuffer = UnkSingleton_8000DCC0::Instance()->field_0x4;
        m_zBuffer = UnkSingleton_8000DCC0::Instance()->field_0xC;
    }
}

CameraScreen::~CameraScreen() {
    if (m_frameBuffer != 0) {
        if (m_screen != 0) {
            fn_80489BDC(m_frameBuffer);
            fn_80489BDC(m_zBuffer);
        }
        m_frameBuffer = 0;
        m_zBuffer = 0;
    }
}

void CameraScreen::Apply() {
    UnkSingleton_8000DCC0 *mgr = UnkSingleton_8000DCC0::Instance();
    mgr->field_0x0->frameBuffer = m_frameBuffer;
    mgr->field_0x0->zBuffer = m_zBuffer;
}
