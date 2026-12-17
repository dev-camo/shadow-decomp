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

    // Ownership and member forms inferred from the callers and the delete at +0xB4.
    void fn_8040D8DC(std::auto_ptr<Sonicteam::System::Peripheral::IManagerImp> manager);
    void fn_8040D9EC();
    unsigned int fn_8040DB78() const;
    // The caller supplies an index below four. No bounds check.
    Fn8040DB6CEntry *fn_8040DB6C(unsigned int index);

    /* 0x00 */ Fn8040DB6CEntry m_entries[4];
    /* The number of elements fn_8040DB78 returns (meaning inferred; the constructor clears it). */
    /* 0xB0 */ unsigned int field_0xB0;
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
