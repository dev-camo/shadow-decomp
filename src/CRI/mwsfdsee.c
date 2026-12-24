/* CRI Sofdec MW player (mwsfdsee.c): functions for the start at a given time. They are empty in
 * this version, so their parameters are inferred from the calls. */
#include "CRI/mwsfd.h"

/* Empty in this library. */
void MWSFSEE_StartFnameSub1(MWPLY_OBJ *mwply, Sint32 ofst, Sint32 nsct) {}

/* Empty in this library. The empty bodies do not show the argument count or types: the
 * parameters are taken from the call in mwSfdStartFnameSub (the handle, the sector offset and
 * count of the file range). */
void MWSFSEE_StartFnameSub2(MWPLY_OBJ *mwply, Sint32 ofst, Sint32 nsct) {}

/* Empty in this library; the player's decode server calls it with the handle. */
void MWSFSEE_ChkSupply(MWPLY_OBJ *mwply) {}
