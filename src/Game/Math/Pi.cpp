/* pi, which the game's files read from memory (see SharedConstants.h; file name inferred).
 *
 * That the constant had a file of its own is inferred. It lies directly in front of the data of the
 * math classes (Matrix34.cpp and the files behind it, USA (GUPE8P) 0x805FAD38) with four bytes of
 * padding between them. The code before them is the heap (Heap.cpp), which uses no floating
 * point. */
#include "Game/Math/SharedConstants.h"

const float g_pi = 3.14159265f;
