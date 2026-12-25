/* The game state g_gameState and the function that sets it up (file name from the class). */
#include "Game/GameState.h"
#include "Game/fn_802062FC.h"
#include "Game/fn_80305AD8.h"

GameState g_gameState;

void GameState::Init() {
    field_0x8 = 1;
    field_0x9 = 1;
    field_0xA = 1;
    field_0x38.Init();
    field_0xC.Init();
    field_0x60.Init();
    field_0x7C.Init();
    field_0x78.Init();
    field_0x7F = 1;
    field_0x80 = 1;
    field_0x81 = 0;
    field_0x82 = 0;
    field_0x88.Init();
    field_0x148.Init();
    field_0xCC.Init();
    field_0xA8.Reset();
}
