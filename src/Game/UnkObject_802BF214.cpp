/* The "Advertise" message data and its text drawing (placeholder class name; see the header). */
#include "Game/UnkObject_802BF214.h"
#include "Game/CSD/csdm.h"
#include "Game/CSD/csdRCObject.h"
#include "Game/Singleton.h"
#include "Game/TCsdSystem.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkMessageData_80049E1C.h"
#include "Game/fn_80305BE8.h"
#include "boost/weak_ptr.hpp"
#include "rw/rt2d.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The text colours that fn_802BEC5C selects: white, black, yellow, red, green and blue (name
 * inferred). */
static RwRGBA s_colours[6] = {
    {255, 255, 255, 255}, {0, 0, 0, 255},   {255, 255, 0, 255},
    {255, 0, 0, 255},     {0, 255, 0, 255}, {0, 0, 255, 255},
};

UnkObject_802BF214::UnkObject_802BF214() {}

void UnkObject_802BF214::fn_802BF1BC() {
    fn_802BEFB4();
    fn_801FB0BC(fn_80109D64(), boost::weak_ptr<UnkMessageData_80049E1C>(field_0x0));
    field_0x8 = 0.04f;
}

int UnkObject_802BF214::fn_802BF184() {
    fn_802E5958(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance());
    return fn_802BEF78();
}

int UnkObject_802BF214::fn_802BEFB4() {
    field_0x0.reset();
    field_0x0 =
        boost::shared_ptr<UnkMessageData_80049E1C>(new UnkMessageData_80049E1C("Advertise", true));
    fn_802E597C(Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance(),
                boost::weak_ptr<UnkMessageData_80049E1C>(field_0x0));
    return 1;
}

int UnkObject_802BF214::fn_802BEF78() {
    fn_801FAFFC(fn_80109D64());
    field_0x0.reset();
    return 1;
}

int UnkObject_802BF214::fn_802BEEC8(int id, int arg2, float x, float y, bool arg5) {
    if (field_0x0.get() != NULL) {
        field_0x0->field_0x64 = field_0x8;
        if (arg5) {
            field_0x0->field_0x70 = 2;
        } else {
            field_0x0->field_0x70 = 1;
        }
#if defined(VERSION_GUPE8P)
        fn_80049BC0(field_0x0.get(), id, arg2, 0, NULL, x / 512.0f,
                    1.0f - y / lbl_8057D6A0.field_0x48, 0);
#else
        /* When fn_80305BE8 returns nonzero (only PAL ever sets its flag), the height is a fixed
         * 528 lines. */
        if (fn_80305BE8() == 0) {
            fn_80049BC0(field_0x0.get(), id, arg2, 0, NULL, x / 512.0f,
                        1.0f - y / lbl_8057D6A0.field_0x48, 0);
        } else {
            fn_80049BC0(field_0x0.get(), id, arg2, 0, NULL, x / 512.0f, 1.0f - y / 528.0f, 0);
        }
#endif
        return 1;
    }
    return 0;
}

int UnkObject_802BF214::fn_802BED7C(int id, int arg2, Chao::CSD::RCPtr<Chao::CSD::CNode> node,
                                    bool arg5) {
    if (node == lbl_805EE11C) {
        return 0;
    }
    if (field_0x0.get() != NULL) {
        Chao::CSD::Vector2 position = node->GetTranslation();
        field_0x0->field_0x64 = field_0x8;
        if (arg5) {
            field_0x0->field_0x70 = 2;
        } else {
            field_0x0->field_0x70 = 1;
        }
#if defined(VERSION_GUPE8P)
        fn_80049BC0(field_0x0.get(), id, arg2, 0, NULL, position.x / 512.0f,
                    1.0f - position.y / lbl_8057D6A0.field_0x48, 0);
#else
        /* When fn_80305BE8 returns nonzero (only PAL ever sets its flag), the height is a fixed
         * 528 lines. */
        if (fn_80305BE8() == 0) {
            fn_80049BC0(field_0x0.get(), id, arg2, 0, NULL, position.x / 512.0f,
                        1.0f - position.y / lbl_8057D6A0.field_0x48, 0);
        } else {
            fn_80049BC0(field_0x0.get(), id, arg2, 0, NULL, position.x / 512.0f,
                        1.0f - position.y / 528.0f, 0);
        }
#endif
        return 1;
    }
    return 0;
}

int UnkObject_802BF214::fn_802BEC5C(float alpha, int colour) {
    if (field_0x0.get() != NULL && field_0x0->m_brush != NULL) {
        if (alpha >= 1.0f) {
            RwRGBA *rgba = &s_colours[colour];
            fn_80470694(field_0x0->m_brush, rgba, rgba, rgba, rgba);
        } else {
            RwRGBA rgba;
            rgba.red = alpha * s_colours[colour].red;
            rgba.green = alpha * s_colours[colour].green;
            rgba.blue = alpha * s_colours[colour].blue;
            rgba.alpha = 255;
            fn_80470694(field_0x0->m_brush, &rgba, &rgba, &rgba, &rgba);
        }
        return 1;
    }
    return 0;
}
