#ifndef GAME_EVENT_PJSSCENETOUR_H
#define GAME_EVENT_PJSSCENETOUR_H

#include <dolphin/types.h>
#include <string>
#include <vector>
#include "boost/shared_ptr.hpp"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "layout_check.h"

/* TPjsSceneTour: a CSD scene with a queue of motions to play on it one after another. The class
 * name comes from RTTI: the boost::shared_ptr control block whose RTTI names
 * sp_counted_base_impl<TPjsSceneTour *, boost::checked_deleter<TPjsSceneTour>> (vtable at USA
 * (GUPE8P) 0x8051CF70) deletes it through this class's destructor (checked_delete at 0x8003D328
 * calls 0x8003D34C). Its functions are in Csd.cpp. The names of the functions and members are
 * inferred from the bodies. */
class TPjsSceneTour {
  public:
    /* Whether a queued motion plays once or over and over. An enumeration in the original too: the
     * value is a word in the GameCube releases and a single byte in the PS2 release (SLUS-21261,
     * stored at 0x460D20), as the enumerations of the two compilers are. The names are inferred. */
    enum Repeat { REPEAT_ONCE = 1, REPEAT_LOOP = 2 };

    /* A motion waiting in the queue: its name and how it plays (struct name inferred). */
    struct MotionRequest {
        /* 0x00 */ std::string motion;
        /* 0x0C */ Repeat repeat;
    };

    /* Leaves the queue and the scene pointer empty; it does not store m_isStopped. Unchecked
     * contract: IsMotionFinished (through Update) reads m_isStopped and, when it is clear, the
     * scene, so a tour made this way must not be updated; no caller of this constructor is
     * known. */
    TPjsSceneTour();
    /* Takes the scene with an empty queue and sets m_isStopped, so the scene counts as idle until a
     * motion is queued. scene is passed by value: in the North American Xbox release AddScenes has
     * the scene it looks up built in the argument itself, and this constructor releases it
     * (0x17670). */
    explicit TPjsSceneTour(Chao::CSD::RCPtr<Chao::CSD::CScene> scene);

    /* Returns a pointer to the scene. Inline in the original too: its copy is in Csd.cpp here, but
     * in the PS2 release (SLUS-21261, 0x459B90) in folderPause.cpp. */
    Chao::CSD::RCPtr<Chao::CSD::CScene> GetScene() {
        return m_scene;
    }
    /* Sets the scene (inferred: the original has an out-of-line copy of this function in the first
     * file whose code calls it, at 0x800BAC10 in the USA release, as an inline member has). scene
     * is passed by value: the North American Xbox release releases it here (0x28285A), and the PS2
     * release (SLUS-21261) calls the function (0x45A5F0) instead of expanding it. */
    void SetScene(Chao::CSD::RCPtr<Chao::CSD::CScene> scene) {
        m_scene = scene;
    }
    /* Appends the motion of that name to the queue. */
    void AddMotion(const char *motion, Repeat repeat);
    /* Whether the queue is empty and the current motion is over. */
    bool IsFinished();
    /* While the current motion is not over (IsMotionFinished), updates the scene by the default
     * step and returns true. When it is over and a motion is queued, starts that motion, updates
     * the scene and returns true. When it is over and nothing is queued, updates the scene only
     * when updateWhenIdle is set and returns false. */
    bool Update(bool updateWhenIdle);
    /* Empties the queue, sets the scene's frame to its motion's end, pauses the scene and sets
     * m_isStopped. */
    void Stop();
    /* Starts the first queued motion and removes it from the queue; returns false when the queue
     * is empty. Public: AdvReal::Title's phase calls it (USA (GUPE8P) 0x802BDFB0). */
    bool StartNextMotion();

  private:
    /* Reconstruction safeguards: the object owns its queue and the native copy contract is
     * unknown, so copying and assignment are declared private and left undefined. */
    TPjsSceneTour(const TPjsSceneTour &);
    TPjsSceneTour &operator=(const TPjsSceneTour &);

    /* Selects the motion, sets the frame to 0 and resumes the scene. For the two values of Repeat
     * it also gives the scene the matching action at the motion's end and clears m_isStopped. */
    void StartMotion(const char *motion, Repeat repeat);
    /* Whether the current motion is over: m_isStopped is set, or the scene's last frame has reached
     * the motion's end minus a constant. */
    bool IsMotionFinished();

    /* 0x00 */ std::vector<MotionRequest> m_queue;
    /* 0x0C */ Chao::CSD::RCPtr<Chao::CSD::CScene> m_scene;
    /* Stop and the constructor that takes a scene set it, and StartMotion clears it; while it is
     * set the current motion counts as over. */
    /* 0x10 */ bool m_isStopped;
};
CHECK_SIZEOF(TPjsSceneTour, 0x14);
CHECK_SIZEOF(TPjsSceneTour::MotionRequest, 0x10);

/* A list of named scene tours. The North American Xbox release names the class, GetTour and Add in
 * the messages of the functions at 0x15CB0 and 0x181C0; the other names are inferred from the
 * bodies. */
class TPjsSceneTourList {
  public:
    /* A tour and its name (struct name inferred). */
    struct Entry {
        /* 0x00 */ boost::shared_ptr<TPjsSceneTour> tour;
        /* 0x08 */ std::string name;
        /* Set by SetVisible; Draw draws only the visible tours. */
        /* 0x14 */ bool isVisible;
    };

    /* Calls Initialize. */
    TPjsSceneTourList();
    /* Calls Finalize. */
    ~TPjsSceneTourList();

    /* Finds the entry with that name, or returns end(). */
    std::vector<Entry>::iterator Find(const char *name);
    /* Shows or hides the tour with that name; returns false when there is none. A hidden tour is
     * still updated. */
    bool SetVisible(const char *name, bool isVisible);
    /* Draws the scene of every visible tour with textures; always returns true. The North American
     * Xbox release passes textures by value (0x15750). */
    bool Draw(Chao::CSD::RCPtr<Chao::CSD::CTexList> textures);
    /* Calls Update(true) on every tour; returns whether any of them returned true. */
    bool Update();
    /* Stops every tour. */
    void Stop();
    /* Returns the tour with that name, or null. */
    TPjsSceneTour *GetTour(const char *name);
    /* Returns false when scenes is the null scene list. Otherwise creates a tour for each of the
     * count names with the scene of that name and adds it under the name; returns false when a
     * scene is missing (that tour is not added and not deleted) or an addition fails. scenes is
     * taken by value: every caller in the game copies its scene list into a temporary for the
     * call and destroys it after the call. */
    bool AddScenes(Chao::CSD::RCPtr<Chao::CSD::CSceneList> scenes, const char *const *names,
                   int count);
    /* Adds tour, which the list then owns, under name as a hidden one; returns false (and adds
     * nothing) when tour is null. */
    bool Add(TPjsSceneTour *tour, const char *name);
    /* Removes the tour with that name; returns false when there is none (inferred; not in the game,
     * see Csd.cpp). */
    bool Remove(const char *name);

  private:
    /* Removes every entry (called by the destructor). */
    void Finalize();
    /* Removes every entry (called by the constructor). */
    void Initialize();

    /* 0x00 */ std::vector<Entry> m_entries;
};
CHECK_SIZEOF(TPjsSceneTourList, 0xC);
CHECK_SIZEOF(TPjsSceneTourList::Entry, 0x18);

#endif
