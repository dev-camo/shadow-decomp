/* What is left of the file of TRofsVolume, a class of the code that reads files through CRI's ROFS
 * (class name from the RTTI of the PS2 release (SLUS-21261), 0x813418). Nothing uses that code
 * here, so its functions are gone. File name inferred from the class, without its T (see
 * VehicleCar.cpp): in the PS2 release the functions (0x472950-0x4737EC) stand behind Render.cpp's,
 * as this file does. */
#include "Game/System/AlignUp.h"

/* Matching workaround: a function that reads a file calls AlignUp (0x472B04 in the PS2 release), so
 * the original file held this copy, which PjsEventActionScene.cpp uses too. The explicit
 * instantiation stands for that function. Revisit if it is found in a GameCube build. */
template s32 AlignUp<s32>(s32 value, u32 align);
