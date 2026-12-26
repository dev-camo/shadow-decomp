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
/* Opens the file name through FileManager's OpenStream and returns the texture dictionary it
 * holds, after adding its textures to the cache (RasterCacheAddTexDictionary); NULL when the file
 * cannot be opened or has no texture dictionary chunk. A chunk that fails to read is passed on as
 * a null dictionary, which RasterCacheAddTexDictionary does not accept (behaviour from its body in
 * Game/fn_80039528.cpp). manager is not read. */
RwTexDictionary *fn_80039650(UnkObject_80014534 *manager, const char *name);
/* Sets the filter mode of each texture of dictionary whose raster has mip levels to filterMode
 * (rwFILTER*), and of the others to rwFILTERLINEAR for rwFILTERLINEARMIPLINEAR and to
 * rwFILTERNEAREST otherwise (behaviour from its body in Game/fn_80039528.cpp; ResourceOneFile
 * passes rwFILTERLINEARMIPLINEAR). manager is not read. */
void fn_80039618(UnkObject_80014534 *manager, RwTexDictionary *dictionary, int filterMode);
}

#endif
