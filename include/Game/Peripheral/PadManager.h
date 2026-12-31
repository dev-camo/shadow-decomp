#ifndef GAME_PERIPHERAL_PADMANAGER_H
#define GAME_PERIPHERAL_PADMANAGER_H

#include "Game/Peripheral/PadState.h"
#include "Game/System/Singleton.h"
#include <memory>

namespace Sonicteam {
namespace System {
namespace Peripheral {

class IManagerImp;

/* Pad manager owning IManagerImp (class name and namespace inferred from IManagerImp and the
 * neighbouring Sonicteam::System::Peripheral units; because the interface is IManagerImp rather
 * than IPadManagerImp, the original class may simply be Manager). GetPadManager constructs its
 * single instance on first use. The last word before the next file's .bss may be padding; no known
 * access to it. */
class PadManager {
  public:
    PadManager();
    ~PadManager();

    /* Ownership is inferred from the callers and the delete at +0xB4; function names are inferred.
     * Confirmed member functions in the North American Xbox release: SetManager (0x310F60), Update
     * (0x310D70), and GetEntry (0x310CD0). GetCount has no copy there (its member form is
     * inferred). */
    void SetManager(std::auto_ptr<IManagerImp> manager);
    void Update();
    unsigned int GetCount() const;
    /* The caller supplies an index below four. No bounds check. */
    PadEntry *GetEntry(unsigned int index);

    /* 0x00 */ PadEntry m_entries[4];
    /* The number of entries Update fills (name inferred; SetManager stores the smaller of the
     * manager's GetCount() and 4, or 0 without a manager; the constructor clears it). */
    /* 0xB0 */ unsigned int m_count;
    /* 0xB4 */ std::auto_ptr<IManagerImp> m_manager;
    /* 0xB8 */ unsigned char field_0xB8[4];

  private:
    /* The manager owns its implementation. No copy is known. */
    PadManager(const PadManager &);
    PadManager &operator=(const PadManager &);
};
CHECK_SIZEOF(PadManager, 0xBC);

} // namespace Peripheral
} // namespace System
} // namespace Sonicteam

/* Returns the one PadManager, which CreateStatic::Create (Singleton.h) constructs at the first
 * call (name inferred). Defined inline: the PS2 release (SLUS-21261) expands it in functions of
 * three files, PlayerInput::SetUser, CameraModeMtnViewer::OnUpdate and GamePeripheralTask::Update,
 * which test one pointer (0x9C5518, at 0x3AA0E0, 0x3FBB44 and 0x65B6AC). The GameCube releases keep
 * the copy of CameraModeMtnViewer.cpp (USA (GUPE8P) 0x80009208). The name of the pointer is
 * inferred. */
inline Sonicteam::System::Peripheral::PadManager *GetPadManager() {
    static Sonicteam::System::Peripheral::PadManager *s_instance;

    if (!s_instance) {
        s_instance =
            Sonicteam::System::CreateStatic<Sonicteam::System::Peripheral::PadManager>::Create();
    }

    return s_instance;
}

#endif
