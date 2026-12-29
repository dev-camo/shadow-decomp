#ifndef GAME_UNKRASTERCACHE_802E0514_H
#define GAME_UNKRASTERCACHE_802E0514_H

#include <dolphin/types.h>

/* The entry points of the texture raster cache (RasterCache, defined in
 * Game/UnkRasterCache_802E0514.cpp; class and entry-point names inferred from the code). */
struct RwTexDictionary;
struct RwTexture;

extern "C" {
/* Returns the number of entries of the cache, creating the cache on first use (behaviour from
 * its body). */
s32 RasterCacheGetCount(void);
/* Passes texture to the cache's Remove, which releases it (behaviour from its body). texture
 * must not be null. */
void RasterCacheRemoveTexture(RwTexture *texture);
/* Removes each texture of txd from the cache (releasing it), destroys txd with
 * RwTexDictionaryDestroy and counts one dictionary less (behaviour from its body). txd must not be
 * null. Each texture loses one reference in Remove; a texture that has more survives it, stays
 * linked in txd and loses another reference when RwTexDictionaryDestroy destroys txd. Normal
 * teardown requires that the textures hold no references beyond the one that Remove releases. */
void RasterCacheDestroyTexDictionary(RwTexDictionary *txd);
/* Adds each texture of txd to the cache, so that textures of the same name share a raster, and
 * counts one dictionary more (behaviour from its body). txd must not be null. */
void RasterCacheAddTexDictionary(RwTexDictionary *txd);
}

#endif
