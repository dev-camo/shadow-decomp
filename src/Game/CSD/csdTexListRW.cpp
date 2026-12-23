/* csdTexListRW.cpp (file name from the texture array allocation). */
#include "Game/CSD/CTexListRW.h"
#include "Game/CSD/csdBase.h"
#include "rw/rwcore.h"

namespace Chao {
namespace CSD {

/* The release policy the texture lists give their holders (inferred). */
static RCPtr<CTexList>::DeleteRelease s_deleteRelease;

/* Called for every texture of a dictionary: the first pass counts them, the second stores their
 * rasters through the cursor its data argument points at. */
static RwTexture *CountTexture(RwTexture *texture, void *count) {
    ++*static_cast<int *>(count);
    return texture;
}

static RwTexture *StoreTexture(RwTexture *texture, void *cursor) {
    RwRaster **&slot = *static_cast<RwRaster ***>(cursor);
    *slot = texture->raster;
    ++slot;
    return texture;
}

TexArray::TexArray(RwTexDictionary *dict) : m_rasters(NULL), m_count(0) {
    if (dict == NULL) {
        return;
    }
    RwTexDictionaryForAllTextures(dict, CountTexture, &m_count);
    m_rasters = static_cast<RwRaster **>(Alloc(m_count * sizeof(RwRaster *), __FILE__, __LINE__));
    if (m_rasters == NULL) {
        return;
    }
    RwRaster **first = m_rasters;
    RwTexDictionaryForAllTextures(dict, StoreTexture, &m_rasters);
    m_rasters = first;
}

TexArray::~TexArray() {
    if (m_rasters != NULL) {
        Free(m_rasters);
    }
}

CTexListRW::~CTexListRW() {
    /* The explicit test matters: a bare delete compiles to one branch fewer than the original. */
    if (m_textures != NULL) {
        delete m_textures;
    }
    if (m_dict != NULL) {
        RwTexDictionaryDestroy(m_dict);
    }
}

int CTexListRW::Load(const void *data, u32 size) {
    if (size != 0) {
        RwMemory memory;
        memory.length = size;
        memory.start = const_cast<RwUInt8 *>(static_cast<const RwUInt8 *>(data));
        RwStream *stream = RwStreamOpen(rwSTREAMMEMORY, rwSTREAMREAD, &memory);
        if (stream != NULL) {
            if (RwStreamFindChunk(stream, rwID_TEXDICTIONARY, NULL, NULL)) {
                m_dict = RwTexDictionaryStreamRead(stream);
            }
            RwStreamClose(stream, &memory);
        }
        if (stream == NULL || m_dict == NULL) {
            return 0;
        }
    }
    m_textures = new TexArray(m_dict);
    if (m_textures == NULL) {
        return 0;
    }
    return 1;
}

/* A negative texture number selects no texture. */
void CTexListRW::fn_803637CC(int texture, const std::int32_t *values, int valueCount) {
    if (texture < 0) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        return;
    }
    RwTexDictionarySetCurrent(m_dict);
    if (m_textures != NULL) {
        RwRaster *raster = m_textures->Get(texture);
        if (raster != NULL) {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        }
    }
}

void CTexListRW::fn_80363724(int addressU, int addressV, const std::int32_t *values,
                             int valueCount) {
    int u;
    int v;

    switch (addressU) {
    case 0:
        u = rwTEXTUREADDRESSWRAP;
        break;
    case 1:
        u = rwTEXTUREADDRESSCLAMP;
        break;
    }
    switch (addressV) {
    case 0:
        v = rwTEXTUREADDRESSWRAP;
        break;
    case 1:
        v = rwTEXTUREADDRESSCLAMP;
        break;
    }
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSU, (void *)u);
    RwRenderStateSet(rwRENDERSTATETEXTUREADDRESSV, (void *)v);
}

void CTexListRW::fn_803636C8(int texture, int filter, const std::int32_t *values, int valueCount) {
    int rwFilter;

    switch (filter) {
    case 0:
        rwFilter = rwFILTERNEAREST;
        break;
    case 1:
        rwFilter = rwFILTERLINEAR;
        break;
    }
    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFilter);
}

RCPtr<CTexList> CTexListRW::Create() {
    return RCPtr<CTexList>(new CTexListRW, s_deleteRelease);
}

u32 CTexListRW::GetType() {
    return '.RWT';
}

} // namespace CSD
} // namespace Chao
