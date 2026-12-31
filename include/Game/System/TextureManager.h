#ifndef GAME_SYSTEM_TEXTUREMANAGER_H
#define GAME_SYSTEM_TEXTUREMANAGER_H

#include "Game/System/Singleton.h"
#include "rw/rwcore.h"

/* The texture manager that game code reaches through TextureManagerSingleton (class name inferred;
 * no RTTI). It is one byte with no constructor, and its functions do not read it.
 * LoadTexDictionaryFile and ChangeTextureFilterMode are members in the North American Xbox release
 * (0x26E70, 0x26E50). */
class TextureManager {
  public:
    /* Opens the file name through FileManager's OpenStream and returns the texture dictionary that
     * LoadTexDictionaryMemory reads from it; NULL when the file cannot be opened. An unstripped PS2
     * binary of Sonic Heroes has a function texLoadTexDictionaryFile(char *) that does the same;
     * the name is inferred from it. */
    RwTexDictionary *LoadTexDictionaryFile(const char *name);
    /* Reads the texture dictionary that stream holds and adds its textures to the cache
     * (RasterCacheAddTexDictionary); NULL when stream is NULL or has no texture dictionary chunk. A
     * chunk that fails to read is passed on as a null dictionary, which RasterCacheAddTexDictionary
     * does not accept.
     *
     * The game has this function only expanded in LoadTexDictionaryFile, which tests the stream a
     * second time and sets its result to NULL again (USA (GUPE8P) 0x8003967C..0x80039680). The
     * Sonic Heroes binary has it on its own, as texLoadTexDictionaryMemory(RwStream *), without the
     * cache; the name is inferred from that one. */
    RwTexDictionary *LoadTexDictionaryMemory(RwStream *stream);
    /* Sets the filter mode of each texture of dictionary whose raster has mip levels to filterMode,
     * and of the others to rwFILTERLINEAR for rwFILTERLINEARMIPLINEAR and to rwFILTERNEAREST
     * otherwise. The name follows objChangeTextureFilterMode of ClumpUtility.cpp, which has
     * the same rule for the filter mode but sets other LOD values. */
    void ChangeTextureFilterMode(RwTexDictionary *dictionary, RwTextureFilterMode filterMode);
};

typedef Sonicteam::System::Singleton<TextureManager,
                                     Sonicteam::System::CreateStatic<TextureManager> >
    TextureManagerSingleton;

#endif
