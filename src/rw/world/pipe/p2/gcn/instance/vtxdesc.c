/* RenderWare GameCube vertex descriptor builder: keeps a vertex attribute format and descriptor
 * in the layouts of the GX VAT and VCD registers, with the attribute counts of the XF vertex
 * specification. */
#include "rw/rpworld.h"

/* Replaces the bits of word that mask covers with those of value */
#define SETFIELD(word, mask, value)                                                                \
    do {                                                                                           \
        (word) &= ~(mask);                                                                         \
        (word) |= (mask) & (value);                                                                \
    } while (0)

/* Clears a builder: the VAT A and B words start with the GX byte dequantization and vertex cache
 * enhancement bits set */
rwVertexDescriptor *_rwVertexDescriptorInit(rwVertexDescriptor *vtxDesc) {
    vtxDesc->VATID = 0;
    vtxDesc->VATRegA = 0x40000000;
    vtxDesc->VATRegB = 0x80000000;
    vtxDesc->VATRegC = 0;
    vtxDesc->VCDRegLO = 0;
    vtxDesc->VCDRegHI = 0;
    vtxDesc->XFRegINVTXSPEC = 0;
    return vtxDesc;
}

/* Sets the GX vertex format the builder is for */
void _rwGCNVertexDescSetVAT(rwVertexDescriptor *vtxDesc, RwUInt32 vat) {
    vtxDesc->VATID = vat;
}

/* Sets an attribute's component count, type and fraction in the VAT words. The original's
 * masks clear texture coordinate set 4's count bit with set 3 and leave it out of set 4 (sic). */
void _rwGCNVertexDescSetElementAttr(rwVertexDescriptor *vtxDesc, rwGCNVertexAttribute attr,
                                    rwGCNCompCnt cnt, rwGCNCompType fmt, RwUInt8 frac) {
    switch (attr) {
    case rwGCNVA_POS:
        SETFIELD(vtxDesc->VATRegA, 0x1FF, cnt | (fmt << 1) | (frac << 4));
        break;
    case rwGCNVA_NRM:
        SETFIELD(vtxDesc->VATRegA, 0x1E00, (cnt << 9) | (fmt << 10));
        vtxDesc->VATRegA &= ~0x80000000;
        break;
    case rwGCNVA_NBT:
        SETFIELD(vtxDesc->VATRegA, 0x1E00, (cnt << 9) | (fmt << 10));
        /* the normal index 3 bit */
        if (cnt == rwGCNCC_NRM_NBT3) {
            vtxDesc->VATRegA |= 0x80000000;
        } else {
            vtxDesc->VATRegA &= ~0x80000000;
        }
        break;
    case rwGCNVA_CLR0:
        SETFIELD(vtxDesc->VATRegA, 0x1E000, (cnt << 13) | (fmt << 14));
        break;
    case rwGCNVA_CLR1:
        SETFIELD(vtxDesc->VATRegA, 0x1E0000, (cnt << 17) | (fmt << 18));
        break;
    case rwGCNVA_TEX0:
        SETFIELD(vtxDesc->VATRegA, 0x3FE00000, (cnt << 21) | (fmt << 22) | (frac << 25));
        break;
    case rwGCNVA_TEX1:
        SETFIELD(vtxDesc->VATRegB, 0x1FF, cnt | (fmt << 1) | (frac << 4));
        break;
    case rwGCNVA_TEX2:
        SETFIELD(vtxDesc->VATRegB, 0x3FE00, (cnt << 9) | (fmt << 10) | (frac << 13));
        break;
    case rwGCNVA_TEX3:
        SETFIELD(vtxDesc->VATRegB, 0xFFC0000, (cnt << 18) | (fmt << 19) | (frac << 22));
        break;
    case rwGCNVA_TEX4:
        SETFIELD(vtxDesc->VATRegB, 0xF0000000, (cnt << 27) | (fmt << 28));
        SETFIELD(vtxDesc->VATRegC, 0x1F, frac);
        break;
    case rwGCNVA_TEX5:
        SETFIELD(vtxDesc->VATRegC, 0x3FE0, (cnt << 5) | (fmt << 6) | (frac << 9));
        break;
    case rwGCNVA_TEX6:
        SETFIELD(vtxDesc->VATRegC, 0x7FC000, (cnt << 14) | (fmt << 15) | (frac << 18));
        break;
    case rwGCNVA_TEX7:
        SETFIELD(vtxDesc->VATRegC, 0xFF800000, (cnt << 23) | (fmt << 24) | (frac << 27));
        break;
    }
}

