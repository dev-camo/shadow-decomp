#ifndef GAME_SYSTEM_TCSDSYSTEM_H
#define GAME_SYSTEM_TCSDSYSTEM_H

#include "Game/CSD/csdMemoryAlloc.h"
#include "Game/System/Singleton.h"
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
 * up and makes the object its allocator. Its allocations come from AllocateMemory (HEAP_EVENT) and
 * go back through FreeMemory. The class also has the helpers that attach texture lists to projects
 * and name project files. Defined in TCsdSystem.cpp; the game's copy of Instance is in
 * TPjsCsd.cpp, the first file that calls it. */
class TCsdSystem
    : public Sonicteam::System::Singleton<TCsdSystem, Sonicteam::System::CreateStatic<TCsdSystem> >,
      public Chao::CSD::CMemoryAlloc {
  public:
    TCsdSystem();
    virtual ~TCsdSystem();
    virtual void *Alloc(size_t size, const char *file, int line);
    virtual void Free(void *ptr);

    /* When project and dict are both non-null, creates a texture list of type '.RW2' (0x2E525732),
     * loads dict into it through the list's virtual function at 0x14 and, when that returns
     * non-zero, gives the list to the project with SetTexList. Always returns false: the type of
     * the result is that of the North American Xbox release, which sets a byte (0x186F0). Static:
     * that release passes both parameters on the stack and no object, while the callers call
     * Instance first, as a call of a static member function through the object compiles. */
    static bool SetTexDictionary(Chao::CSD::CProject *project, RwTexDictionary *dict);
    /* When project is non-null and the file manager finds the file name, in the form that
     * RsPathnameCreate gives it, creates a '.RWT' (0x2E525754) texture list, loads the file with
     * CTexList::LoadFile, attaches the list to project via CProject::SetTexList and returns true;
     * otherwise returns false. Static for the same reason as SetTexDictionary (0x18920 in the North
     * American Xbox release). */
    static bool LoadTexDictionary(Chao::CSD::CProject *project, const char *name);
    /* Returns the name of the CSD project name in a resource archive ("%s.GNCP"), written into a
     * static buffer. isResourceName is unread here. In the North American Xbox release (0x18550)
     * the function makes a path of the name (RsPathnameCreate) when it is false; the callers pass
     * true. */
    const char *GetProjectResourceName(const char *name, bool isResourceName);
    /* Returns the file name of the CSD project name on the disc ("%s.gncp"), written into a static
     * buffer of its own. isResourceName is as above (0x184F0 in the North American Xbox release);
     * the callers pass false. */
    const char *GetProjectFileName(const char *name, bool isResourceName);
};
CHECK_SIZEOF(TCsdSystem, 0x4);

/* A texture list pointer that holds no texture list (name inferred): the TCsdSystem constructor
 * assigns it a pointer made from a null texture list, and TPjsCsd::Unload gives it to its texture
 * list pointer. */
extern Chao::CSD::RCPtr<Chao::CSD::CTexList> g_nullTexList;

/* A scene list pointer that holds no scene list (name inferred): the TCsdSystem constructor assigns
 * it, and TPjsSceneTourList::AddScenes compares the scene list it is given with it. */
extern Chao::CSD::RCPtr<Chao::CSD::CSceneList> g_nullSceneList;

/* A scene pointer that holds no scene (name inferred): the TCsdSystem constructor assigns it a
 * pointer made from a null scene, and the game's files compare the scenes they look up with it. */
extern Chao::CSD::RCPtr<Chao::CSD::CScene> g_nullScene;

/* A node pointer that holds no node (name inferred): the TCsdSystem constructor assigns it a
 * pointer made from a null node, and the pause screen's files compare the nodes they look up with
 * it. */
extern Chao::CSD::RCPtr<Chao::CSD::CNode> g_nullNode;

#endif
