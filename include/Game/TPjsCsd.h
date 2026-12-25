#ifndef GAME_TPJSCSD_H
#define GAME_TPJSCSD_H

#include "Game/CSD/CTexList.h"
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

/* A queued motion of a TPjsCsd (placeholder name): fn_8003E388 allocates 0x2C bytes for it, clears
 * next, stores -1 in index and copies the motion's name and the flag. fn_8003FB10 selects the
 * motion by index when index is not negative, otherwise by name. */
struct UnkMotionRequest_8003E388 {
    /* 0x00 */ UnkMotionRequest_8003E388 *next;
    /* 0x04 */ s32 index;
    /* 0x08 */ char name[0x20];
    /* fn_8003FB10 gives the scene the motion-end action 0 when it is set and 1 when it is clear,
     * unless the scene has that action already. */
    /* 0x28 */ bool flag;
};
CHECK_SIZEOF(UnkMotionRequest_8003E388, 0x2C);

/* TPjsCsd (class name from RTTI): a CSD project with one named scene and a list of motions to
 * play on it one after another. The functions declared here are between 0x8003E388 and
 * 0x8004002C in the USA release, in Game/TPjsCsd.cpp; the descriptions come from the bodies. The
 * functions keep placeholder names; the member names are inferred. */
class TPjsCsd {
  public:
    /* The first queued motion; fn_8003FA08 clears it and the constructor leaves it alone. */
    /* 0x00 */ UnkMotionRequest_8003E388 *field_0x0;

    /* Clears the project pointer and constructs the texture list pointer. */
    TPjsCsd();
    /* Calls fn_8003E490. */
    virtual ~TPjsCsd();

    /* Returns false at once when there is a project already. Otherwise allocates and constructs a
     * Chao::CSD::CProject via Chao::CSD::GetMemoryAlloc() and loads it from the in-memory buffer
     * (data, size) with a null texture-directory path; when Load fails it calls fn_8003E490 and
     * returns false, otherwise it clears field_0x0 and field_0x50 and returns true (parameter and
     * result types inferred from the body and CsdOneShot::OnLoadComplete). */
    bool fn_8003E750(void *data, u32 size);
    /* Returns false at once when there is a project already. Otherwise creates the project and
     * loads the project file of that name (the name goes through fn_800423B8): when the load
     * fails it calls fn_8003E490 and returns false, otherwise it clears field_0x0 and field_0x50
     * and returns true (result type inferred: the body returns 0 or 1). */
    bool fn_8003FA08(const char *name);
    /* As fn_8003FA08, but once the project file has loaded it also attaches the textures of the
     * file textures to the new project (fn_800422A8) and returns true whatever that attachment
     * returns: true means only that the project loaded (result type inferred: the body returns 0
     * or 1). */
    bool fn_8003F938(const char *name, const char *textures);
    /* Appends a request for the motion of that name to the list (the type of flag is inferred from
     * the byte store). Unchecked contract: the allocation from AllocateMemory is used without a
     * null check, and motion is copied with strcpy into the 0x20-byte name, so it must be shorter
     * than 0x20 bytes. */
    void fn_8003E388(const char *motion, bool flag);
    /* Appends a request for the motion with that index to the list: the request's name is empty and
     * index holds the index (the parameter types are inferred from the stores). The allocation from
     * AllocateMemory is used without a null check. */
    void fn_8003E414(s32 index, bool flag);
    /* Empties the list of motions (name inferred). The linker stripped it from the game. The E3
     * 2005 prototype (G9SJ8P) has it at 0x80055164: the two test menus there,
     * TAdvEEEMediaStageSelect and TAdvTestRomStageSelect, call it before they queue a motion. */
    void ClearMotions();
    /* Starts the first queued motion: selects it on the scene named m_sceneName, creating the
     * scene with that motion when the project does not have it. When the scene exists after
     * that, sets its motion-end action from the request's flag, sets its frame to 0, resumes it
     * and removes the request from the list. Returns false when nothing is queued, otherwise
     * true (result type inferred). */
    bool fn_8003FB10();
    /* Draws the project when there is one and the byte at 0x805E3780 (USA) is set. */
    void fn_8003FDF4();
    /* Without a project, returns false and leaves field_0x50 unchanged. Otherwise updates the
     * project by the default step; when the scene's last frame has reached the motion's end it
     * starts the next queued motion (fn_8003FB10). field_0x50 then becomes false when the scene is
     * missing or its motion has ended with nothing queued, and true otherwise. Returns false
     * without a scene, otherwise true (result type inferred). */
    bool fn_8003FE2C();
    /* With a project: frees the queued requests, replaces the texture list pointer by the null
     * one at 0x805EE110 (USA), deletes the project and clears its pointer. */
    void fn_8003E490();
    /* The project's scene named m_sceneName, or the null scene pointer lbl_805EE118 when there
     * is no project. */
    Chao::CSD::RCPtr<Chao::CSD::CScene> fn_8003FAC4() const;
    /* Copies name, which must be shorter than 0x40 bytes, into m_sceneName. Matching workaround: an
     * inferred inline member (name inferred), of which no copy is known. TGiHissatu's LoadProjects
     * (USA (GUPE8P) 0x800BD9B0) stays a call in the constructor of its own file (0x800BDF90), which
     * the compiler does only to a function that contains a call that could be expanded as well.
     * Revisit when a release with a copy turns up. */
    void SetSceneName(const char *name) {
        strcpy(m_sceneName, name);
    }

    /* 0x08 */ Chao::CSD::CProject *m_project;
    /* 0x0C */ Chao::CSD::RCPtr<Chao::CSD::CTexList> m_texList;
    /* 0x10 */ char m_sceneName[0x40]; /* the size is the gap to field_0x50 */
    /* 0x50 */ bool field_0x50;
};
CHECK_SIZEOF(TPjsCsd, 0x54);

/* While it is zero, TPjsCsd::fn_8003FDF4 draws nothing and TGiNumberDisplay::fn_800BC7BC returns
 * without drawing (placeholder name; it starts as 1 and nothing in the game writes it). */
extern u8 lbl_805E3780;

#endif
