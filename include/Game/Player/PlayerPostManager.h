#ifndef GAME_PLAYER_PLAYERPOSTMANAGER_H
#define GAME_PLAYER_PLAYERPOSTMANAGER_H

class Task;

/* Creates the player post-manage task (PlayerPostManager.cpp) under parent and returns it,
 * or null when the allocation fails (name and result type inferred). The stage setup at USA
 * (GUPE8P) 0x80178020 calls it. */
Task *CreatePlayerPostManager(Task *parent);

#endif
