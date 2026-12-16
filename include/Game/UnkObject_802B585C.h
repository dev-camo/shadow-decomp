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
 * USA 0x801E7064): a loaded CSD project and the file name it was loaded from. The vector's clear
 * (USA 0x801E7004) steps by 0x10 bytes and destroys each element with the string's destructor. */
struct UnkEntry_801E7064 {
    /* 0x0 */ std::string name;
    /* 0xC */ Chao::CSD::CProject *project;
};
CHECK_SIZEOF(UnkEntry_801E7064, 0x10);

/* A cache of loaded CSD projects, keyed by file name (behaviour inferred from its functions; the
 * original class name is unknown). The advertise-mode phases load their projects through it, and
 * it keeps at most one project besides the one being loaded. */
class UnkObject_802B585C {
  public:
    /* Constructs the vector and reserves 4 elements. */
    UnkObject_802B585C();
    /* Does nothing (called by the advertise-mode folder; behaviour from its empty body). */
    void fn_802B5858();
    /* Releases every cached project (calls fn_802B57FC). */
    void fn_802B5838();
    /* Releases every cached project. */
    void fn_802B57FC();
    /* Releases every cached project except keep, then loads the texture list name into keep
     * through TCsdSystem::fn_800422A8. */
    void fn_802B5760(Chao::CSD::CProject *keep, const char *name);
    /* Returns the CSD project registered under name. When there is none, it creates a CProject,
     * loads it and its texture list from files derived from name and registers it; returns null
     * when that fails (behaviour inferred from its calls). */
    Chao::CSD::CProject *fn_802B5504(const char *name);
    /* Returns the registered project whose file name is name, or null. */
    Chao::CSD::CProject *fn_802B5498(const char *name);
    /* Returns whether project is still registered. */
    bool fn_802B5434(Chao::CSD::CProject *project);
    /* Appends entry. */
    void fn_802B53B0(const UnkEntry_801E7064 &entry);
    /* Releases the first cached project that is project (any project when project is null):
     * deletes it, removes its entry and returns true; returns false when there is none. */
    bool fn_802B52C0(Chao::CSD::CProject *project);
    /* Releases cached projects until at most one is left, and returns true. */
    bool fn_802B526C();

    /* 0x0 */ std::vector<UnkEntry_801E7064> field_0x0;
};
CHECK_SIZEOF(UnkObject_802B585C, 0xC);

#endif
