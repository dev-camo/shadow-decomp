/* UnkObject_802B585C, the cache of loaded CSD projects that the advertise-mode phases load their
 * screens through (original class and file names unknown). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/UnkObject_802B585C.h"
#include "Game/CSD/csdmProject.h"
#include "Game/TCsdSystem.h"
#include "Game/TGameInfomation.h"

using Chao::CSD::CProject;
using Chao::CSD::CTexList;
using Chao::CSD::RCPtr;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

typedef std::vector<UnkEntry_801E7064>::iterator UnkEntryIterator;

/* Resolves a project file name through the CSD system (behaviour from its single call). */
static const char *fn_802B5234(const char *name);

UnkObject_802B585C::UnkObject_802B585C() {
    field_0x0.reserve(4);
}

void UnkObject_802B585C::fn_802B5858() {}

void UnkObject_802B585C::fn_802B5838() {
    fn_802B57FC();
}

void UnkObject_802B585C::fn_802B57FC() {
    while (fn_802B52C0(0)) {
    }
}

void UnkObject_802B585C::fn_802B5760(CProject *keep, const char *name) {
    UnkEntryIterator entry = field_0x0.begin();
    while (entry != field_0x0.end()) {
        if (entry->project != keep) {
            delete entry->project;
            /* Matching workaround: the original keeps using entry after erase, which with the
             * game's vector (whose iterators are pointers) leaves it at the next element.
             * Portable builds take erase's result and add one register copy. Revisit if the
             * vector implementation changes. */
#ifdef SHADOW_MATCHING
            field_0x0.erase(entry);
#else
            entry = field_0x0.erase(entry);
#endif
        } else {
            entry++;
        }
    }
    TCsdSystem::fn_800422A8(keep, fn_800C02CC(name));
}

CProject *UnkObject_802B585C::fn_802B5504(const char *name) {
    UnkEntry_801E7064 entry;
    entry.name = fn_802B5234(name);

    CProject *found = fn_802B5498(entry.name.c_str());
    if (found != 0) {
        return found;
    }

    //! @bug Both failure returns below leave the new project allocated: nothing deletes
    //! entry.project before the function returns null.
    entry.project = new CProject;
    fn_802B526C();
    while (!entry.project->LoadFile(entry.name.c_str())) {
        if (!fn_802B52C0(0)) {
            return 0;
        }
    }

    if (entry.project->GetTexList() == lbl_805EE110) {
        RCPtr<CTexList> texList = Chao::CSD::CreateTexList('.RWT');
        /* Matching workaround: comma expression sequences fn_800C02CC(name) ahead of
         * texList->LoadFile in the while condition. Writing
         * while (!texList->LoadFile(fn_800C02CC(name))) directly makes GC/2.7 expand
         * RCPtr::operator->() (keeping CTexList* in r29) before calling fn_800C02CC (USA
         * 0x802B56B0, control: 556 B / 94.75%, +1 mr r3, r29); changing RCPtr::operator->() to a
         * ternary regresses seven matched units, and while (true) drops the bottom-tested loop
         * branch. Revisit if the original loop or helper form is recovered. */
        const char *txdPath;
        while ((txdPath = fn_800C02CC(name)), !texList->LoadFile(txdPath)) {
            if (!fn_802B52C0(0)) {
                return 0;
            }
        }
        entry.project->SetTexList(texList);
    }

    fn_802B53B0(entry);
    return entry.project;
}

CProject *UnkObject_802B585C::fn_802B5498(const char *name) {
    for (UnkEntryIterator entry = field_0x0.begin(); entry != field_0x0.end(); entry++) {
        if (entry->name == name) {
            return entry->project;
        }
    }
    return 0;
}

bool UnkObject_802B585C::fn_802B5434(CProject *project) {
    for (UnkEntryIterator entry = field_0x0.begin(); entry != field_0x0.end(); entry++) {
        if (entry->project == project) {
            return true;
        }
    }
    return false;
}

void UnkObject_802B585C::fn_802B53B0(const UnkEntry_801E7064 &entry) {
    field_0x0.push_back(entry);
}

bool UnkObject_802B585C::fn_802B52C0(CProject *project) {
    for (UnkEntryIterator entry = field_0x0.begin(); entry != field_0x0.end(); entry++) {
        if (entry->project == project || project == 0) {
            delete entry->project;
            field_0x0.erase(entry);
            return true;
        }
    }
    return false;
}

bool UnkObject_802B585C::fn_802B526C() {
    while (field_0x0.size() >= 2) {
        fn_802B52C0(0);
    }
    return true;
}

static const char *fn_802B5234(const char *name) {
    return Singleton<TCsdSystem, CreateStatic<TCsdSystem> >::Instance()->fn_800423B8(name, 0);
}
