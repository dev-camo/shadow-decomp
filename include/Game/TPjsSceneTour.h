#ifndef GAME_TPJSSCENETOUR_H
#define GAME_TPJSSCENETOUR_H

#include <dolphin/types.h>
#include <string>
#include <vector>
#include "boost/shared_ptr.hpp"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "layout_check.h"

/* A motion waiting in a TPjsSceneTour's queue (placeholder name): the motion's name and how it
 * starts (see TPjsSceneTour::fn_8003DA58). */
struct UnkMotionRequest_8003DA58 {
    /* 0x00 */ std::string motion;
    /* 0x0C */ int mode;
};
CHECK_SIZEOF(UnkMotionRequest_8003DA58, 0x10);

/* TPjsSceneTour: a CSD scene with a queue of motions to play on it one after another. The class
 * name comes from RTTI: the boost::shared_ptr control block whose RTTI names
 * sp_counted_base_impl<TPjsSceneTour *, boost::checked_deleter<TPjsSceneTour>> (vtable at USA
 * (GUPE8P) 0x8051CF70) deletes it through this class's destructor (fn_8003D328 calls
 * 0x8003D34C). Its functions are in Game/TPjsCsd.cpp; they keep placeholder names, and the
 * descriptions come from the bodies. */
class TPjsSceneTour {
  public:
    /* Leaves the queue and the scene pointer empty; it does not store field_0x10. Unchecked
     * contract: fn_8003D7D8 (through fn_8003D914) reads field_0x10 and, when it is clear, the
     * scene, so a tour made this way must not be updated; no caller of this constructor is
     * known. */
    TPjsSceneTour();
    /* Takes the scene with an empty queue and sets field_0x10, so the scene counts as idle until a
     * motion is queued. scene is passed by value: in the North American Xbox release fn_8003CEF8
     * has the scene it looks up built in the argument itself, and this constructor releases it
     * (0x17670). */
    explicit TPjsSceneTour(Chao::CSD::RCPtr<Chao::CSD::CScene> scene);

    /* Returns a pointer to the scene. */
    Chao::CSD::RCPtr<Chao::CSD::CScene> fn_8003CBEC();
    /* Sets the scene (inferred: the original has an out-of-line copy of this function in the first
     * file whose code calls it, at 0x800BAC10 in the USA release, as an inline member has). */
    void fn_800BAC10(const Chao::CSD::RCPtr<Chao::CSD::CScene> &scene) {
        field_0xC = scene;
    }
    /* Appends the motion of that name to the queue. When the motion starts, mode 1 gives the scene
     * the motion-end action 0 and mode 2 the action 1, and both clear field_0x10; other modes
     * leave the action and field_0x10 unchanged (the callers here pass 1). */
    void fn_8003DA58(const char *motion, int mode);
    /* Whether the queue is empty and the current motion is over (the test of fn_8003D914). */
    bool fn_8003DBB0();
    /* The current motion is over when field_0x10 is set or the scene's last frame has reached the
     * motion's end minus a constant. While it is not over, updates the scene (fn_80366F9C) and
     * returns true. When it is over and a motion is queued, starts that motion (SetMotion,
     * SetFrame, Resume), removes it from the queue, updates the scene and returns true. When it is
     * over and nothing is queued, updates the scene only when updateWhenIdle is set and returns
     * false. */
    bool fn_8003D914(bool updateWhenIdle);
    /* Empties the queue, sets the scene's frame to its motion's end, pauses the scene and sets
     * field_0x10. */
    void fn_8003D9B0();
    /* Starts the first queued motion and removes it from the queue; returns false when the queue
     * is empty. Public: AdvReal::Title's phase calls it (USA (GUPE8P) 0x802BDFB0). */
    bool fn_8003D870();

  private:
    /* Reconstruction safeguards: the object owns its queue and the native copy contract is
     * unknown, so copying and assignment are declared private and left undefined. */
    TPjsSceneTour(const TPjsSceneTour &);
    TPjsSceneTour &operator=(const TPjsSceneTour &);

    /* Selects the motion, sets the frame to 0 and resumes the scene, then applies mode as
     * described at fn_8003DA58. */
    void fn_8003D6E8(const char *motion, int mode);
    /* Whether the current motion is over (see fn_8003D914). */
    bool fn_8003D7D8();
    /* 0x00 */ std::vector<UnkMotionRequest_8003DA58> m_queue;
    /* 0x0C */ Chao::CSD::RCPtr<Chao::CSD::CScene> field_0xC;
    /* fn_8003D9B0 sets it and starting a queued motion with mode 1 or 2 clears it; while it is
     * set the current motion counts as over. */
    /* 0x10 */ bool field_0x10;
};
CHECK_SIZEOF(TPjsSceneTour, 0x14);

/* A named TPjsSceneTour in a UnkSceneTourList_8003CEF8 (placeholder name). */
struct UnkSceneTourEntry_8003D080 {
    /* 0x00 */ boost::shared_ptr<TPjsSceneTour> tour;
    /* 0x08 */ std::string name;
    /* Set by fn_8003C8D8; fn_8003C92C passes the texture list only to the enabled tours. */
    /* 0x14 */ bool enabled;
};
CHECK_SIZEOF(UnkSceneTourEntry_8003D080, 0x18);

/* A list of named scene tours (placeholder name: the original class is unknown). */
class UnkSceneTourList_8003CEF8 {
  public:
    /* Calls fn_8003D514. */
    UnkSceneTourList_8003CEF8();
    /* Calls fn_8003D4D4. */
    ~UnkSceneTourList_8003CEF8();

    /* Finds the entry with that name, or returns end(). */
    std::vector<UnkSceneTourEntry_8003D080>::iterator fn_8003C79C(const char *name);
    /* Sets the enabled flag of the entry with that name; returns false when there is none. */
    bool fn_8003C8D8(const char *name, bool enabled);
    /* Passes textures to the scene of every enabled tour (the scene's virtual function at 0x24);
     * always returns true. */
    bool fn_8003C92C(const Chao::CSD::RCPtr<Chao::CSD::CTexList> &textures);
    /* Calls fn_8003D914(true) on every tour; returns whether any of them returned true. */
    bool fn_8003CDF4();
    /* Calls fn_8003D9B0 on every tour. */
    void fn_8003CE5C();
    /* Returns the tour with that name, or null. */
    TPjsSceneTour *fn_8003CEAC(const char *name);
    /* Returns false when scenes is the null scene list. Otherwise creates a tour for each of the
     * count names with the scene of that name and adds it under the name; returns false when a
     * scene is missing (that tour is not added and not deleted) or an addition fails. scenes is
     * taken by value: every caller in the game copies its scene list into a temporary for the
     * call and destroys it after the call. */
    bool fn_8003CEF8(Chao::CSD::RCPtr<Chao::CSD::CSceneList> scenes, const char *const *names,
                     int count);
    /* Adds tour, which the list then owns, under name with the enabled flag clear; returns false
     * (and adds nothing) when tour is null. */
    bool fn_8003D080(TPjsSceneTour *tour, const char *name);
    /* Removes the tour with that name; returns false when there is none (inferred; not in the
     * game, see TPjsCsd.cpp). */
    bool Remove(const char *name);

  private:
    /* Removes every entry (called by the destructor). */
    void fn_8003D4D4();
    /* Removes every entry (called by the constructor). */
    void fn_8003D514();

    /* 0x00 */ std::vector<UnkSceneTourEntry_8003D080> m_entries;
};
CHECK_SIZEOF(UnkSceneTourList_8003CEF8, 0xC);

#endif
