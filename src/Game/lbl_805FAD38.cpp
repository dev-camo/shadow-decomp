/* pi, which the game's files read from memory (see SharedConstants.h). The original file's name is
 * unknown.
 *
 * That the constant had a file of its own is inferred. It lies directly in front of the data of the
 * math classes (fn_8040B034.cpp and the files behind it, USA (GUPE8P) 0x805FAD38) with four bytes
 * of padding between them. The code before them is the heap (fn_8040ABC8.cpp), which uses no
 * floating point. */
#include "Game/SharedConstants.h"

const float lbl_805FAD38 = 3.14159265f;
