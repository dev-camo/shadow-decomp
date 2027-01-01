/* RasterCache (inferred name matching the four RasterCache* entry points; no RTTI): a cache of the
 * rasters that the textures of loaded texture dictionaries share by name. The original file name
 * is unknown. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/System/RasterCache.h"
#include "Game/System/Singleton.h"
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
    RasterCache();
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
    void Add(RwTexture *texture) {
        const char *name = texture->name;
        RasterCacheEntry *entry = m_head;
        RasterCacheEntry *prev = 0;
        u32 hash = HashName(name);

        for (; entry; entry = entry->next) {
            if (hash == entry->hash && strcmp(name, entry->name) == 0) {
                entry->refs++;
                RwRaster *raster = texture->raster;

                if (entry->raster) {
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
        if (m_head) {
            prev->next = entry;
        } else {
            m_head = entry;
        }
        m_count++;
    }
    /* Detaches texture from its entry (name inferred): sets its raster to null, then passes the
     * texture to RwTextureDestroy, which releases one reference. The entry loses one count; at 0 or
     * below it is unlinked, its raster destroyed if it has one and the entry freed. A texture whose
     * name has no entry is only passed to RwTextureDestroy. The texture is not checked against the
     * entry: one that was never added but has a cached name loses its own raster pointer (the
     * raster is not destroyed) and takes a count from the entry. texture must not be null. */
    void Remove(RwTexture *texture);
    /* Returns the entry of name, or null; when found and prev is not null, stores the entry
     * before it (null for the first) in *prev (name inferred). */
    RasterCacheEntry *Find(const char *name, RasterCacheEntry **prev) {
        u32 hash = HashName(name);
        RasterCacheEntry *entry;
        RasterCacheEntry *previous = 0;

        for (entry = m_head; entry; entry = entry->next) {
            if (hash == entry->hash && strcmp(name, entry->name) == 0) {
                if (prev) {
                    *prev = previous;
                }
                return entry;
            }
            previous = entry;
        }
        return 0;
    }

    /* The hash of a texture name: the sum of its characters, each shifted left by its index modulo
     * 32 (name and const inferred). The plain form gives the PS2 release's (SLUS-21261) code, which
     * a cast of the character to u32 changes. It relies on the original compilers: char is signed
     * there, so a character above 0x7F counts as negative, and the shift moves the 32 bits of its
     * value, also when that is negative or gets too large for an int. With an unsigned char such
     * names have other hashes. The result stays the same, because Add and Find both take the hash
     * from here and compare the names when it is equal. The GameCube and North American Xbox
     * releases expand this function in Find and Add; the PS2 release keeps it at 0x5F9BB0, called
     * from AddTexture at 0x5F9AB8 and from Remove at 0x5F9CC4. */
    u32 HashName(const char *name) const {
        u32 hash = 0;

        for (u32 i = 0; *name != '\0'; name++, i++) {
            hash += *name << (i % 32);
        }
        return hash;
    }

    /* The work of RasterCacheAddTexDictionary, RasterCacheDestroyTexDictionary and
     * RasterCacheGetCount (names inferred). */
    void AddTexDictionary(RwTexDictionary *txd) {
        RwTexDictionaryForAllTextures(txd, AddTexture, this);
        m_dictCount++;
    }
    void DestroyTexDictionary(RwTexDictionary *txd) {
        RwTexDictionaryForAllTextures(txd, RemoveTexture, this);
        RwTexDictionaryDestroy(txd);
        m_dictCount--;
    }
    s32 GetCount() const {
        return m_count;
    }

    /* The callbacks that AddTexDictionary and DestroyTexDictionary pass to
     * RwTexDictionaryForAllTextures with the cache as data (names inferred). Each returns the
     * texture, a non-null result that continues the iteration; RemoveTexture returns it after
     * Remove has released it. */
    static RwTexture *AddTexture(RwTexture *texture, void *data);
    static RwTexture *RemoveTexture(RwTexture *texture, void *data);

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

void RasterCache::Remove(RwTexture *texture) {
    RasterCacheEntry *prev;
    RasterCacheEntry *entry = Find(texture->name, &prev);

    if (entry) {
        RwTextureSetRaster(texture, 0);
        if (--entry->refs <= 0) {
            if (prev) {
                prev->next = entry->next;
            } else {
                m_head = entry->next;
            }
            if (entry->raster) {
                RwRasterDestroy(entry->raster);
            }
            delete entry;
            m_count--;
        }
    }
    RwTextureDestroy(texture);
}

RasterCache::RasterCache() : m_head(0), m_count(0), m_dictCount(0) {}

RasterCache::~RasterCache() {
    if (m_head) {
        RasterCacheEntry *next = m_head;

        do {
            RasterCacheEntry *entry = next;

            next = entry->next;
            if (entry->raster) {
                RwRasterDestroy(entry->raster);
            }
            delete entry;
            m_count--;
        } while (next);
        m_head = 0;
    }
}

RwTexture *RasterCache::AddTexture(RwTexture *texture, void *data) {
    static_cast<RasterCache *>(data)->Add(texture);
    return texture;
}

RwTexture *RasterCache::RemoveTexture(RwTexture *texture, void *data) {
    static_cast<RasterCache *>(data)->Remove(texture);
    return texture;
}

void RasterCacheAddTexDictionary(RwTexDictionary *txd) {
    RasterCacheSingleton::Instance()->AddTexDictionary(txd);
}

void RasterCacheDestroyTexDictionary(RwTexDictionary *txd) {
    RasterCacheSingleton::Instance()->DestroyTexDictionary(txd);
}

void RasterCacheRemoveTexture(RwTexture *texture) {
    RasterCacheSingleton::Instance()->Remove(texture);
}

s32 RasterCacheGetCount() {
    return RasterCacheSingleton::Instance()->GetCount();
}

/* Matching workaround: stand-in for a function that the linker probably stripped from the game (its
 * body is not the original's). In the GameCube releases and in the PS2 release (SLUS-21261) the
 * cache's Instance stands in front of RasterCacheGetCount, the last function that is left. That
 * order suggests another user of the cache that was defined behind it. In the PS2 release Create
 * stands behind RasterCacheRemoveTexture, the first function that expands Instance. That suggests
 * that the missing function called Instance, as that compiler does for the object of an inline
 * member function. Measured: without this function Instance follows RasterCacheGetCount on both
 * machines, and with a plain Instance() in it Create comes first on the PS2. What the original
 * function did is unknown; a getter for m_dictCount, which nothing reads, would fit. Revisit when
 * the stripped code is known. */
static s32 RasterCache_Stripped() {
    return RasterCacheSingleton::Instance()->GetCount();
}
