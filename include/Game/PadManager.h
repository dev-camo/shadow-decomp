#ifndef GAME_PADMANAGER_H
#define GAME_PADMANAGER_H

#include "Game/PadState.h"
#include <memory>

namespace Sonicteam {
namespace System {
namespace Peripheral {

class IManagerImp;

/* Pad manager owning IManagerImp (class name and namespace inferred from IManagerImp and the
 * neighbouring Sonicteam::System::Peripheral units; because the interface is IManagerImp rather
 * than IPadManagerImp, the original class may simply be Manager). fn_80009208 constructs its single
 * instance on first use. The last word before the next file's .bss may be padding; no known access
 * to it. */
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

/* Returns the one PadManager, constructed at the first call (0x80009208, defined in
 * Game/CameraModeMtnViewer.cpp; placeholder name). */
extern "C" Sonicteam::System::Peripheral::PadManager *fn_80009208(void);

#endif
