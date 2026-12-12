#ifndef GAME_UNKOBJECT_80014534_H
#define GAME_UNKOBJECT_80014534_H

#include "Game/Singleton.h"

struct RwTexDictionary;

/* The texture manager that game code reaches through the accessor at USA (GUPE8P) 0x80014534, a
 * Singleton<T, CreateStatic<T> >::Instance copy in Game/ResourceOneFile.cpp (placeholder name; no
 * RTTI). It is one byte with no constructor; the two recovered functions do not read it. */
class UnkObject_80014534 {};

typedef Sonicteam::System::Singleton<UnkObject_80014534,
                                     Sonicteam::System::CreateStatic<UnkObject_80014534> >
    UnkObjectSingleton_80014534;

extern "C" {
/* Loads a texture dictionary by name through the manager (USA (GUPE8P) 0x80039650). */
RwTexDictionary *fn_80039650(UnkObject_80014534 *manager, const char *name);
/* Stores arg2 in a static word (lbl_805EE0E8) and calls fn_80039528 for every texture of
 * dictionary (fn_8048CBE0) (behaviour from its body; the role of arg2 is unknown, ResourceOneFile
 * passes 6). manager is not read. */
void fn_80039618(UnkObject_80014534 *manager, RwTexDictionary *dictionary, int arg2);
}

#endif
