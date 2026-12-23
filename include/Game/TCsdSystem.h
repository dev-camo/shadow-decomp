#ifndef GAME_TCSDSYSTEM_H
#define GAME_TCSDSYSTEM_H

#include "Game/CSD/CMemoryAlloc.h"
#include "Game/Singleton.h"
#include "layout_check.h"

namespace Chao {
namespace CSD {
class CNode;
class CProject;
class CScene;
class CSceneList;
class CTexList;
template <class T> class RCPtr;
} // namespace CSD
} // namespace Chao

struct RwTexDictionary;

/* The game's allocator for the CSD library (class name and both bases from RTTI). The list of its
 * bases (USA (GUPE8P) 0x8051CFA0) names the last one first and has offset 0 for both, so the empty
 * Singleton is the first base. Instance creates the one object, whose constructor sets the library
 * up and makes the object its allocator. Its allocations come from fn_80049B90 with kind 1 and go
 * back through fn_80049B34. The class also has the helpers that attach texture lists to projects
 * and name project files. Defined in Game/TCsdSystem.cpp; the game's copy of Instance is in
 * Game/TPjsCsd.cpp, the first file that calls it. */
class TCsdSystem
    : public Sonicteam::System::Singleton<TCsdSystem, Sonicteam::System::CreateStatic<TCsdSystem> >,
      public Chao::CSD::CMemoryAlloc {
  public:
    TCsdSystem();
    virtual ~TCsdSystem();
    virtual void *Alloc(size_t size);
    virtual void Free(void *ptr);

    /* When project and dict are both non-null, creates a texture list of type '.RW2'
     * (0x2E525732), loads dict into it through the list's virtual function at 0x14 and, when that
     * returns non-zero, gives the list to the project with SetTexList. Returns 0 (behaviour from
     * its body; the return type is inferred). Static (inferred): its body uses no object, and its
     * callers call Instance first and discard the result, as a call of a static member function
     * through the object compiles. */
    static int fn_800421BC(Chao::CSD::CProject *project, RwTexDictionary *dict);
    /* When project is non-null, opens name via fn_80051810 and tests it through
     * UnkFileManager_800371D8::Instance(); if present, creates a '.RWT' (0x2E525754) texture list,
     * loads the resolved path with CTexList::LoadFile, attaches it to project via
     * CProject::SetTexList, releases the handle via fn_80051830, and returns true; otherwise
     * returns false (return type bool inferred from 0/1 returns). Static (inferred) for the same
     * reason as fn_800421BC. */
    static bool fn_800422A8(Chao::CSD::CProject *project, const char *name);
    /* Formats the file name of the CSD project name ("%s.GNCP") into a static buffer and returns
     * the buffer (behaviour inferred from its body, which reads neither the object nor arg2; the
     * callers pass 1 as arg2). */
    const char *fn_8004237C(const char *name, int arg2);
    /* Formats name with "%s.gncp" into a static buffer of its own and returns the buffer
     * (behaviour from its body, which reads neither the object nor arg2; the callers pass 0 as
     * arg2). */
    const char *fn_800423B8(const char *name, int arg2);
};
CHECK_SIZEOF(TCsdSystem, 0x4);

/* A texture list pointer that holds no texture list (placeholder name): the TCsdSystem constructor
 * assigns it a pointer made from a null texture list, and TPjsCsd::fn_8003E490 gives it to its
 * texture list pointer. */
extern Chao::CSD::RCPtr<Chao::CSD::CTexList> lbl_805EE110;

/* A scene list pointer that holds no scene list (placeholder name): the TCsdSystem constructor
 * assigns it, and UnkSceneTourList_8003CEF8::fn_8003CEF8 compares the scene list it is given with
 * it. */
extern Chao::CSD::RCPtr<Chao::CSD::CSceneList> lbl_805EE114;

/* A scene pointer that holds no scene (placeholder name): the TCsdSystem constructor assigns it a
 * pointer made from a null scene, and the game's files compare the scenes they look up with it. */
extern Chao::CSD::RCPtr<Chao::CSD::CScene> lbl_805EE118;

/* A node pointer that holds no node (placeholder name): the TCsdSystem constructor assigns it a
 * pointer made from a null node, and the pause screen's files compare the nodes they look up with
 * it. */
extern Chao::CSD::RCPtr<Chao::CSD::CNode> lbl_805EE11C;

#endif
