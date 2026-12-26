/* TPjsEventActionFade (class name from RTTI): the event code's fade action task and the functions
 * that create and stop it (behaviour in the header). File name inferred from the class. Method
 * names marked "(name inferred)" in the header are not original. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first).
 *
 * The draw layer's callback is a boost::function object built with
 * boost::bind(&TPjsEventActionFade::OnDraw, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/TPjsEventActionFade.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80044254.h"
#include "Game/DrawUtility.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

/* The stop flag: set by Stop and cleared by Allow (name inferred). */
static bool s_stopped;

/* The colours the file passes by address (names inferred from their users). The original has four
 * separate objects in this order, although the first and the last are equal. */
static const RwRGBA s_resetColor = {0, 0, 0, 0};
static const RwRGBA s_rectColor = {255, 128, 0, 64};
static const RwRGBA s_kind1Color = {255, 255, 255, 255};
static const RwRGBA s_kind2Color = {0, 0, 0, 0};

void TPjsEventActionFade::Create(int kind) {
    if (!s_stopped) {
        TPjsEventActionManager *manager = UnkObject_801723E0::Instance()->GetManager();

        if (manager != 0) {
            new TPjsEventActionFade(manager, kind);
        }
    }
}

TPjsEventActionFade::TPjsEventActionFade(Task *parent, int kind)
    : Task(parent), m_kind(kind), field_0x30(true) {
    m_name = "TPjsEventActionFade";

    switch (kind) {
    case 1:
        field_0x2C = 1.0f / 6.0f;
        fn_802051F8(field_0x2C);
        fn_80204874(&s_kind1Color);
        fn_80173878(1.0f, 0, 1);
        break;
    case 2:
        field_0x2C = 1.0f / 12.0f;
        fn_802051F8(field_0x2C);
        fn_80204874(&s_kind2Color);
        fn_80173878(1.0f, 0, 1);
        break;
    case 3:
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
    if (m_kind != 3) {
        ResetFade();
    }
}

void TPjsEventActionFade::Update(float dt) {
    if (m_kind != 3 && s_stopped) {
        Finish();
        return;
    }

    switch (m_kind) {
    case 1:
        if (field_0x30) {
            if (fn_80044E10() == UnkManager_80044254::STATE_COVERED) {
                field_0x30 = false;
                fn_80173834(0.0f, 1);
            }
        } else if (fn_80044E10() == UnkManager_80044254::STATE_CLEAR) {
            Finish();
        }
        break;
    case 3:
        break;
    default:
        Finish();
        break;
    }
}

void TPjsEventActionFade::OnDraw(RednerDrawArgs &args) {
    switch (m_kind) {
    case 3:
        Display2DSquare(&m_rect, &s_rectColor, 0);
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
    fn_802051F8(1.0f);
    fn_80204874(&s_resetColor);
}
