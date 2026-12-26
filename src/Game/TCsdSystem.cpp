/* TCsdSystem (class name from RTTI): the game's allocator for the CSD library, the helpers that
 * attach texture lists to projects and name project files, and the null pointers the game
 * compares its look-ups with. Definitions are in reverse address order (deferred inlining emits
 * the last definition first); the library copies follow their first user. */
#include "Game/TCsdSystem.h"
#include "Game/CSD/CTexListRW.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/RsFramework.h"
#include <cstdio>

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::CSceneList;
using Chao::CSD::CTexList;
using Chao::CSD::RCPtr;

/* The null pointers (placeholder names; see TCsdSystem.h). */
RCPtr<CTexList> lbl_805EE110;
RCPtr<CSceneList> lbl_805EE114;
RCPtr<CScene> lbl_805EE118;
RCPtr<CNode> lbl_805EE11C;

/* Sets up the library for a 640 x 480 screen, makes this object its allocator and resets the null
 * pointers. */
TCsdSystem::TCsdSystem() {
    Chao::CSD::InitLibraryRW(640.0f, 480.0f);
    Chao::CSD::SetMemoryAlloc(this);
    lbl_805EE110 = RCPtr<CTexList>(NULL);
    lbl_805EE114 = RCPtr<CSceneList>(NULL);
    lbl_805EE118 = RCPtr<CScene>(NULL);
    lbl_805EE11C = RCPtr<CNode>(NULL);
}

TCsdSystem::~TCsdSystem() {
    Chao::CSD::TermLibraryRW();
}

void *TCsdSystem::Alloc(size_t size) {
    return AllocateMemory(size, HEAP_EVENT);
}

void TCsdSystem::Free(void *ptr) {
    FreeMemory(ptr);
}

/* fn_800423B8 and fn_8004237C write name and an extension into a static buffer with sprintf and
 * return it. Unchecked contract: name is non-null and short enough for the buffer with its
 * extension and terminator, and the result is used before the next call. */
const char *TCsdSystem::fn_800423B8(const char *name, int arg2) {
    static char s_fileName[0x40];

    sprintf(s_fileName, "%s.gncp", name);
    return s_fileName;
}

const char *TCsdSystem::fn_8004237C(const char *name, int arg2) {
    static char s_fileName[0x40];

    sprintf(s_fileName, "%s.GNCP", name);
    return s_fileName;
}

bool TCsdSystem::fn_800422A8(CProject *project, const char *name) {
    if (project != NULL) {
        char *path = RsPathnameCreate(name);
        FileManager *manager = FileManager::Instance();
        if (manager->m_exists(path)) {
            RCPtr<CTexList> texList = Chao::CSD::CreateTexList(0x2E525754);
            texList->LoadFile(path);
            project->SetTexList(texList);
            RsPathnameDestroy(path);
            return true;
        }
        RsPathnameDestroy(path);
    }
    return false;
}

int TCsdSystem::fn_800421BC(CProject *project, RwTexDictionary *dict) {
    if (project != NULL && dict != NULL) {
        RCPtr<CTexList> texList = Chao::CSD::CreateTexList(0x2E525732);
        if (texList->Load(dict, 0)) {
            project->SetTexList(texList);
        }
    }
    return 0;
}
