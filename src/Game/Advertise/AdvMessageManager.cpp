/* The "Advertise" message data and its text drawing (class, member, method and file names
 * inferred; see the header). */
#include "Game/Advertise/AdvMessageManager.h"
#include "Game/CSD/csdm.h"
#include "Game/CSD/csdRCObject.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Singleton.h"
#include "Game/System/CsdSystem.h"
#include "Game/System/MessageDisp.h"
#include "Game/Common/MessageManager.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/Advertise/PalSel.h"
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
    MessageManager::Instance()->Open(boost::weak_ptr<TMessageDisp>(m_message));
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
    MessageManager::Instance()->Close();
    m_message.reset();
    return 1;
}

int AdvMessageManager::Draw(int id, int branch, float x, float y, bool center) {
    if (m_message) {
        m_message->m_fontHeight = m_scale;
        if (center) {
            m_message->m_alignment = TMessageDisp::ALIGN_CENTER;
        } else {
            m_message->m_alignment = TMessageDisp::ALIGN_LEFT;
        }
#if defined(VERSION_GUPE8P) || defined(PLATFORM_PS2)
        m_message->DrawMessage(id, branch, 0, x / 512.0f, 1.0f - y / g_gameState.screenHeight, NULL,
                               0);
#else
        /* When IsPal50Hz returns nonzero (only PAL ever sets its flag), the height is a fixed 528
         * lines. The PS2 releases do not ask for it. */
        if (IsPal50Hz() == 0) {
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
    if (node == g_nullNode) {
        return 0;
    }
    if (m_message) {
        Chao::CSD::Vector2 position = node->GetTranslation();
        m_message->m_fontHeight = m_scale;
        if (center) {
            m_message->m_alignment = TMessageDisp::ALIGN_CENTER;
        } else {
            m_message->m_alignment = TMessageDisp::ALIGN_LEFT;
        }
#if defined(VERSION_GUPE8P) || defined(PLATFORM_PS2)
        m_message->DrawMessage(id, branch, 0, position.x / 512.0f,
                               1.0f - position.y / g_gameState.screenHeight, NULL, 0);
#else
        /* When IsPal50Hz returns nonzero (only PAL ever sets its flag), the height is a fixed 528
         * lines. The PS2 releases do not ask for it. */
        if (IsPal50Hz() == 0) {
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

int AdvMessageManager::SetColor(TextColor colour, float alpha) {
    if (m_message && m_message->m_brush) {
        Rt2dBrush *brush = m_message->m_brush;
        if (alpha >= 1.0f) {
            RwRGBA *rgba = &s_colours[colour];
            Rt2dBrushSetRGBA(brush, rgba, rgba, rgba, rgba);
        } else {
            RwRGBA rgba;
            rgba.red = alpha * s_colours[colour].red;
            rgba.green = alpha * s_colours[colour].green;
            rgba.blue = alpha * s_colours[colour].blue;
            rgba.alpha = 255;
            Rt2dBrushSetRGBA(brush, &rgba, &rgba, &rgba, &rgba);
        }
        return 1;
    }
    return 0;
}
