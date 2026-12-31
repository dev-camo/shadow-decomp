#ifndef GAME_COMMON_GAMESYSTEM_H
#define GAME_COMMON_GAMESYSTEM_H

#include "layout_check.h"

/* GameSystem (class name from RTTI): the base of the game's modes, such as Advertise. The
 * constructor makes the object the current one (g_gameSystem) and the destructor clears that
 * pointer. UpdateGame runs the current object once a frame. The names of its four functions are
 * inferred. */
class GameSystem {
  public:
    GameSystem();
    virtual ~GameSystem();
    /* Called every frame until it returns true; from then on the frame runs. */
    virtual bool Initialize() = 0;
    /* Called at the end of every frame; a result other than 0 ends the object: UpdateGame calls
     * Finalize, deletes the object and creates the next one. The result is a word, not a bool:
     * UpdateGame tests all of r3 after this call and only the low byte after the other two. */
    virtual int Update() = 0;
    /* Called once before the object is deleted. UpdateGame does not return when the result is
     * false. */
    virtual bool Finalize() = 0;
    /* Asks the object to end. Advertise's Update returns 1 from then on, StageSequence::Manager
     * passes the request on to its phase, and WaitInitialize ignores it. */
    virtual void RequestExit() = 0;
};
CHECK_SIZEOF(GameSystem, 0x4);

/* The current GameSystem (USA (GUPE8P) .sbss 0x805EF9A8; name inferred). */
extern GameSystem *g_gameSystem;

/* Defined in GameSystem.cpp (names inferred); main.cpp calls the first three. */

/* Runs one frame; returns false only before the GameSystem has started, when Initialize fails. */
bool UpdateGame();
/* Shuts the game's systems down and returns true. */
bool FinalizeGame();
/* Sets up the game's systems, tasks and singletons once at start-up and returns true. */
bool InitializeGame();
/* Waits for the frame and updates g_gameState.frameTime. */
void UpdateFrameTime();

#endif
