/* RenderWare GameCube vertex descriptor builder: keeps a vertex attribute format and descriptor
 * in the layouts of the GX VAT and VCD registers, with the attribute counts of the XF vertex
 * specification. */
#include "rw/rpworld.h"

/* Replaces the bits of a register word under a mask with a value */
static inline void SetField(RwUInt32 *word, RwUInt32 mask, RwUInt32 value) {
    *word &= ~mask;
    *word |= mask & value;
}

/* Clears a builder: the VAT A and B words start with the GX byte dequantization and vertex cache
 * enhancement bits set */
void _rwVertexDescriptorInit(rwVertexDescriptor *vtxDesc) {
    vtxDesc->VATID = 0;
    vtxDesc->VATRegA = 0x40000000;
    vtxDesc->VATRegB = 0x80000000;
    vtxDesc->VATRegC = 0;
    vtxDesc->VCDRegLO = 0;
    vtxDesc->VCDRegHI = 0;
    vtxDesc->XFRegINVTXSPEC = 0;
}

/* Sets the GX vertex format the builder is for */
void _rwGCNVertexDescSetVAT(rwVertexDescriptor *vtxDesc, RwInt32 vat) {
    vtxDesc->VATID = vat;
}

/* Sets an attribute's component count, type and fraction in the VAT words. The original's
 * masks clear texture coordinate set 4's count bit with set 3 and leave it out of set 4 (sic). */
void _rwGCNVertexDescSetElementAttr(rwVertexDescriptor *vtxDesc, rwGCNVertexAttribute attr,
                                    rwGCNCompCnt cnt, rwGCNCompType fmt, RwUInt8 frac) {
    switch (attr) {
    case rwGCNVA_POS:
        SetField(&vtxDesc->VATRegA, 0x1FF, cnt | (fmt << 1) | (frac << 4));
        break;
    case rwGCNVA_NRM:
        SetField(&vtxDesc->VATRegA, 0x1E00, (cnt << 9) | (fmt << 10));
        vtxDesc->VATRegA &= ~0x80000000;
        break;
    case rwGCNVA_NBT:
        SetField(&vtxDesc->VATRegA, 0x1E00, (cnt << 9) | (fmt << 10));
        /* the normal index 3 bit */
        if (cnt == rwGCNCC_NRM_NBT3) {
            vtxDesc->VATRegA |= 0x80000000;
        } else {
            vtxDesc->VATRegA &= ~0x80000000;
        }
        break;
    case rwGCNVA_CLR0:
        SetField(&vtxDesc->VATRegA, 0x1E000, (cnt << 13) | (fmt << 14));
        break;
    case rwGCNVA_CLR1:
        SetField(&vtxDesc->VATRegA, 0x1E0000, (cnt << 17) | (fmt << 18));
        break;
    case rwGCNVA_TEX0:
        SetField(&vtxDesc->VATRegA, 0x3FE00000, (cnt << 21) | (fmt << 22) | (frac << 25));
        break;
    case rwGCNVA_TEX1:
        SetField(&vtxDesc->VATRegB, 0x1FF, cnt | (fmt << 1) | (frac << 4));
        break;
    case rwGCNVA_TEX2:
        SetField(&vtxDesc->VATRegB, 0x3FE00, (cnt << 9) | (fmt << 10) | (frac << 13));
        break;
    case rwGCNVA_TEX3:
        SetField(&vtxDesc->VATRegB, 0xFFC0000, (cnt << 18) | (fmt << 19) | (frac << 22));
        break;
    case rwGCNVA_TEX4:
        SetField(&vtxDesc->VATRegB, 0xF0000000, (cnt << 27) | (fmt << 28));
        SetField(&vtxDesc->VATRegC, 0x1F, frac);
        break;
    case rwGCNVA_TEX5:
        SetField(&vtxDesc->VATRegC, 0x3FE0, (cnt << 5) | (fmt << 6) | (frac << 9));
        break;
    case rwGCNVA_TEX6:
        SetField(&vtxDesc->VATRegC, 0x7FC000, (cnt << 14) | (fmt << 15) | (frac << 18));
        break;
    case rwGCNVA_TEX7:
        SetField(&vtxDesc->VATRegC, 0xFF800000, (cnt << 23) | (fmt << 24) | (frac << 27));
        break;
    }
}

