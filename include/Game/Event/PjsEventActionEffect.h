#ifndef GAME_EVENT_PJSEVENTACTIONEFFECT_H
#define GAME_EVENT_PJSEVENTACTIONEFFECT_H

#include "rw/rpworld.h"
#include "Game/System/Singleton.h"
#include "layout_check.h"

/* The effects on the frames of the actors in the event scenes: the exporter gives a frame an id,
 * and three ids stand for an effect. Class and method names are inferred; "entry" is the original's
 * own word for it: the North American Xbox release has the messages "the effects are full, no entry
 * possible" (0x46DD84) and "no entry without a clump" (0x46DDCC), both in Japanese. No function
 * reads or writes the object, since the effects are in an array of the file. Whether the class has
 * data members is unknown. */
class PjsEventActionEffect {
  public:
    /* Clears the matrix pointer of every entry of the array. */
    PjsEventActionEffect();
    /* Both only call StopEffects. TPjsEventActionManager's constructor calls the first and its
     * destructor the second. */
    void Initialize();
    void Finalize();
    /* Stops the effects of the array, deletes their matrices and empties the array. */
    void StopEffects();
    /* Starts the effect of each child frame of the clump's frame that has one of the three ids
     * (RpHAnimFrameGetID), at a copy of the frame's world matrix, and enters both in the array.
     * Returns the number of these frames, whether or not their effects started. */
    int EntryEffects(RpClump *clump);
    /* Copies the current world matrix of the frames to the matrices of the running effects. */
    void UpdateMatrices();
};
/* The size MWCC gives the members declared above (no data members). It is not the size of the
 * original class, which is unknown. */
CHECK_SIZEOF(PjsEventActionEffect, 0x1);

typedef Sonicteam::System::Singleton<PjsEventActionEffect,
                                     Sonicteam::System::CreateStatic<PjsEventActionEffect> >
    PjsEventActionEffectSingleton;

#endif
