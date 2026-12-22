/* TCsdSystem (class name from RTTI): the game's allocator for the CSD library, the helpers that
 * attach texture lists to projects and name project files, and the null pointers the game
 * compares its look-ups with. Definitions are in reverse address order (deferred inlining emits
 * the last definition first); the library copies follow their first user.
 *
 * Residual (NonMatching): 40 of the 46 functions match. Six RCPtr assignment copies (USA (GUPE8P)
 * 0x800425FC, 0x8004284C, 0x80042E98, 0x80042FBC, 0x8004340C and 0x80043638) differ only in the
 * line number RCObject's operator new passes with "csdRCObject.h" (410 for the copies with a
 * release policy and 428 for the others in the game). The object also has the vtables and RTTI
 * of the holders' CFunctorBase classes, which the game's file does not have, and copies of
 * library functions and vtables that earlier files keep. */
#include "Game/TCsdSystem.h"
#include "Game/CSD/CTexListRW.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkFilePath_80051810.h"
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
    fn_80361CF8();
}

void *TCsdSystem::Alloc(size_t size) {
    return fn_80049B90(size, 1);
}

void TCsdSystem::Free(void *ptr) {
    fn_80049B34(ptr);
}

/* fn_800423B8 and fn_8004237C write name and an extension into a static buffer (0x40 and 0x50
 * bytes) with sprintf and return it. Unchecked contract: name is non-null and short enough for
 * the buffer with its extension and terminator, and the result is used before the next call. */
const char *TCsdSystem::fn_800423B8(const char *name, int arg2) {
    static char s_fileName[0x40];

    sprintf(s_fileName, "%s.gncp", name);
    return s_fileName;
}

const char *TCsdSystem::fn_8004237C(const char *name, int arg2) {
    static char s_fileName[0x50];

    sprintf(s_fileName, "%s.GNCP", name);
    return s_fileName;
}

bool TCsdSystem::fn_800422A8(CProject *project, const char *name) {
    if (project != NULL) {
        char *path = fn_80051810(name);
        UnkFileManager_800371D8 *manager = UnkFileManager_800371D8::Instance();
        if (manager->m_exists(path)) {
            RCPtr<CTexList> texList = Chao::CSD::CreateTexList(0x2E525754);
            texList->LoadFile(path);
            project->SetTexList(texList);
            fn_80051830(path);
            return true;
        }
        fn_80051830(path);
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
