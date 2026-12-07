/* AdvReal::Movie::Phase (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/AdvRealMovie.h"
#include "Game/Singleton.h"
#include "Game/TMovieManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/fn_802C8308.h"
#include <dolphin/types.h>
#include "layout_check.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* Minimal class views for singletons instantiated in Game/fn_801E5840.cpp. */
class UnkObject_802B585C {
  public:
    void fn_802B57FC();
};

class UnkObject_802B7534 {
  public:
    void fn_802B7528(int arg);
};

extern "C" {
void fn_80036244(void);
bool fn_802B7D5C(int pad, int mask);
}

namespace AdvReal {
namespace Movie {

class Phase::phaseImpl {
  public:
    phaseImpl();
    ~phaseImpl();
    int UnkSlot1();
    int UnkSlot2();

    /* 0x00 */ s32 m_state; /* name inferred; 0 = start, 1 = playing, 2 = finished */
};
CHECK_SIZEOF(Phase::phaseImpl, 0x4);

/* Matching workaround: #pragma auto_inline on/reset around phaseImpl::~phaseImpl() keeps
 * boost::checked_delete<phaseImpl> emitted out of line (0x28 B at USA 0x802D3420) under
 * -inline noauto (without it, scoped_ptr<phaseImpl>::~scoped_ptr calls __dl__FPv directly and
 * drops 0x802D3420). Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
Phase::phaseImpl::~phaseImpl() {}
#pragma auto_inline reset

Phase::phaseImpl::phaseImpl() : m_state(0) {
    Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B57FC();
    fn_80173834(0.0f, 0);
    Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
        ->fn_802C839C(0);
}

int Phase::phaseImpl::UnkSlot1() {
    if (m_state == 2) {
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            1);
    }
    return 1;
}

int Phase::phaseImpl::UnkSlot2() {
    switch (m_state) {
    case 0:
        if (lbl_805EE0B0 != 0) {
            m_state = 1;
            fn_801E4F70(fn_800BB74C(), "Op.sfd");
            fn_80036244();
        } else if (fn_80036E78("Op.sfd", 0, 0, 0)) {
            m_state = 1;
            fn_801E4F70(fn_800BB74C(), "Op.sfd");
        } else {
            m_state = 2;
        }
        break;

    case 1: {
        TMovieManager *mgr = lbl_805EE0B0;
        if (mgr != 0) {
            if (fn_802B7D5C(0, 4)) {
                mgr->m_flags |= 1;
                m_state = 2;
            } else {
                fn_80036570(0, 0, 1.0f, 1.0f);
            }
        } else {
            m_state = 2;
        }
        break;
    }
    case 2:
        break;
    }
    return 1;
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

int Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

int Phase::UnkSlot2() {
    return m_impl->UnkSlot2();
}

} // namespace Movie
} // namespace AdvReal
