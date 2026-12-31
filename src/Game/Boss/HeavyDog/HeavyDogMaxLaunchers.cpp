/* The maximum number of launchers of a Heavy Dog (name and file name inferred; see
 * SharedConstants.h). The original file's name is unknown.
 *
 * That the constant had a file of its own is inferred from the GameCube releases: the four-byte
 * symbol occupies the first half of an eight-byte .sdata2 split between HeavyDogCtrlUnit.cpp and
 * HeavyDog0410.cpp (USA (GUPE8P) 0x805F7558, Japan (GUPJ8P) 0x805F7B80, PAL (GUPP8P) 0x805F85E0).
 * HeavyDogCtrlUnit.cpp reads it from memory, so the definition was not visible there, and four
 * zero padding bytes separate it from HeavyDog0410.cpp's string "Task" in all three regions.
 *
 * Independently, in the PS2 release (SLUS-21261), the ELF main section stores 7 at 0x841010
 * between the strings "HeavyDogCtrlUnit" (0x840FC0) and "HeavyDogCtrlUnit_AttackCallback"
 * (0x841020), and HeavyDogCtrlUnit_RocketLauncher's constructor loads it at 0x51CCAC and 0x51CCC8
 * for the signed limit check (0x51CCC0) and equality check (0x51CD74). */
#include "Game/Math/SharedConstants.h"

const s32 g_heavyDogMaxLaunchers = 7;
