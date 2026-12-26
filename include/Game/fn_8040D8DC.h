#ifndef GAME_FN_8040D8DC_H
#define GAME_FN_8040D8DC_H

#include "Game/fn_8040DB6C.h"
#include <memory>

namespace Sonicteam {
namespace System {
namespace Peripheral {
class IManagerImp;
}
} // namespace System
} // namespace Sonicteam

/* Pad manager (inferred). fn_80009208 constructs its single instance on first use.
 * The last word before the next file's .bss may be padding. No known access to it. */
class UnkEntryArray_8040DC5C {
  public:
    UnkEntryArray_8040DC5C();
    ~UnkEntryArray_8040DC5C();

    /* Ownership is inferred from the callers and the delete at +0xB4; function names are inferred.
     * Confirmed member functions in the North American Xbox release: SetManager (0x310F60),
     * Update (0x310D70), and GetEntry (0x310CD0). GetCount has no copy there (its member form is
     * inferred). */
    void SetManager(std::auto_ptr<Sonicteam::System::Peripheral::IManagerImp> manager);
    void Update();
    unsigned int GetCount() const;
    /* The caller supplies an index below four. No bounds check. */
    Fn8040DB6CEntry *GetEntry(unsigned int index);

    /* 0x00 */ Fn8040DB6CEntry m_entries[4];
    /* The number of entries Update fills (name inferred; SetManager stores the smaller of the
     * manager's GetCount() and 4, or 0 without a manager; the constructor clears it). */
    /* 0xB0 */ unsigned int m_count;
    /* 0xB4 */ std::auto_ptr<Sonicteam::System::Peripheral::IManagerImp> m_manager;
    /* 0xB8 */ unsigned char field_0xB8[4];

  private:
    /* The array owns its manager. No copy is known. */
    UnkEntryArray_8040DC5C(const UnkEntryArray_8040DC5C &);
    UnkEntryArray_8040DC5C &operator=(const UnkEntryArray_8040DC5C &);
};
CHECK_SIZEOF(UnkEntryArray_8040DC5C, 0xBC);

/* Returns the one UnkEntryArray_8040DC5C, constructed at the first call (0x80009208, defined in
 * Game/CameraModeMtnViewer.cpp; placeholder name). */
extern "C" UnkEntryArray_8040DC5C *fn_80009208(void);
#endif
