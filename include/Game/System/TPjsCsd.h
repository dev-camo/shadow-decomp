#ifndef GAME_SYSTEM_TPJSCSD_H
#define GAME_SYSTEM_TPJSCSD_H

#include "Game/CSD/csdTexList.h"
#include "Game/CSD/csdRCObject.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

namespace Chao {
namespace CSD {
class CProject;
class CScene;
} // namespace CSD
} // namespace Chao

/* TPjsCsd (class name from RTTI): a CSD project with one named scene and a list of motions to play
 * on it one after another. The functions declared here are between 0x8003E388 and 0x8004002C in the
 * USA release, in TPjsCsd.cpp. The names of the functions and members are inferred from the
 * bodies. */
class TPjsCsd {
  public:
    /* A queued motion (struct name inferred). StartNextMotion selects the motion by index when
     * index is not negative, otherwise by name. */
    struct MotionRequest {
        /* 0x00 */ MotionRequest *next;
        /* 0x04 */ s32 index;
        /* 0x08 */ char name[0x20];
        /* StartNextMotion makes the scene play the motion once when it is set and repeat it when it
         * is clear. */
        /* 0x28 */ bool isOnce;
    };

    /* The first queued motion; the functions that load a project clear it and the constructor
     * leaves it alone. */
    /* 0x00 */ MotionRequest *m_firstMotion;

    /* Clears the project pointer and constructs the texture list pointer. */
    TPjsCsd();
    /* Calls Unload. */
    virtual ~TPjsCsd();

    /* Returns false at once when there is a project already. Otherwise allocates and constructs a
     * Chao::CSD::CProject via Chao::CSD::GetMemoryAlloc() and loads it from the in-memory buffer
     * (data, size) with a null texture-directory path; when that fails it calls Unload and returns
     * false, otherwise it clears m_firstMotion and m_isPlaying and returns true (parameter and
     * result types inferred from the body and CsdOneShot::OnLoadComplete). */
    bool Load(void *data, u32 size);
    /* Returns false at once when there is a project already. Otherwise creates the project and
     * loads the project file of that name (TCsdSystem::GetProjectFileName adds the extension): when
     * the load fails it calls Unload and returns false, otherwise it clears m_firstMotion and
     * m_isPlaying and returns true (result type inferred: the body returns 0 or 1). */
    bool LoadFile(const char *name);
    /* As the function above, but once the project file has loaded it also attaches the textures of
     * the file textures to the new project (TCsdSystem::LoadTexDictionary) and returns true
     * whatever that attachment returns: true means only that the project loaded (result type
     * inferred: the body returns 0 or 1). */
    bool LoadFile(const char *name, const char *textures);
    /* Appends the motion of that name to the list. Unchecked contract: the allocation from
     * AllocateMemory is used without a null check, and motion is copied with strcpy into the
     * 0x20-byte name, so it must be shorter than 0x20 bytes. */
    void AddMotion(const char *motion, bool isOnce);
    /* Appends the motion with that index to the list; the request's name is empty (the parameter
     * types are inferred from the stores). The allocation from AllocateMemory is used without a
     * null check. Not an overload of AddMotion: NpcNameDisplay's call with the index 0 would be
     * ambiguous then. */
    void AddMotionByIndex(s32 index, bool isOnce);
    /* Empties the list of motions (name inferred). The linker stripped it from the game. The E3
     * 2005 prototype (G9SJ8P) has it at 0x80055164: the two test menus there,
     * TAdvEEEMediaStageSelect and TAdvTestRomStageSelect, call it before they queue a motion. */
    void ClearMotions();
    /* Starts the first queued motion: selects it on the scene named m_sceneName, creating the scene
     * with that motion when the project does not have it. When the scene exists after that, sets
     * what it does at the motion's end from the request's isOnce, sets its frame to 0, resumes it
     * and removes the request from the list. Returns false when nothing is queued, otherwise true
     * (result type inferred). */
    bool StartNextMotion();
    /* Draws the project when there is one and g_isCsdDrawEnabled is set. */
    void Draw();
    /* Without a project, returns false and leaves m_isPlaying unchanged. Otherwise updates the
     * project by the default step; when the scene's last frame has reached the motion's end it
     * starts the next queued motion. m_isPlaying then becomes false when the scene is missing or
     * its motion has ended with nothing queued, and true otherwise. Returns false without a scene,
     * otherwise true (result type inferred). */
    bool Update();
    /* With a project: frees the queued requests, replaces the texture list pointer by
     * g_nullTexList, deletes the project and clears its pointer. */
    void Unload();
    /* The project's scene named m_sceneName, or g_nullScene when there is no project. */
    Chao::CSD::RCPtr<Chao::CSD::CScene> GetScene() const;
    /* Copies name, which must be shorter than 0x40 bytes, into m_sceneName. Matching workaround: an
     * inferred inline member (name inferred), of which no copy is known. TGiHissatu's LoadProjects
     * (USA (GUPE8P) 0x800BD9B0) stays a call in the constructor of its own file (0x800BDF90), which
     * the compiler does only to a function that contains a call that could be expanded as well.
     * Revisit when a release with a copy turns up. */
    void SetSceneName(const char *name) {
        strcpy(m_sceneName, name);
    }
    /* Whether there is a project. Matching workaround: an inferred inline member (name inferred).
     * In Unload the PS2 release (SLUS-21261) makes a bool of the pointer before it tests it
     * (0x461074), as for the result of a function; the other functions of this class test the
     * pointer. Revisit when a release with a copy turns up. */
    bool IsLoaded() const {
        return m_project ? true : false;
    }

    /* 0x08 */ Chao::CSD::CProject *m_project;
    /* 0x0C */ Chao::CSD::RCPtr<Chao::CSD::CTexList> m_texList;
    /* 0x10 */ char m_sceneName[0x40]; /* the size is the gap to m_isPlaying */
    /* Whether the scene had a motion to play at the last Update. */
    /* 0x50 */ bool m_isPlaying;
};
CHECK_SIZEOF(TPjsCsd, 0x54);
CHECK_SIZEOF(TPjsCsd::MotionRequest, 0x2C);

/* While it is false, TPjsCsd::Draw draws nothing and TGiNumberDisplay::Draw returns without
 * drawing. It starts as true and nothing in the game writes it. The name and the type are inferred:
 * the code only tests the byte. */
extern bool g_isCsdDrawEnabled;

#endif
