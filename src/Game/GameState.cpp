/* The game state g_gameState and the function that sets it up (file name from the class). */
#include "Game/GameState.h"
#include "Game/fn_802062FC.h"
#include "Game/fn_80305AD8.h"

GameState g_gameState;

void GameState::Init() {
    field_0x8 = 1;
    field_0x9 = 1;
    showsMessages = true;
    buildSettings.Init();
    frameTime.Init();
    splitScreen.Init();
    optionFlags.Init();
    soundMode.Init();
    isFirstLogo = true;
    isFirstTitle = true;
    field_0x81 = 0;
    canReset = false;
    clock.Init();
    displayFlags.Init();
    sequence.Init();
    currentStage.Reset();
}
