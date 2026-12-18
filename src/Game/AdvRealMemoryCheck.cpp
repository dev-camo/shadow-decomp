/* AdvReal::MemoryCheck::Phase (file name inferred from the namespace/class name, as for
 * Game/AdvRealMovie.cpp). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * The regions differ in phaseImpl's destructor only. In Japan (GUPJ8P) and PAL (GUPP8P) it also
 * calls fn_802BE810 and fn_802BE410 on UnkObject_802BE4C0's instance, and their
 * checked_delete<phaseImpl> calls an out-of-line copy of it (0x68 bytes, after
 * phaseImpl::UnkSlot1). In USA (GUPE8P) checked_delete contains the destructor's body. */
#include "Game/AdvRealMemoryCheck.h"
#include "Game/Singleton.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80117514.h"
#include "Game/UnkObject_802B7534.h"
#include "Game/UnkObject_802BE4C0.h"
#include "Game/UnkObject_802BF214.h"
#include "Game/UnkObject_802E472C.h"
#include <dolphin/types.h>
#include "layout_check.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace AdvReal {
namespace MemoryCheck {

/* The Pimpl (name inferred, as in Game/AdvRealMovie.cpp). */
class Phase::phaseImpl {
  public:
    phaseImpl();
    ~phaseImpl();
    bool UnkSlot1();
    /* Defined in the class: Phase::UnkSlot2 contains this body, and the scoped_ptr operator->
     * that it reaches the Pimpl through stays out of line (USA 0x80305DB8). */
    bool UnkSlot2() {
        if (m_check != 0) {
            m_check->fn_802E3E44();
        }
        return true;
    }

    /* 0x00 */ s32 m_state;                 /* name inferred; 0 while the check runs, 1 after it */
    /* 0x04 */ UnkObject_802E472C *m_check; /* name inferred */
    /* 0x08 */ s32 m_language;              /* name inferred; the last language index seen */
};
CHECK_SIZEOF(Phase::phaseImpl, 0xC);

Phase::phaseImpl::phaseImpl() : m_state(0) {
    fn_80173834(0.0f, 0);
    m_check = new UnkObject_802E472C(3);
    m_language = lbl_8057D6A0.field_0x58.field_0x0;
}

/* Matching workaround: #pragma auto_inline on/reset around phaseImpl::~phaseImpl() keeps
 * boost::checked_delete<phaseImpl> out of line (USA 0x80305E98, Japan 0x803063FC, PAL 0x803074A4)
 * under -inline noauto: without it, scoped_ptr<phaseImpl>::~scoped_ptr expands checked_delete and
 * the function is missing in all three regions. The original's USA checked_delete contains the
 * destructor's body, which is what auto_inline gives, as in Game/AdvRealMovie.cpp. Revisit if a
 * cleaner inline trigger is found. */
#pragma auto_inline on
Phase::phaseImpl::~phaseImpl() {
    if (m_check != 0) {
        delete m_check;
    }
#if !defined(VERSION_GUPE8P)
    Singleton<UnkObject_802BE4C0, CreateStatic<UnkObject_802BE4C0> >::Instance()->fn_802BE810();
    Singleton<UnkObject_802BE4C0, CreateStatic<UnkObject_802BE4C0> >::Instance()->fn_802BE410();
#endif
}
#pragma auto_inline reset

bool Phase::phaseImpl::UnkSlot1() {
    if (m_check != 0) {
        switch (m_state) {
        case 0:
            m_check->fn_802E3E7C();
            if (m_check->fn_802E3E34()) {
                if (fn_802E4784()) {
                    lbl_8057D6A0.field_0x7C.field_0x1 = 1;
                } else {
                    lbl_8057D6A0.field_0x7C.field_0x1 = 0;
                }
                m_state = 1;
                fn_80173878(1.0f, 1, 1);
            } else {
                /* Matching workaround: keeping the previous language index in an int
                 * puts it in r4 and the new index in r0. Direct comparison and an s32
                 * local use r0 and r3 instead. Recheck with the original language API. */
                const int previousLanguage = m_language;
                if (previousLanguage != lbl_8057D6A0.field_0x58.field_0x0) {
                    m_language = lbl_8057D6A0.field_0x58.field_0x0;
                    Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                        ->fn_802BEF78();
                    Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                        ->fn_802BEFB4();
                }
            }
            break;

        case 1:
            if (fn_802E5810(Singleton<UnkManager_80117514,
                                      CreateStatic<UnkManager_80117514> >::Instance()) &&
                fn_80044E10() == 1) {
                Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()
                    ->fn_802B7528(10);
            }
            break;
        }
    } else {
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            10);
    }
    return true;
}

Phase::Phase() : m_impl(new phaseImpl()) {}

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

bool Phase::UnkSlot2() {
    return m_impl->UnkSlot2();
}

} // namespace MemoryCheck
} // namespace AdvReal
