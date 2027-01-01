/* TCsdSystem (class name from RTTI): the game's allocator for the CSD library, the helpers that
 * attach texture lists to projects and name project files, and the null pointers the game compares
 * its look-ups with. File name inferred from the class, without its T (see VehicleCar.cpp).
 * Definitions are in reverse address order (deferred inlining emits the last definition first); the
 * library copies follow their first user. */
#include "Game/System/CsdSystem.h"
#include "Game/CSD/csdTexListRW.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/System/AllocateMemory.h"
#include "Game/System/FileManager.h"
#include "Game/System/RsFramework.h"
#include <cstdio>

using Chao::CSD::CNode;
using Chao::CSD::CProject;
using Chao::CSD::CScene;
using Chao::CSD::CSceneList;
using Chao::CSD::CTexList;
using Chao::CSD::RCPtr;

/* The null pointers (see CsdSystem.h). */
RCPtr<CTexList> g_nullTexList;
RCPtr<CSceneList> g_nullSceneList;
RCPtr<CScene> g_nullScene;
RCPtr<CNode> g_nullNode;

/* Sets up the library for a 640 x 480 screen, makes this object its allocator and resets the null
 * pointers. */
TCsdSystem::TCsdSystem() {
    Chao::CSD::InitLibraryRW(640.0f, 480.0f);
    Chao::CSD::SetMemoryAlloc(this);
    g_nullTexList = RCPtr<CTexList>(NULL);
    g_nullSceneList = RCPtr<CSceneList>(NULL);
    g_nullScene = RCPtr<CScene>(NULL);
    g_nullNode = RCPtr<CNode>(NULL);
}

TCsdSystem::~TCsdSystem() {
    Chao::CSD::TermLibraryRW();
}

void *TCsdSystem::Alloc(size_t size, const char *, int) {
    return AllocateMemory(size, HEAP_EVENT);
}

void TCsdSystem::Free(void *ptr) {
    FreeMemory(ptr);
}

/* GetProjectFileName and GetProjectResourceName write name and an extension into a static buffer
 * with sprintf and return it. Unchecked contract: name is non-null and short enough for the buffer
 * with its extension and terminator, and the result is used before the next call. */
const char *TCsdSystem::GetProjectFileName(const char *name, bool isResourceName) {
    static char s_fileName[0x40];

    sprintf(s_fileName, "%s.gncp", name);
    return s_fileName;
}

const char *TCsdSystem::GetProjectResourceName(const char *name, bool isResourceName) {
    static char s_fileName[0x40];

    sprintf(s_fileName, "%s.GNCP", name);
    return s_fileName;
}

bool TCsdSystem::LoadTexDictionary(CProject *project, const char *name) {
    if (project) {
        char *path = RsPathnameCreate(name);
        if (FileManager::Instance()->HasFile(path)) {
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

bool TCsdSystem::SetTexDictionary(CProject *project, RwTexDictionary *dict) {
    if (project && dict) {
        RCPtr<CTexList> texList = Chao::CSD::CreateTexList(0x2E525732);
        if (texList->Load(dict, 0)) {
            project->SetTexList(texList);
        }
    }
    return false;
}
