/* The number of launchers of a Heavy Dog (see SharedConstants.h). The original file's name is
 * unknown.
 *
 * That the constant had a file of its own is inferred. It lies between the data of
 * HeavyDogCtrlUnit.cpp and HeavyDog0410.cpp (USA (GUPE8P) 0x805F7558, PS2 release (SLUS-21261)
 * 0x841010). The former reads it from memory, so the definition was not visible there. In the
 * latter, its string "Task" would follow the constant directly, but four bytes of padding lie
 * between them. */
#include "Game/SharedConstants.h"

const s32 lbl_805F7558 = 7;
