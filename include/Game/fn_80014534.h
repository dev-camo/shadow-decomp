#ifndef GAME_FN_80014534_H
#define GAME_FN_80014534_H

/* Opaque singleton returned by fn_80014534 (placeholder name; original class name and layout
 * unknown). */
struct UnkObject_80014534;
struct RwTexDictionary;

extern "C" {
/* Returns the cached static singleton pointer (USA (GUPE8P) 0x80014534). */
UnkObject_80014534 *fn_80014534(void);
/* Loads a texture dictionary by name through the manager (USA (GUPE8P) 0x80039650). */
RwTexDictionary *fn_80039650(UnkObject_80014534 *manager, const char *name);
/* Releases a texture dictionary loaded via fn_80039650 (USA (GUPE8P) 0x802E0600). */
void fn_802E0600(RwTexDictionary *txd);
}

#endif
