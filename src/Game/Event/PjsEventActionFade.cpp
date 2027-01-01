/* TPjsEventActionFade (class name from RTTI): the event code's fade action task and the functions
 * that create and stop it (behaviour in the header). File name inferred from the class, without its
 * T (see VehicleCar.cpp). Method names marked "(name inferred)" in the header are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The draw layer's callback is a boost::function object built with
 * boost::bind(&TPjsEventActionFade::OnDraw, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/Event/PjsEventActionFade.h"
#include "Game/Event/EventControl.h"
#include "Game/Event/PjsEventActionManager.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/System/DrawUtility.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using SonicteamUSA::System::Fade::FadeManager;

/* The stop flag: set by Stop and cleared by Allow (name inferred). */
static bool s_stopped;

/* The colours the file passes by address (names inferred from their users). The original has four
 * separate objects in this order, although the first and the last are equal. */
static const RwRGBA s_resetColor = {0, 0, 0, 0};
static const RwRGBA s_tintColor = {255, 128, 0, 64};
static const RwRGBA s_flashColor = {255, 255, 255, 255};
static const RwRGBA s_fadeOutColor = {0, 0, 0, 0};

void TPjsEventActionFade::Create(int kind) {
    if (!s_stopped) {
        TPjsEventActionManager *manager = EventControl::Instance()->GetManager();

        if (manager) {
            new TPjsEventActionFade(manager, kind);
        }
    }
}

TPjsEventActionFade::TPjsEventActionFade(Task *parent, int kind)
    : Task(parent), m_kind(kind), m_isFadingOut(true) {
    m_name = "TPjsEventActionFade";

    switch (kind) {
    case KIND_FLASH:
        m_duration = 1.0f / 6.0f;
        SetFadeDuration(m_duration);
        SetFadeColor(&s_flashColor);
        FadeOut(FALSE, TRUE, 1.0f);
        break;
    case KIND_FADE_OUT:
        m_duration = 1.0f / 12.0f;
        SetFadeDuration(m_duration);
        SetFadeColor(&s_fadeOutColor);
        FadeOut(FALSE, TRUE, 1.0f);
        break;
    case KIND_TINT:
        m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Trans));
        m_layer->m_drawCallback =
            RenderDrawCallback(boost::bind(&TPjsEventActionFade::OnDraw, this, _1));
        m_rect.x = 0;
        m_rect.y = 0;
        m_rect.w = g_gameState.screenWidth;
        m_rect.h = g_gameState.screenHeight;
        break;
    default:
        /* Other kinds leave the constructor here. With "break" or no default case the
         * constructor is 0x1BC bytes instead of the original's 0x1C8. */
        return;
    }
}

TPjsEventActionFade::~TPjsEventActionFade() {
    switch (m_kind) {
    case KIND_TINT:
        break;
    default:
        ResetFade();
        break;
    }
}

void TPjsEventActionFade::Update(float dt) {
    if (m_kind != KIND_TINT && s_stopped) {
        Finish();
        return;
    }

    switch (m_kind) {
    case KIND_FLASH:
        if (m_isFadingOut) {
            if (GetFadeState() == FadeManager::STATE_COVERED) {
                m_isFadingOut = false;
                FadeIn(TRUE, 0.0f);
            }
        } else if (GetFadeState() == FadeManager::STATE_CLEAR) {
            Finish();
        }
        break;
    case KIND_TINT:
        break;
    default:
        Finish();
        break;
    }
}

void TPjsEventActionFade::OnDraw(RednerDrawArgs &args) {
    switch (m_kind) {
    case KIND_TINT:
        Display2DSquare(&m_rect, &s_tintColor, 0);
        break;
    }
}

void TPjsEventActionFade::Allow() {
    s_stopped = false;
}

void TPjsEventActionFade::Stop() {
    s_stopped = true;
    ResetFade();
}

void TPjsEventActionFade::ResetFade() {
    SetFadeDuration(1.0f);
    SetFadeColor(&s_resetColor);
}