/* Sets texture coordinate set n's descriptor mode and counts the sets present */
#define SETTEXCOORDDESC(n)                                                                         \
    do {                                                                                           \
        RwUInt32 i;                                                                                \
        RwUInt32 numTexCoords;                                                                     \
                                                                                                   \
        SetField(&vtxDesc->VCDRegHI, 3 << (2 * (n)), type << (2 * (n)));                           \
        i = 8;                                                                                     \
        numTexCoords = 0;                                                                          \
        while (i-- != 0) {                                                                         \
            if (vtxDesc->VCDRegHI & (3 << (i * 2))) {                                              \
                numTexCoords++;                                                                    \
            }                                                                                      \
        }                                                                                          \
        SetField(&vtxDesc->XFRegINVTXSPEC, 0xF0, numTexCoords << 4);                               \
    } while (0)

/* Sets how an attribute is sent (the VCD mode) and updates the XF attribute counts */
void _rwGCNVertexDescSetElementDesc(rwVertexDescriptor *vtxDesc, rwGCNVertexAttribute attr,
                                    rwGCNAttrType type) {
    switch (attr) {
    case rwGCNVA_PNMTXIDX:
        SetField(&vtxDesc->VCDRegLO, 1, type);
        break;
    case rwGCNVA_TEX0MTXIDX:
    case rwGCNVA_TEX1MTXIDX:
    case rwGCNVA_TEX2MTXIDX:
    case rwGCNVA_TEX3MTXIDX:
    case rwGCNVA_TEX4MTXIDX:
    case rwGCNVA_TEX5MTXIDX:
    case rwGCNVA_TEX6MTXIDX:
    case rwGCNVA_TEX7MTXIDX:
        SetField(&vtxDesc->VCDRegLO, 2 << (attr - 1), type << attr);
        break;
    case rwGCNVA_POS:
        SetField(&vtxDesc->VCDRegLO, 0x600, type << 9);
        break;
    case rwGCNVA_NRM: {
        RwUInt32 numNormals;

        SetField(&vtxDesc->VCDRegLO, 0x1800, type << 11);
        numNormals = 0;
        if (type != rwGCNAT_NONE) {
            numNormals = 1;
        }
        SetField(&vtxDesc->XFRegINVTXSPEC, 0xC, numNormals << 2);
        break;
    }
    case rwGCNVA_NBT: {
        RwUInt32 numNormals;

        SetField(&vtxDesc->VCDRegLO, 0x1800, type << 11);
        numNormals = 0;
        if (type != rwGCNAT_NONE) {
            numNormals = 2;
        }
        SetField(&vtxDesc->XFRegINVTXSPEC, 0xC, numNormals << 2);
        break;
    }
    case rwGCNVA_CLR0:
    case rwGCNVA_CLR1: {
        RwUInt32 numColors;

        /* (sic) the original's mask and shift for color 1 sit one bit below the bits 15-16 that
         * the count below tests: the mask is 0xC000 and the mode is shifted by 14 */
        SetField(&vtxDesc->VCDRegLO, 0x6000 << (attr - rwGCNVA_CLR0), type << (attr + 2));
        numColors = 0;
        if (vtxDesc->VCDRegLO & 0x6000) {
            numColors = 1;
        }
        if (vtxDesc->VCDRegLO & 0x18000) {
            numColors++;
        }
        SetField(&vtxDesc->XFRegINVTXSPEC, 3, numColors);
        break;
    }
    case rwGCNVA_TEX0: {
        RwUInt32 numTexCoords;
        RwUInt32 i;

        SetField(&vtxDesc->VCDRegHI, 3, type);
        i = 8;
        numTexCoords = 0;
        while (i-- != 0) {
            if (vtxDesc->VCDRegHI & (3 << (i * 2))) {
                numTexCoords++;
            }
        }
        SetField(&vtxDesc->XFRegINVTXSPEC, 0xF0, numTexCoords << 4);
        break;
    }
    case rwGCNVA_TEX1:
        SETTEXCOORDDESC(1);
        break;
    case rwGCNVA_TEX2:
        SETTEXCOORDDESC(2);
        break;
    case rwGCNVA_TEX3:
        SETTEXCOORDDESC(3);
        break;
    case rwGCNVA_TEX4:
        SETTEXCOORDDESC(4);
        break;
    case rwGCNVA_TEX5:
        SETTEXCOORDDESC(5);
        break;
    case rwGCNVA_TEX6:
        SETTEXCOORDDESC(6);
        break;
    case rwGCNVA_TEX7:
        SETTEXCOORDDESC(7);
        break;
    }
}

/* Sets the number of attributes, which is the number of vertex descriptors of the instanced
 * data */
void _rwGCNVertexDescSetNumIndexedAttr(rwVertexDescriptor *vtxDesc, RwUInt8 numIndxAttr) {
    vtxDesc->numAttrArrays = numIndxAttr;
}
