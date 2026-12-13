#ifndef GAME_TPJSSCENETOUR_H
#define GAME_TPJSSCENETOUR_H

#include <dolphin/types.h>
#include "Game/CSD/csdmScene.h"
#include "layout_check.h"

/* TPjsSceneTour: a CSD scene with a queue of motions to play on it one after another. The class
 * name comes from RTTI: the boost::shared_ptr control block whose RTTI names
 * sp_counted_base_impl<TPjsSceneTour *, boost::checked_deleter<TPjsSceneTour>> (vtable at USA
 * (GUPE8P) 0x8051CF70) deletes it through this class's destructor (fn_8003D328 calls
 * 0x8003D34C). Its functions are between 0x8003CBEC and 0x8003DD58 in the USA release, in a file
 * that has no source yet; only what the pause screen's folder classes use is declared, and the
 * descriptions come from the bodies. The functions keep placeholder names. */
class TPjsSceneTour {
  public:
    /* Leaves the queue and the scene pointer empty; it does not store field_0x10. */
    TPjsSceneTour();
    ~TPjsSceneTour();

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

  private:
    /* Reconstruction safeguards: the object owns its queue and the native copy contract is
     * unknown, so copying and assignment are declared private and left undefined. */
    TPjsSceneTour(const TPjsSceneTour &);
    TPjsSceneTour &operator=(const TPjsSceneTour &);

    /* The queue: fn_8003DB1C takes the word at 0x8 as the start of 0x10-byte records (a string
     * and the mode) and the word at 0x4 as their count. Its type is not recovered. */
    /* 0x00 */ u8 field_0x0[0xC];
    /* 0x0C */ Chao::CSD::RCPtr<Chao::CSD::CScene> field_0xC;
    /* fn_8003D9B0 sets it and starting a queued motion with mode 1 or 2 clears it; while it is
     * set the current motion counts as over. */
    /* 0x10 */ bool field_0x10;
};
CHECK_SIZEOF(TPjsSceneTour, 0x14);

#endif
