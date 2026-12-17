#ifndef GAME_PLAYERPOSTMANAGER_H
#define GAME_PLAYERPOSTMANAGER_H

class Task;

extern "C" {
/* Creates the player post-manage task (Game/PlayerPostManager.cpp) under parent and returns it,
 * or null when the allocation fails (placeholder name; result type inferred). The stage setup
 * at USA (GUPE8P) 0x80178020 calls it. */
Task *fn_8029773C(Task *parent);
}

#endif
