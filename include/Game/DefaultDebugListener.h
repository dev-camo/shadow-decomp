#ifndef GAME_DEFAULTDEBUGLISTENER_H
#define GAME_DEFAULTDEBUGLISTENER_H

#include "Game/Singleton.h"
#include "layout_check.h"

namespace Sonicteam {
namespace System {
namespace Diagnostics {

/* Name from RTTI (USA (GUPE8P) type info 0x805E38C0, vtable 0x8051D50C, both emitted by
 * Game/main.cpp). After the destructor, the vtable has three slots that are null here and
 * that DefaultDebugListener fills; their names are placeholders. Each of DefaultDebugListener's
 * functions (USA 0x8040D230, 0x8040D20C and 0x8040D1E8, in slot order) passes its argument to
 * puts, so the parameter is a string; the void return is inferred. The header name is inferred
 * from DefaultDebugListener. */
class DebugListener {
  public:
    virtual ~DebugListener() {}
    virtual void UnkSlot1(const char *message) = 0;
    virtual void UnkSlot2(const char *message) = 0;
    virtual void UnkSlot3(const char *message) = 0;
};

/* Name from RTTI: the vtable at USA (GUPE8P) 0x80569EAC, which the constructor (0x800491E8) stores
 * after DebugListener's, has the type info of DefaultDebugListener. Its base list names
 * Singleton<DefaultDebugListener, CreateStatic<DefaultDebugListener>> at offset 4 and then
 * DebugListener at 0, which is what this compiler gives for the empty base declared second (see
 * Effect::PJS::EffectManagerPJS); the empty base takes no space, so the class is 4 bytes. The
 * vtable and the three functions are defined in Game/DefaultDebugListener.cpp. */
class DefaultDebugListener
    : public DebugListener,
      public Singleton<DefaultDebugListener, CreateStatic<DefaultDebugListener> > {
  public:
    virtual void UnkSlot1(const char *message);
    virtual void UnkSlot2(const char *message);
    virtual void UnkSlot3(const char *message);
};
CHECK_SIZEOF(DefaultDebugListener, 0x4);

} // namespace Diagnostics
} // namespace System
} // namespace Sonicteam

/* Returns the one DefaultDebugListener, which CreateStatic<DefaultDebugListener>::Create (USA
 * (GUPE8P) 0x8004913C) constructs at the first call (name inferred). Its one caller calls the
 * out-of-line copy (0x80049108) at 0x800490E8. Defined inline: the place of its static pointer
 * shows it (see Game/CameraModeMtnViewer.cpp), and the E3 2005 prototype (G9SJ8P) expands it into
 * the application's event handler (see Game/main.cpp). The name of the pointer is inferred. A file
 * that includes this header also gets a weak copy of the Singleton base's static data member
 * (Game/Singleton.h) after its other .sbss data (measured). Nothing reads it, so the link drops
 * every copy. */
inline Sonicteam::System::Diagnostics::DefaultDebugListener *GetDefaultDebugListener() {
    static Sonicteam::System::Diagnostics::DefaultDebugListener *s_instance;

    if (s_instance == 0) {
        s_instance = Sonicteam::System::CreateStatic<
            Sonicteam::System::Diagnostics::DefaultDebugListener>::Create();
    }

    return s_instance;
}

#endif
