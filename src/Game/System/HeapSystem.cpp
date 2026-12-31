/* What is left of the file of HeapSystem, a heap class that derives from Sonicteam::System::IHeap
 * (class name from the RTTI of the PS2 release (SLUS-21261), 0x812658). Nothing uses the class
 * here, so its functions are gone. File name inferred from the class: in the PS2 release its
 * functions (0x467580-0x4681B8) stand between HandleTable.cpp's and LandManager.cpp's, as this file
 * does. */
#include "Game/System/AlignUp.h"
#include "Game/System/Heap.h"

/* Matching workaround: HeapSystem's functions call AlignUp (eight times in the PS2 release,
 * 0x467A88-0x467EC4), so the original file held this copy. The explicit instantiation stands for
 * them. Revisit if the class is found in a GameCube build. */
template u32 AlignUp<u32>(u32 value, u32 align);

namespace Sonicteam {
namespace System {

void IHeap::Unknown3() {}

} // namespace System
} // namespace Sonicteam
