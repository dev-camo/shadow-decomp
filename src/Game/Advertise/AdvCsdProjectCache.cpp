/* CsdProjectCache, the cache of loaded CSD projects that the advertise-mode phases load their
 * screens through (class, method and static helper names inferred from use). The file name is
 * inferred from the class and the link order: the file stands between AdvBase.cpp and AdvFolder.cpp
 * in USA (GUPE8P) and in the PS2 release (SLUS-21261), so it begins with Adv. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Advertise/AdvCsdProjectCache.h"
#include "Game/CSD/csdmProject.h"
#include "Game/System/CsdSystem.h"
#include "Game/GameInfo/GameInfomation.h"

using Chao::CSD::CProject;
using Chao::CSD::CTexList;
using Chao::CSD::RCPtr;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

typedef std::vector<CsdProjectCacheEntry>::iterator CsdProjectCacheIterator;

/* Returns the file name of the CSD project name (name.gncp), formatted into a static buffer through
 * TCsdSystem::GetProjectFileName (name inferred from its single call). */
static const char *GetProjectFileName(const char *name);

CsdProjectCache::CsdProjectCache() {
    m_entries.reserve(4);
}

void CsdProjectCache::Initialize() {}

void CsdProjectCache::Finalize() {
    ReleaseAll();
}

void CsdProjectCache::ReleaseAll() {
    while (Release(0)) {
    }
}

void CsdProjectCache::ReloadTexList(CProject *keep, const char *name) {
    CsdProjectCacheIterator entry = m_entries.begin();
    while (entry != m_entries.end()) {
        if (entry->project != keep) {
            delete entry->project;
            /* Matching workaround: the original keeps using entry after erase, which with the
             * game's vector (whose iterators are pointers) leaves it at the next element.
             * Portable builds take erase's result and add one register copy. Revisit if the
             * vector implementation changes. */
#ifdef SHADOW_MATCHING
            m_entries.erase(entry);
#else
            entry = m_entries.erase(entry);
#endif
        } else {
            entry++;
        }
    }
    TCsdSystem::LoadTexDictionary(keep, GetLocalizedTxdFileName(name));
}

CProject *CsdProjectCache::Load(const char *name) {
    CsdProjectCacheEntry entry;
    entry.name = GetProjectFileName(name);

    CProject *found = Find(entry.name.c_str());
    if (found) {
        return found;
    }

    //! @bug Both failure returns below leave the new project allocated: nothing deletes
    //! entry.project before the function returns null.
    entry.project = new CProject;
    TrimCache();
    while (entry.project->LoadFile(entry.name.c_str()) == 0) {
        if (Release(0) == false) {
            return 0;
        }
    }

    if (entry.project->GetTexList() == g_nullTexList) {
        RCPtr<CTexList> texList = Chao::CSD::CreateTexList('.RWT');
        /* Matching workaround: comma expression sequences GetLocalizedTxdFileName(name) ahead of
         * texList->LoadFile on each iteration of the bottom-tested while loop. Writing
         * while (!texList->LoadFile(GetLocalizedTxdFileName(name))) directly makes GC/2.7 expand
         * RCPtr::operator->() (keeping CTexList* in r29) before that call (USA 0x802B56B0,
         * control: 556 B / 94.75%, +1 mr r3, r29), and a separate path local in a while (true)
         * body drops the entry branch (548 B). Revisit if the original loop or helper form is
         * recovered. */
        const char *txdPath;
        while ((txdPath = GetLocalizedTxdFileName(name)), texList->LoadFile(txdPath) == 0) {
            if (Release(0) == false) {
                return 0;
            }
        }
        entry.project->SetTexList(texList);
    }

    Register(entry);
    return entry.project;
}

CProject *CsdProjectCache::Find(const char *name) {
    for (CsdProjectCacheIterator entry = m_entries.begin(); entry != m_entries.end(); entry++) {
        if (entry->name == name) {
            return entry->project;
        }
    }
    return 0;
}

bool CsdProjectCache::Contains(CProject *project) {
    for (CsdProjectCacheIterator entry = m_entries.begin(); entry != m_entries.end(); entry++) {
        if (entry->project == project) {
            return true;
        }
    }
    return false;
}

void CsdProjectCache::Register(const CsdProjectCacheEntry &entry) {
    m_entries.push_back(entry);
}

bool CsdProjectCache::Release(CProject *project) {
    for (CsdProjectCacheIterator entry = m_entries.begin(); entry != m_entries.end(); entry++) {
        if (entry->project == project || !project) {
            delete entry->project;
            m_entries.erase(entry);
            return true;
        }
    }
    return false;
}

bool CsdProjectCache::TrimCache() {
    while (m_entries.size() >= 2) {
        Release(0);
    }
    return true;
}

static const char *GetProjectFileName(const char *name) {
    return Singleton<TCsdSystem, CreateStatic<TCsdSystem> >::Instance()->GetProjectFileName(name,
                                                                                            false);
}
