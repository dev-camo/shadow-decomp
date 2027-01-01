#ifndef GAME_ADVERTISE_ADVCSDPROJECTCACHE_H
#define GAME_ADVERTISE_ADVCSDPROJECTCACHE_H

#include <dolphin/types.h>
#include <string>
#include <vector>
#include "layout_check.h"

namespace Chao {
namespace CSD {
class CProject;
}
} // namespace Chao

/* An element of CsdProjectCache's vector (struct and member names inferred from use): a loaded CSD
 * project and the file name it was loaded from. */
struct CsdProjectCacheEntry {
    /* 0x0 */ std::string name;
    /* 0xC */ Chao::CSD::CProject *project;
};
CHECK_SIZEOF(CsdProjectCacheEntry, 0x10);

/* A cache of loaded CSD projects, keyed by file name (class, method and member names inferred from
 * use; the original class name is unknown). The advertise-mode phases load their projects through
 * it, and it keeps at most one project besides the one being loaded. */
class CsdProjectCache {
  public:
    /* Constructs the vector and reserves 4 elements. */
    CsdProjectCache();
    /* Does nothing (called by AdvReal::AdvFolder::Initialize; behaviour from its empty body). */
    void Initialize();
    /* Releases every cached project (called by AdvReal::AdvFolder::Finalize; calls ReleaseAll). */
    void Finalize();
    /* Releases every cached project. */
    void ReleaseAll();
    /* Releases every cached project except keep, then loads the texture list for name (with the
     * language suffix and ".txd" from GetLocalizedTxdFileName) into keep
     * (TCsdSystem::LoadTexDictionary). */
    void ReloadTexList(Chao::CSD::CProject *keep, const char *name);
    /* Returns the CSD project registered under name. When there is none, it creates a CProject,
     * loads it and its texture list from files derived from name and registers it; returns null
     * when that fails (behaviour inferred from its calls). */
    Chao::CSD::CProject *Load(const char *name);
    /* Returns the registered project whose file name is name, or null. */
    Chao::CSD::CProject *Find(const char *name);
    /* Returns whether project is still registered. */
    bool Contains(Chao::CSD::CProject *project);
    /* Appends entry. */
    void Register(const CsdProjectCacheEntry &entry);
    /* Releases the first cached project that is project (any project when project is null):
     * deletes it, removes its entry and returns true; returns false when there is none. */
    bool Release(Chao::CSD::CProject *project);
    /* Releases cached projects until at most one is left, and returns true. */
    bool TrimCache();

    /* 0x0 */ std::vector<CsdProjectCacheEntry> m_entries;
};
CHECK_SIZEOF(CsdProjectCache, 0xC);

#endif
