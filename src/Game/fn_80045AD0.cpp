/* The handle list node pool's accessor, creating function, destructor and constructor (USA
 * (GUPE8P) .text 0x80045AD0..0x80045C7C; placeholder name, the original source filename is
 * unknown). The link keeps these copies from this file. Its .bss (0x80573200) holds the pool's
 * destructor registration and static object, its .sbss (0x805EE150) the creation flag and the
 * instance pointer. */
#include "Game/UnkHandleTable_80045E58.h"

/* Matching workaround: stand-in for code the linker stripped from the game (inferred; its body is
 * not the original's). The compiler emits the pool's accessor and the functions it calls only
 * after a function of the file that calls the accessor, and no function the game keeps here does;
 * the file's code that used the pool was stripped (nothing in the game takes nodes from it).
 * Revisit when the stripped code is known. */
static void UnkHandleListPool_Stripped(void) {
    UnkHandleListPoolSingleton_80045AD0::Instance();
}
