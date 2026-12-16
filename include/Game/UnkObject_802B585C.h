#ifndef GAME_UNKOBJECT_802B585C_H
#define GAME_UNKOBJECT_802B585C_H

#include "Game/UnkString_8004F888.h"
#include <dolphin/types.h>
#include <vector>
#include "layout_check.h"

namespace Chao {
namespace CSD {
class CProject;
}
} // namespace Chao

/* An element of UnkObject_802B585C's vector (placeholder name after its destroy copy at
 * USA 0x801E7064): the vector's clear (USA 0x801E7004) steps by 0x10 bytes and destroys each
 * element with the string's destructor at offset 0. */
struct UnkEntry_801E7064 {
    /* 0x0 */ std::string field_0x0;
    /* 0xC */ u8 field_0xC[0x10 - 0xC];
};
CHECK_SIZEOF(UnkEntry_801E7064, 0x10);

/* The constructor (USA 0x802B585C) constructs the vector and reserves 4 elements. */
class UnkObject_802B585C {
  public:
    UnkObject_802B585C();
    void fn_802B57FC();
    /* Returns the CSD project registered under name. When there is none, it creates a CProject,
     * loads it and its texture list from files derived from name and registers it; returns null
     * when that fails (behaviour inferred from its calls). */
    Chao::CSD::CProject *fn_802B5504(const char *name);
    /* Returns whether project is still registered: whether an element of field_0x0 holds it in
     * its word at 0xC. */
    bool fn_802B5434(Chao::CSD::CProject *project);

    /* 0x0 */ std::vector<UnkEntry_801E7064> field_0x0;
};
CHECK_SIZEOF(UnkObject_802B585C, 0xC);

#endif
