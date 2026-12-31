#ifndef GAME_PERIPHERAL_MOUSEMANAGER_H
#define GAME_PERIPHERAL_MOUSEMANAGER_H

#include <memory>

#include "Game/Peripheral/PeripheralManagerImp.h"
#include "Game/System/Singleton.h"
#include "layout_check.h"

CHECK_SIZEOF(std::auto_ptr<Sonicteam::System::Peripheral::IMouseManagerImp>, 0x4);

namespace Sonicteam {
namespace System {
namespace Peripheral {

/* One 56-byte record of MouseManager (class, member names, and namespace inferred from
 * IMouseManagerImp, neighbouring Sonicteam::System::Peripheral units, and the E3 2005 prototype
 * (G9SJ8P) mouse update at 0x8034B814). */
struct MouseEntry {
    MouseEntry();
    ~MouseEntry();

    /* Sets m_moveScale (name inferred from E3 prototype 0x8034B814; confirmed member function in
     * the North American Xbox release at 0x3121F0). */
    void SetMoveScale(float value);

    /* 0x00 */ int m_deltaX;                       /* scaled horizontal movement */
    /* 0x04 */ int m_deltaY;                       /* scaled vertical movement */
    /* 0x08 */ int m_wheel;                        /* scaled wheel movement */
    /* 0x0C */ unsigned char m_held;               /* buttons currently held */
    /* 0x0D */ unsigned char m_notHeld;            /* buttons not held */
    /* 0x0E */ unsigned char m_pressed;            /* buttons newly pressed */
    /* 0x0F */ unsigned char m_released;           /* buttons newly released */
    /* 0x10 */ unsigned char m_repeated;           /* buttons repeating this update */
    /* 0x11 */ unsigned char m_doubleClicked;      /* buttons double-clicked this update */
    /* 0x14 */ unsigned int m_repeatDelay;         /* updates before first repeat (default 30) */
    /* 0x18 */ unsigned int m_repeatInterval;      /* updates between repeats (default 4) */
    /* 0x1C */ unsigned int m_doubleClickDelay;    /* double-click window in updates (default 30) */
    /* 0x20 */ float m_wheelScale;                 /* scale factor for wheel */
    /* 0x24 */ float m_moveScale;                  /* scale factor for x/y movement */
    /* 0x28 */ signed char m_repeatTimers[8];      /* per-button repeat timers */
    /* 0x30 */ signed char m_doubleClickTimers[8]; /* per-button double-click timers */
};
CHECK_SIZEOF(MouseEntry, 0x38);
CHECK_OFFSETOF(MouseEntry, m_repeatDelay, 0x14);
CHECK_OFFSETOF(MouseEntry, m_moveScale, 0x24);

/* Mouse manager owning IMouseManagerImp (class name, member names, and namespace inferred).
 * Construction and destruction establish both array counts. */
class MouseManager {
  public:
    MouseManager();
    ~MouseManager();

    /* Name inferred; confirmed member function in the North American Xbox release at 0x312200. */
    MouseEntry *GetEntry(unsigned int index);
    /* Name inferred; confirmed member function in the North American Xbox release at 0x3122F0. */
    void SetManager(std::auto_ptr<IMouseManagerImp> source, unsigned int index);

    /* 0x00 */ MouseEntry m_entries[1];
    /* 0x38 */ std::auto_ptr<IMouseManagerImp> m_managers[1];
};
CHECK_SIZEOF(MouseManager, 0x3C);
CHECK_OFFSETOF(MouseManager, m_managers, 0x38);

} // namespace Peripheral
} // namespace System
} // namespace Sonicteam

/* Returns the one MouseManager, which CreateStatic::Create (Singleton.h) constructs at the
 * first call (name inferred). Its one caller, GamePeripheral::Initialize, calls the out-of-line
 * copy (USA (GUPE8P) 0x8034A1D4) at 0x8034A01C and 0x8034A04C. Defined inline: the place of its
 * static pointer shows it (see CameraModeMtnViewer.cpp), and the PS2 release (SLUS-21261)
 * expands both calls (0x65C1A4, 0x65C1E4). The name of the pointer is inferred. */
inline Sonicteam::System::Peripheral::MouseManager *GetMouseManager() {
    static Sonicteam::System::Peripheral::MouseManager *s_instance;

    if (!s_instance) {
        s_instance =
            Sonicteam::System::CreateStatic<Sonicteam::System::Peripheral::MouseManager>::Create();
    }

    return s_instance;
}

#endif
