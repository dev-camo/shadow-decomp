#ifndef GAME_GAMESYSTEM_H
#define GAME_GAMESYSTEM_H

#include "layout_check.h"

/* GameSystem (class name from RTTI): the base of the game's modes, such as Advertise. The
 * constructor makes the object the current one (g_unk805EF9A8) and the destructor clears that
 * pointer. fn_801E1EB8 runs the current object once a frame; the names of the four functions are
 * placeholders. */
class GameSystem {
  public:
    GameSystem();
    virtual ~GameSystem();
    /* Called every frame until it returns true; from then on the frame runs. */
    virtual bool UnkSlot1() = 0;
    /* Called at the end of every frame; a result other than 0 ends the object: fn_801E1EB8 calls
     * UnkSlot3, deletes the object and creates the next one. The result is a word, not a bool:
     * fn_801E1EB8 tests all of r3 after this call and only the low byte after the other two. */
    virtual int UnkSlot2() = 0;
    /* Called once before the object is deleted. fn_801E1EB8 does not return when the result is
     * false. */
    virtual bool UnkSlot3() = 0;
    /* Not called in Game/GameSystem.cpp. */
    virtual void UnkSlot4() = 0;
};
CHECK_SIZEOF(GameSystem, 0x4);

/* The current GameSystem (USA (GUPE8P) .sbss 0x805EF9A8; name unknown). */
extern GameSystem *g_unk805EF9A8;

/* Defined in Game/GameSystem.cpp (placeholder names except UpdateFrameTime); Game/fn_80048E90.cpp
 * calls the other three. */
extern "C" {
/* Runs one frame; returns false only before the GameSystem has started, when UnkSlot1 fails. */
bool fn_801E1EB8(void);
/* Shuts the game's systems down and returns true. */
bool fn_801E21E4(void);
/* Sets up the game's systems, tasks and singletons once at start-up and returns true. */
bool fn_801E2234(void);
/* Waits for the frame and updates g_gameState.frameTime (name inferred). */
void UpdateFrameTime(void);
}

#endif