/* Sets texture coordinate set n's descriptor mode and counts the sets present */
#define SETTEXCOORDDESC(n)                                                                         \
    do {                                                                                           \
        SETFIELD(vtxDesc->VCDRegHI, 3 << (2 * (n)), type << (2 * (n)));                            \
        i = 8;                                                                                     \
        numTex = 0;                                                                                \
        while (i-- != 0) {                                                                         \
            if (vtxDesc->VCDRegHI & (3 << (i * 2))) {                                              \
                numTex++;                                                                          \
            }                                                                                      \
        }                                                                                          \
        SETFIELD(vtxDesc->XFRegINVTXSPEC, 0xF0, numTex << 4);                                      \
    } while (0)

/* Sets how an attribute is sent (the VCD mode) and updates the XF attribute counts */
void _rwGCNVertexDescSetElementDesc(rwVertexDescriptor *vtxDesc, rwGCNVertexAttribute attr,
                                    rwGCNAttrType type) {
    RwUInt32 numTex;
    RwUInt32 i;

    switch (attr) {
    case rwGCNVA_PNMTXIDX:
        SETFIELD(vtxDesc->VCDRegLO, 1, type);
        break;
    case rwGCNVA_TEX0MTXIDX:
    case rwGCNVA_TEX1MTXIDX:
    case rwGCNVA_TEX2MTXIDX:
    case rwGCNVA_TEX3MTXIDX:
    case rwGCNVA_TEX4MTXIDX:
    case rwGCNVA_TEX5MTXIDX:
    case rwGCNVA_TEX6MTXIDX:
    case rwGCNVA_TEX7MTXIDX:
        SETFIELD(vtxDesc->VCDRegLO, 2u << (attr - 1), type << attr);
        break;
    case rwGCNVA_POS:
        SETFIELD(vtxDesc->VCDRegLO, 0x600, type << 9);
        break;
    case rwGCNVA_NRM: {
        RwInt32 numNrm;

        SETFIELD(vtxDesc->VCDRegLO, 0x1800, type << 11);
        numNrm = 0;
        if (type != rwGCNAT_NONE) {
            numNrm = 1;
        }
        SETFIELD(vtxDesc->XFRegINVTXSPEC, 0xC, numNrm << 2);
        break;
    }
    case rwGCNVA_NBT: {
        RwInt32 numNrm;

        SETFIELD(vtxDesc->VCDRegLO, 0x1800, type << 11);
        numNrm = 0;
        if (type != rwGCNAT_NONE) {
            numNrm = 2;
        }
        SETFIELD(vtxDesc->XFRegINVTXSPEC, 0xC, numNrm << 2);
        break;
    }
    case rwGCNVA_CLR0:
    case rwGCNVA_CLR1: {
        RwUInt32 numcols;

        /* (sic) the original's mask and shift for color 1 sit one bit below the bits 15-16 that
         * the count below tests: the mask is 0xC000 and the mode is shifted by 14 */
        SETFIELD(vtxDesc->VCDRegLO, 0x6000u << (attr - rwGCNVA_CLR0), type << (attr + 2));
        numcols = 0;
        if (vtxDesc->VCDRegLO & 0x6000) {
            numcols = 1;
        }
        if (vtxDesc->VCDRegLO & 0x18000) {
            numcols++;
        }
        SETFIELD(vtxDesc->XFRegINVTXSPEC, 3, numcols);
        break;
    }
    case rwGCNVA_TEX0:
        SETTEXCOORDDESC(0);
        break;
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
