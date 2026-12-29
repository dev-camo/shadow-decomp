/* RasterCache (inferred name matching the four RasterCache* entry points; no RTTI): a cache of the
 * rasters that the textures of loaded texture dictionaries share by name. The original file name
 * is unknown. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/UnkRasterCache_802E0514.h"
#include "Game/Singleton.h"
#include "layout_check.h"
#include <cstring>
#include <rw/rwcore.h>

/* An entry of RasterCache (inferred name): a texture name, its hash and the raster that the
 * textures of that name share. */
struct RasterCacheEntry {
    /* 0x00 */ u32 hash;
    /* 0x04 */ RwRaster *raster;
    /* The number of textures that use the raster. */
    /* 0x08 */ s32 refs;
    /* 0x0C */ RasterCacheEntry *next;
    /* 0x10 */ char name[rwTEXTUREBASENAMELENGTH];
};
CHECK_SIZEOF(RasterCacheEntry, 0x30);

/* A cache that lets the textures of loaded texture dictionaries share one raster per texture name
 * (inferred name; no RTTI; behaviour inferred). The only instance is the function-local static of
 * Sonicteam::System::CreateStatic<RasterCache>::Create (USA (GUPE8P) 0x8058495C), reached through
 * the Singleton's Instance. */
class RasterCache {
  public:
    RasterCache() : m_head(0), m_count(0), m_dictCount(0) {}
    /* Destroys the raster of each entry that has one and frees every entry. */
    ~RasterCache();

    /* Adds texture to the cache (name inferred). When an entry of the texture's name exists, its
     * count goes up and, if the entry has a raster, the texture's own raster is destroyed (passed
     * to RwRasterDestroy without a null check) and the texture gets the entry's raster; otherwise
     * the entry takes the texture's raster. On a name hit with a cached raster the texture's raster
     * must therefore be valid and distinct from the cached one: a texture whose raster already is
     * the entry's (the same texture added twice, or one that shares the raster) has that shared
     * raster destroyed and then gets the destroyed raster back. A new name gets a new entry (count
     * 1, the texture's raster) at the end of the list; the allocation is not checked for null. The
     * name is copied with strcpy; RwTexture names hold at most 31 characters. */
    void Add(RwTexture *texture);
    /* Detaches texture from its entry (name inferred): sets its raster to null, then passes the
     * texture to RwTextureDestroy, which releases one reference. The entry loses one count; at 0 or
     * below it is unlinked, its raster destroyed if it has one and the entry freed. A texture whose
     * name has no entry is only passed to RwTextureDestroy. The texture is not checked against the
     * entry: one that was never added but has a cached name loses its own raster pointer (the
     * raster is not destroyed) and takes a count from the entry. texture must not be null. */
    void Remove(RwTexture *texture);
    /* Returns the entry of name, or null; when found and prev is not null, stores the entry
     * before it (null for the first) in *prev (name inferred). */
    RasterCacheEntry *Find(const char *name, RasterCacheEntry **prev);

    /* The hash of a texture name: the sum of each character, sign-extended (the original uses
     * extsb: characters above 0x7F count as negative) and shifted left by its index modulo 32 in
     * unsigned 32-bit arithmetic (name and const inferred). Inlined into Find and Add on the
     * GameCube and North American Xbox releases; the PlayStation 2 release (SLUS-21261) keeps this
     * helper out of line as a member function at 0x5F9BB0 (called from AddTexture at 0x5F9AB8 and
     * Remove at 0x5F9CC4 with this in a0 and name in a1). */
    u32 HashName(const char *name) const {
        u32 hash = 0;
        const char *p = name;
        u32 i = 0;

        for (; *p != '\0'; p++, i++) {
            hash += static_cast<u32>(static_cast<s8>(*p)) << (i % 32);
        }
        return hash;
    }

    /* 0x0 */ RasterCacheEntry *m_head;
    /* The number of entries. */
    /* 0x4 */ s32 m_count;
    /* Dictionaries added with RasterCacheAddTexDictionary minus those released with
     * RasterCacheDestroyTexDictionary (no reader known). */
    /* 0x8 */ s32 m_dictCount;
};
CHECK_SIZEOF(RasterCache, 0xC);

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

typedef Singleton<RasterCache, CreateStatic<RasterCache> > RasterCacheSingleton;

