#ifndef GAME_DEFAULTDEBUGLISTENER_H
#define GAME_DEFAULTDEBUGLISTENER_H

namespace Sonicteam {
namespace System {
namespace Diagnostics {

/* Name from RTTI: the vtable at USA (GUPE8P) 0x80569EAC, which the constructor (0x800491E8) stores
 * after DebugListener's (0x8051D50C), has the type info of DefaultDebugListener, whose base list
 * names Singleton<DefaultDebugListener, CreateStatic<DefaultDebugListener>> and DebugListener.
 * Declared only: its members are not recovered. The header name is inferred from the class. */
class DefaultDebugListener;

} // namespace Diagnostics
} // namespace System
} // namespace Sonicteam

extern "C" {

/* The copy of CreateStatic<DefaultDebugListener>::Create (Game/Singleton.h) at USA (GUPE8P)
 * 0x8004913C (placeholder name; the creating function is inferred from its code): the first time,
 * it constructs the listener in its function-local static storage with the constructor
 * (0x800491E8) and registers the destructor (0x8004918C); it returns the listener's address. */
Sonicteam::System::Diagnostics::DefaultDebugListener *fn_8004913C(void);

/* Returns the one DefaultDebugListener, which fn_8004913C constructs at its first call. The name
 * is a placeholder after the out-of-line copy (0x80049108) that its one caller calls (0x800490E8).
 * Defined inline (inferred from the place of its static pointer, see Game/CameraModeMtnViewer.cpp);
 * the name of the pointer is inferred. It calls the creating function by its placeholder name
 * because the class is only declared here. */
inline Sonicteam::System::Diagnostics::DefaultDebugListener *fn_80049108(void) {
    static Sonicteam::System::Diagnostics::DefaultDebugListener *s_instance;

    if (s_instance == 0) {
        s_instance = fn_8004913C();
    }

    return s_instance;
}
}

#endif
