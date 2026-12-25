/* The "Advertise" message data and its text drawing (class, member, method and file names
 * inferred; see the header). */
#include "Game/AdvMessageManager.h"
#include "Game/CSD/csdm.h"
#include "Game/CSD/csdRCObject.h"
#include "Game/GameState.h"
#include "Game/Singleton.h"
#include "Game/TCsdSystem.h"
#include "Game/TMessageDisp.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/SaveMessageManager.h"
#include "Game/fn_80305BE8.h"
#include "boost/weak_ptr.hpp"
#include "rw/rt2d.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The text colours that SetColor selects: white, black, yellow, red, green and blue (name
 * inferred). */
static RwRGBA s_colours[6] = {
    {255, 255, 255, 255}, {0, 0, 0, 255},   {255, 255, 0, 255},
    {255, 0, 0, 255},     {0, 255, 0, 255}, {0, 0, 255, 255},
};

AdvMessageManager::AdvMessageManager() {}

void AdvMessageManager::Initialize() {
    Load();
    UnkManager_80109D64::Instance()->fn_801FB0BC(boost::weak_ptr<TMessageDisp>(m_message));
    m_scale = 0.04f;
}

int AdvMessageManager::Finalize() {
    Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
        ->ClearMessageDisp();
    return Unload();
}

int AdvMessageManager::Load() {
    m_message.reset();
    m_message = boost::shared_ptr<TMessageDisp>(new TMessageDisp("Advertise", true));
    Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->SetMessageDisp(
        boost::weak_ptr<TMessageDisp>(m_message));
    return 1;
}

int AdvMessageManager::Unload() {
    UnkManager_80109D64::Instance()->fn_801FAFFC();
    m_message.reset();
    return 1;
}

int AdvMessageManager::Draw(int id, int branch, float x, float y, bool center) {
    if (m_message.get() != NULL) {
        m_message->m_fontHeight = m_scale;
        if (center) {
            m_message->m_alignment = TMessageDisp::ALIGN_CENTER;
        } else {
            m_message->m_alignment = TMessageDisp::ALIGN_LEFT;
        }
#if defined(VERSION_GUPE8P)
        m_message->DrawMessage(id, branch, 0, x / 512.0f, 1.0f - y / g_gameState.screenHeight, NULL,
                               0);
#else
        /* When fn_80305BE8 returns nonzero (only PAL ever sets its flag), the height is a fixed
         * 528 lines. */
        if (fn_80305BE8() == 0) {
            m_message->DrawMessage(id, branch, 0, x / 512.0f, 1.0f - y / g_gameState.screenHeight,
                                   NULL, 0);
        } else {
            m_message->DrawMessage(id, branch, 0, x / 512.0f, 1.0f - y / 528.0f, NULL, 0);
        }
#endif
        return 1;
    }
    return 0;
}

int AdvMessageManager::DrawAtNode(int id, int branch, Chao::CSD::RCPtr<Chao::CSD::CNode> node,
                                  bool center) {
    if (node == lbl_805EE11C) {
        return 0;
    }
    if (m_message.get() != NULL) {
        Chao::CSD::Vector2 position = node->GetTranslation();
        m_message->m_fontHeight = m_scale;
        if (center) {
            m_message->m_alignment = TMessageDisp::ALIGN_CENTER;
        } else {
            m_message->m_alignment = TMessageDisp::ALIGN_LEFT;
        }
#if defined(VERSION_GUPE8P)
        m_message->DrawMessage(id, branch, 0, position.x / 512.0f,
                               1.0f - position.y / g_gameState.screenHeight, NULL, 0);
#else
        /* When fn_80305BE8 returns nonzero (only PAL ever sets its flag), the height is a fixed
         * 528 lines. */
        if (fn_80305BE8() == 0) {
            m_message->DrawMessage(id, branch, 0, position.x / 512.0f,
                                   1.0f - position.y / g_gameState.screenHeight, NULL, 0);
        } else {
            m_message->DrawMessage(id, branch, 0, position.x / 512.0f, 1.0f - position.y / 528.0f,
                                   NULL, 0);
        }
#endif
        return 1;
    }
    return 0;
}

int AdvMessageManager::SetColor(float alpha, TextColor colour) {
    if (m_message.get() != NULL && m_message->m_brush != NULL) {
        if (alpha >= 1.0f) {
            RwRGBA *rgba = &s_colours[colour];
            Rt2dBrushSetRGBA(m_message->m_brush, rgba, rgba, rgba, rgba);
        } else {
            RwRGBA rgba;
            rgba.red = alpha * s_colours[colour].red;
            rgba.green = alpha * s_colours[colour].green;
            rgba.blue = alpha * s_colours[colour].blue;
            rgba.alpha = 255;
            Rt2dBrushSetRGBA(m_message->m_brush, &rgba, &rgba, &rgba, &rgba);
        }
        return 1;
    }
    return 0;
}