RasterCacheEntry *RasterCache::Find(const char *name, RasterCacheEntry **prev) {
    u32 hash = HashName(name);
    RasterCacheEntry *entry;
    RasterCacheEntry *previous = 0;

    for (entry = m_head; entry != 0; entry = entry->next) {
        if (hash == entry->hash && strcmp(name, entry->name) == 0) {
            if (prev != 0) {
                *prev = previous;
            }
            return entry;
        }
        previous = entry;
    }
    return 0;
}

void RasterCache::Remove(RwTexture *texture) {
    RasterCacheEntry *prev;
    RasterCacheEntry *entry = Find(texture->name, &prev);

    if (entry != 0) {
        RwTextureSetRaster(texture, 0);
        if (--entry->refs <= 0) {
            if (prev != 0) {
                prev->next = entry->next;
            } else {
                m_head = entry->next;
            }
            if (entry->raster != 0) {
                RwRasterDestroy(entry->raster);
            }
            delete entry;
            m_count--;
        }
    }
    RwTextureDestroy(texture);
}

RasterCache::~RasterCache() {
    if (m_head != 0) {
        RasterCacheEntry *next = m_head;

        do {
            RasterCacheEntry *entry = next;

            next = entry->next;
            if (entry->raster != 0) {
                RwRasterDestroy(entry->raster);
            }
            delete entry;
            m_count--;
        } while (next != 0);
        m_head = 0;
    }
}

void RasterCache::Add(RwTexture *texture) {
    const char *name = texture->name;
    RasterCacheEntry *prev = 0;
    RasterCacheEntry *entry = m_head;
    u32 hash = HashName(name);

    for (; entry != 0; entry = entry->next) {
        if (hash == entry->hash && strcmp(name, entry->name) == 0) {
            entry->refs++;
            RwRaster *raster = texture->raster;

            if (entry->raster != 0) {
                RwRasterDestroy(raster);
                RwTextureSetRaster(texture, entry->raster);
            } else {
                entry->raster = raster;
            }
            return;
        }
        prev = entry;
    }

    entry = new RasterCacheEntry;
    entry->hash = hash;
    entry->raster = texture->raster;
    entry->refs = 1;
    entry->next = 0;
    strcpy(entry->name, name);
    if (m_head != 0) {
        prev->next = entry;
    } else {
        m_head = entry;
    }
    m_count++;
}

/* The callbacks that RasterCacheAddTexDictionary and RasterCacheDestroyTexDictionary pass to
 * RwTexDictionaryForAllTextures with the cache as data (names inferred). Each returns the texture,
 * a non-null result that continues the iteration; RemoveTexture returns it after Remove has
 * released it. */
static RwTexture *AddTexture(RwTexture *texture, void *data) {
    static_cast<RasterCache *>(data)->Add(texture);
    return texture;
}

static RwTexture *RemoveTexture(RwTexture *texture, void *data) {
    static_cast<RasterCache *>(data)->Remove(texture);
    return texture;
}

void RasterCacheAddTexDictionary(RwTexDictionary *txd) {
    RasterCache *cache = RasterCacheSingleton::Instance();

    RwTexDictionaryForAllTextures(txd, AddTexture, cache);
    cache->m_dictCount++;
}

void RasterCacheDestroyTexDictionary(RwTexDictionary *txd) {
    RasterCache *cache = RasterCacheSingleton::Instance();

    RwTexDictionaryForAllTextures(txd, RemoveTexture, cache);
    RwTexDictionaryDestroy(txd);
    cache->m_dictCount--;
}

void RasterCacheRemoveTexture(RwTexture *texture) {
    RasterCacheSingleton::Instance()->Remove(texture);
}

s32 RasterCacheGetCount(void) {
    return RasterCacheSingleton::Instance()->m_count;
}

/* Matching workaround: stand-in for a function the linker stripped from the game (inferred; its
 * body is not the original's). The original places the cache's Instance and Create first in the
 * file, before RasterCacheGetCount, the last function defined. Measured here: without this
 * function they follow RasterCacheGetCount; an explicit instantiation of the Singleton at the end
 * of the file does not move them; a function defined last that does not use the singleton leaves
 * them after RasterCacheGetCount; a function defined last that calls Instance puts them right
 * after itself, and the linker strips it (nothing calls it). A possible source layout is therefore
 * a later-defined function that used the singleton and was stripped; that caller is inferred and
 * kept by decision, since no build keeps it or anything that identifies it (the RC1 build has the
 * same contiguous layout). Revisit when the stripped code is known. */
static void RasterCache_Stripped(void) {
    RasterCacheSingleton::Instance();
}
