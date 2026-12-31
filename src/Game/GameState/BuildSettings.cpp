/* Copies the build settings from the default parameters (file name from the class). That it is a
 * file of its own is inferred: in .bss the default parameters stand before g_gameState, while
 * GC/2.7 puts the statics of inline functions behind a file's own variables. The PS2 release
 * (SLUS-21261) has this function far from GameState::Init, the North American Xbox release has
 * three other files between them, and the E3 2005 prototype (G9SJ8P) has no function of
 * GameState.cpp here. */
#include "Game/Common/TGameDefaultParam.h"
#include "Game/GameState/GameState.h"

void BuildSettings::Init() {
    rom = TGameDefaultParam::Instance()->m_game.rom;
    region = TGameDefaultParam::Instance()->m_game.region;
    area = TGameDefaultParam::Instance()->m_game.area;
}
