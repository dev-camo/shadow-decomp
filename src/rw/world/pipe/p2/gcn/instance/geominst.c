/* RenderWare GameCube instancing: the sizes of vertex attributes in a vertex format, and writing
 * positions, normals (also with binormals and tangents, and from compressed normals), prelit
 * colours and texture coordinates into instanced data in a GX component type at a stride. The
 * writers return the size written; a stride of 0 means the component size. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <math.h>

/* the fixed point scales of normals */
#define NORMALSCALES8 64.0f
#define NORMALSCALES16 16384.0f

/* a compressed normal component as a real */
#define VERTEXNORMALCOMPONENT(component) ((1.0f / 128.0f) * (component))

/* The byte size of a vertex position in a vertex descriptor builder's format */
RwUInt32 rwGCNPosGetSize(rwVertexDescriptor *vtxDesc) {
    RwUInt32 size;
    RwUInt32 cnt;
    RwUInt32 fmt;

    cnt = vtxDesc->VATRegA & 1;
    if (cnt == GX_POS_XYZ) {
        cnt = 3;
    } else if (cnt == GX_POS_XY) {
        cnt = 2;
    }

    fmt = (vtxDesc->VATRegA >> 1) & 7;
    switch (fmt) {
    case GX_U8:
    case GX_S8:
        size = cnt;
        break;
    case GX_U16:
    case GX_S16:
        size = cnt * 2;
        break;
    case GX_F32:
        size = cnt * 4;
        break;
    default:
        size = 0;
        break;
    }
    return size;
}

/* The byte size of a vertex normal in the format */
RwUInt32 rwGCNNrmGetSize(rwVertexDescriptor *vtxDesc) {
    RwUInt32 size;
    RwUInt32 fmt = (vtxDesc->VATRegA >> 10) & 7;

    switch (fmt) {
    case GX_S8:
        size = 3;
        break;
    case GX_S16:
        size = 6;
        break;
    case GX_F32:
        size = 12;
        break;
    default:
        size = 0;
        break;
    }
    return size;
}

/* The byte size of a vertex colour of the colour channel in the format */
RwUInt32 rwGCNClrGetSize(rwVertexDescriptor *vtxDesc, RwUInt8 clrNum) {
    RwUInt32 size;
    RwUInt32 fmt = (vtxDesc->VATRegA >> (14 + clrNum * 4)) & 7;

    switch (fmt) {
    case GX_RGB565:
    case GX_RGBA4:
        size = 2;
        break;
    case GX_RGB8:
    case GX_RGBA6:
        size = 3;
        break;
    case GX_RGBX8:
    case GX_RGBA8:
        size = 4;
        break;
    default:
        size = 0;
        break;
    }
    return size;
}

/* The byte size of a vertex texture coordinate of the set in the format */
RwUInt32 rwGCNTexGetSize(rwVertexDescriptor *vtxDesc, RwUInt8 texNum) {
    RwUInt32 size;
    RwUInt32 cnt;
    RwUInt32 fmt;

    switch (texNum) {
    case 0:
        cnt = (vtxDesc->VATRegA >> 21) & 1;
        fmt = (vtxDesc->VATRegA >> 22) & 7;
        break;
    case 1:
        cnt = vtxDesc->VATRegB & 1;
        fmt = (vtxDesc->VATRegB >> 1) & 7;
        break;
    case 2:
        cnt = (vtxDesc->VATRegB >> 9) & 1;
        fmt = (vtxDesc->VATRegB >> 10) & 7;
        break;
    case 3:
        cnt = (vtxDesc->VATRegB >> 18) & 1;
        fmt = (vtxDesc->VATRegB >> 19) & 7;
        break;
    case 4:
        cnt = (vtxDesc->VATRegB >> 27) & 1;
        fmt = (vtxDesc->VATRegB >> 28) & 7;
        break;
    case 5:
        cnt = (vtxDesc->VATRegC >> 5) & 1;
        fmt = (vtxDesc->VATRegC >> 6) & 7;
        break;
    case 6:
        cnt = (vtxDesc->VATRegC >> 14) & 1;
        fmt = (vtxDesc->VATRegC >> 15) & 7;
        break;
    case 7:
        cnt = (vtxDesc->VATRegC >> 23) & 1;
        fmt = (vtxDesc->VATRegC >> 24) & 7;
        break;
    default:
        return 0;
    }

    if (cnt == GX_TEX_ST) {
        cnt = 2;
    } else if (cnt == GX_TEX_S) {
        cnt = 1;
    }
    switch (fmt) {
    case GX_U8:
    case GX_S8:
        size = cnt;
        break;
    case GX_U16:
    case GX_S16:
        size = cnt * 2;
        break;
    case GX_F32:
        size = cnt * 4;
        break;
    default:
        size = 0;
        break;
    }
    return size;
}

/* Writes positions relative to the origin truncated toward zero to a multiple of the fixed point
 * step, scaled to the type's fixed point; floats are written unchanged */
RwUInt32 _rwGCNVtxFmtInstPos3D(RwUInt8 *mem, RwV3d *srcPosition, RwUInt32 fmt, RwReal scale,
                               RwInt32 numVerts, RwUInt32 stride, const RwV3d *offset) {
    RwUInt32 bytesWritten = 0;
    RwReal offsetX;
    RwReal offsetY;
    RwReal offsetZ;

    if (offset != NULL) {
        offsetX = offset->x - (RwReal)fmod(offset->x, 1.0f / scale);
        offsetY = offset->y - (RwReal)fmod(offset->y, 1.0f / scale);
        offsetZ = offset->z - (RwReal)fmod(offset->z, 1.0f / scale);
    } else {
        offsetX = 0.0f;
        offsetY = offsetX;
        offsetZ = offsetX;
    }

    switch (fmt) {
    case GX_U8: {
        RwInt32 i;
        RwUInt8 *dstPosition;

        if (stride == 0) {
            stride = 3 * sizeof(RwUInt8);
        }
        dstPosition = mem;
        for (i = 0; i < numVerts; i++) {
            dstPosition[0] = (RwInt32)(scale * (srcPosition->x - offsetX));
            dstPosition[1] = (RwInt32)(scale * (srcPosition->y - offsetY));
            dstPosition[2] = (RwInt32)(scale * (srcPosition->z - offsetZ));
            srcPosition++;
            dstPosition = (RwUInt8 *)((RwUInt8 *)dstPosition + stride);
        }
        bytesWritten = numVerts * 3;
        break;
    }
    case GX_S8: {
        RwInt32 i;
        RwInt8 *dstPosition;

        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        dstPosition = (RwInt8 *)mem;
        for (i = 0; i < numVerts; i++) {
            dstPosition[0] = (RwInt32)(scale * (srcPosition->x - offsetX));
            dstPosition[1] = (RwInt32)(scale * (srcPosition->y - offsetY));
            dstPosition[2] = (RwInt32)(scale * (srcPosition->z - offsetZ));
            srcPosition++;
            dstPosition = (RwInt8 *)((RwUInt8 *)dstPosition + stride);
        }
        bytesWritten = numVerts * 3;
        break;
    }
    case GX_U16: {
        RwInt32 i;
        RwUInt16 *dstPosition;

        if (stride == 0) {
            stride = 3 * sizeof(RwUInt16);
        }
        dstPosition = (RwUInt16 *)mem;
        for (i = 0; i < numVerts; i++) {
            dstPosition[0] = (RwInt32)(scale * (srcPosition->x - offsetX));
            dstPosition[1] = (RwInt32)(scale * (srcPosition->y - offsetY));
            dstPosition[2] = (RwInt32)(scale * (srcPosition->z - offsetZ));
            srcPosition++;
            dstPosition = (RwUInt16 *)((RwUInt8 *)dstPosition + stride);
        }
        bytesWritten = numVerts * 6;
        break;
    }
    case GX_S16: {
        RwInt32 i;
        RwInt16 *dstPosition;

        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        dstPosition = (RwInt16 *)mem;
        for (i = 0; i < numVerts; i++) {
            dstPosition[0] = (RwInt32)(scale * (srcPosition->x - offsetX));
            dstPosition[1] = (RwInt32)(scale * (srcPosition->y - offsetY));
            dstPosition[2] = (RwInt32)(scale * (srcPosition->z - offsetZ));
            srcPosition++;
            dstPosition = (RwInt16 *)((RwUInt8 *)dstPosition + stride);
        }
        bytesWritten = numVerts * 6;
        break;
    }
    case GX_F32: {
        RwInt32 i;
        RwV3d *dstPosition;

        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        dstPosition = (RwV3d *)mem;
        for (i = 0; i < numVerts; i++) {
            *dstPosition = *srcPosition;
            srcPosition++;
            dstPosition = (RwV3d *)((RwUInt8 *)dstPosition + stride);
        }
        bytesWritten = numVerts * 12;
        break;
    }
    }
    return bytesWritten;
}

/* Writes normals in a signed fixed point type, or as floats */
RwUInt32 _rwGCNVtxFmtInstNrm(RwUInt8 *mem, RwV3d *srcNormal, RwUInt32 fmt, RwInt32 numVerts,
                             RwUInt32 stride) {
    RwUInt32 bytesWritten = 0;

    switch (fmt) {
    case GX_U8:
    case GX_U16:
        break;
    case GX_S8: {
        RwInt32 i;
        RwReal scale;
        RwInt8 *dstNormal;

        scale = NORMALSCALES8;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        dstNormal = (RwInt8 *)mem;
        for (i = 0; i < numVerts; i++) {
            dstNormal[0] = (RwInt32)(srcNormal->x * scale);
            dstNormal[1] = (RwInt32)(srcNormal->y * scale);
            dstNormal[2] = (RwInt32)(srcNormal->z * scale);
            srcNormal++;
            dstNormal = (RwInt8 *)((RwUInt8 *)dstNormal + stride);
        }
        bytesWritten = numVerts * 3;
        break;
    }
    case GX_S16: {
        RwInt32 i;
        RwReal scale;
        RwInt16 *dstNormal;

        scale = NORMALSCALES16;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        dstNormal = (RwInt16 *)mem;
        for (i = 0; i < numVerts; i++) {
            dstNormal[0] = (RwInt32)(srcNormal->x * scale);
            dstNormal[1] = (RwInt32)(srcNormal->y * scale);
            dstNormal[2] = (RwInt32)(srcNormal->z * scale);
            srcNormal++;
            dstNormal = (RwInt16 *)((RwUInt8 *)dstNormal + stride);
        }
        bytesWritten = numVerts * 6;
        break;
    }
    case GX_F32: {
        RwInt32 i;
        RwV3d *dstNormal;

        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        dstNormal = (RwV3d *)mem;
        for (i = 0; i < numVerts; i++) {
            *dstNormal = *srcNormal;
            srcNormal++;
            dstNormal = (RwV3d *)((RwUInt8 *)dstNormal + stride);
        }
        bytesWritten = numVerts * 12;
        break;
    }
    }
    return bytesWritten;
}

/* Writes compressed normals in a signed fixed point type, or as floats */
RwUInt32 _rwGCNVtxFmtInstNrmCmp(RwUInt8 *mem, RpVertexNormal *srcNormal, RwUInt32 fmt,
                                RwInt32 numVerts, RwUInt32 stride) {
    RwUInt32 bytesWritten = 0;

    switch (fmt) {
    case GX_U8:
    case GX_U16:
        break;
    case GX_S8: {
        RwInt32 i;
        RwReal scale;
        RwInt8 *dstNormal;

        scale = NORMALSCALES8;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        dstNormal = (RwInt8 *)mem;
        for (i = 0; i < numVerts; i++) {
            RwV3d normal;
            normal.x = VERTEXNORMALCOMPONENT(srcNormal->x);
            normal.y = VERTEXNORMALCOMPONENT(srcNormal->y);
            normal.z = VERTEXNORMALCOMPONENT(srcNormal->z);
            dstNormal[0] = (RwInt32)(normal.x * scale);
            dstNormal[1] = (RwInt32)(normal.y * scale);
            dstNormal[2] = (RwInt32)(normal.z * scale);
            srcNormal++;
            dstNormal = (RwInt8 *)((RwUInt8 *)dstNormal + stride);
        }
        bytesWritten = numVerts * 3;
        break;
    }
    case GX_S16: {
        RwInt32 i;
        RwReal scale;
        RwInt16 *dstNormal;

        scale = NORMALSCALES16;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        dstNormal = (RwInt16 *)mem;
        for (i = 0; i < numVerts; i++) {
            RwV3d normal;
            normal.x = VERTEXNORMALCOMPONENT(srcNormal->x);
            normal.y = VERTEXNORMALCOMPONENT(srcNormal->y);
            normal.z = VERTEXNORMALCOMPONENT(srcNormal->z);
            dstNormal[0] = (RwInt32)(normal.x * scale);
            dstNormal[1] = (RwInt32)(normal.y * scale);
            dstNormal[2] = (RwInt32)(normal.z * scale);
            srcNormal++;
            dstNormal = (RwInt16 *)((RwUInt8 *)dstNormal + stride);
        }
        bytesWritten = numVerts * 6;
        break;
    }
    case GX_F32: {
        RwInt32 i;
        RwV3d *dstNormal;

        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        dstNormal = (RwV3d *)mem;
        for (i = 0; i < numVerts; i++) {
            RwV3d normal;

            normal.x = VERTEXNORMALCOMPONENT(srcNormal->x);
            normal.y = VERTEXNORMALCOMPONENT(srcNormal->y);
            normal.z = VERTEXNORMALCOMPONENT(srcNormal->z);
            *dstNormal = normal;
            srcNormal++;
            dstNormal = (RwV3d *)((RwUInt8 *)dstNormal + stride);
        }
        bytesWritten = numVerts * 12;
        break;
    }
    }
    return bytesWritten;
}

/* Writes normals for a format with binormals and tangents; the sizes returned count all three
 * vectors only for floats */
RwUInt32 _rwGCNVtxFmtInstNBT(RwUInt8 *mem, RwV3d *srcNormal, RwUInt32 fmt, RwInt32 numVerts,
                             RwUInt32 stride) {
    RwUInt32 bytesWritten = 0;

    switch (fmt) {
    case GX_U8:
    case GX_U16:
        break;
    case GX_S8: {
        RwInt32 i;
        RwReal scale;
        RwInt8 *dstNormal;

        scale = NORMALSCALES8;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        dstNormal = (RwInt8 *)mem;
        for (i = 0; i < numVerts; i++) {
            dstNormal[0] = (RwInt32)(srcNormal->x * scale);
            dstNormal[1] = (RwInt32)(srcNormal->y * scale);
            dstNormal[2] = (RwInt32)(srcNormal->z * scale);
            srcNormal++;
            dstNormal = (RwInt8 *)((RwUInt8 *)dstNormal + stride);
        }
        bytesWritten = numVerts * 3;
        break;
    }
    case GX_S16: {
        RwInt32 i;
        RwReal scale;
        RwInt16 *dstNormal;

        scale = NORMALSCALES16;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        dstNormal = (RwInt16 *)mem;
        for (i = 0; i < numVerts; i++) {
            dstNormal[0] = (RwInt32)(srcNormal->x * scale);
            dstNormal[1] = (RwInt32)(srcNormal->y * scale);
            dstNormal[2] = (RwInt32)(srcNormal->z * scale);
            srcNormal++;
            dstNormal = (RwInt16 *)((RwUInt8 *)dstNormal + stride);
        }
        bytesWritten = numVerts * 6;
        break;
    }
    case GX_F32: {
        RwInt32 i;
        RwV3d *dstNormal;

        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        dstNormal = (RwV3d *)mem;
        for (i = 0; i < numVerts; i++) {
            *dstNormal = *srcNormal;
            srcNormal++;
            dstNormal = (RwV3d *)((RwUInt8 *)dstNormal + stride);
        }
        bytesWritten = numVerts * 36;
        break;
    }
    }
    return bytesWritten;
}

/* Writes compressed normals for a format with binormals and tangents */
RwUInt32 _rwGCNVtxFmtInstNBTCmp(RwUInt8 *mem, RpVertexNormal *srcNormal, RwUInt32 fmt,
                                RwInt32 numVerts, RwUInt32 stride) {
    RwUInt32 bytesWritten = 0;

    switch (fmt) {
    case GX_U8:
    case GX_U16:
        break;
    case GX_S8: {
        RwInt32 i;
        RwReal scale;
        RwInt8 *dstNormal;

        scale = NORMALSCALES8;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        dstNormal = (RwInt8 *)mem;
        for (i = 0; i < numVerts; i++) {
            RwV3d normal;
            normal.x = VERTEXNORMALCOMPONENT(srcNormal->x);
            normal.y = VERTEXNORMALCOMPONENT(srcNormal->y);
            normal.z = VERTEXNORMALCOMPONENT(srcNormal->z);
            dstNormal[0] = (RwInt32)(normal.x * scale);
            dstNormal[1] = (RwInt32)(normal.y * scale);
            dstNormal[2] = (RwInt32)(normal.z * scale);
            srcNormal++;
            dstNormal = (RwInt8 *)((RwUInt8 *)dstNormal + stride);
        }
        bytesWritten = numVerts * 3;
        break;
    }
    case GX_S16: {
        RwInt32 i;
        RwReal scale;
        RwInt16 *dstNormal;

        scale = NORMALSCALES16;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        dstNormal = (RwInt16 *)mem;
        for (i = 0; i < numVerts; i++) {
            RwV3d normal;
            normal.x = VERTEXNORMALCOMPONENT(srcNormal->x);
            normal.y = VERTEXNORMALCOMPONENT(srcNormal->y);
            normal.z = VERTEXNORMALCOMPONENT(srcNormal->z);
            dstNormal[0] = (RwInt32)(normal.x * scale);
            dstNormal[1] = (RwInt32)(normal.y * scale);
            dstNormal[2] = (RwInt32)(normal.z * scale);
            srcNormal++;
            dstNormal = (RwInt16 *)((RwUInt8 *)dstNormal + stride);
        }
        bytesWritten = numVerts * 6;
        break;
    }
    case GX_F32: {
        RwInt32 i;
        RwV3d *dstNormal;

        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        dstNormal = (RwV3d *)mem;
        for (i = 0; i < numVerts; i++) {
            RwV3d normal;

            normal.x = VERTEXNORMALCOMPONENT(srcNormal->x);
            normal.y = VERTEXNORMALCOMPONENT(srcNormal->y);
            normal.z = VERTEXNORMALCOMPONENT(srcNormal->z);
            *dstNormal = normal;
            srcNormal++;
            dstNormal = (RwV3d *)((RwUInt8 *)dstNormal + stride);
        }
        bytesWritten = numVerts * 36;
        break;
    }
    }
    return bytesWritten;
}

/* Writes prelit colours in a GX colour type */
RwUInt32 _rwGCNVtxFmtInstClr(RwUInt8 *mem, RwRGBA *srcColor, RwUInt32 fmt, RwInt32 numVerts,
                             RwUInt32 stride) {
    RwUInt32 bytesWritten = 0;

    switch (fmt) {
    case GX_RGB565: {
        RwInt32 i;
        RwUInt16 *dstColor;

        if (stride == 0) {
            stride = sizeof(RwUInt16);
        }
        dstColor = (RwUInt16 *)mem;
        for (i = 0; i < numVerts; i++) {
            *dstColor = (((srcColor->red >> 3) & 0x1F) << 11) |
                        (((srcColor->green >> 2) & 0x3F) << 5) | ((srcColor->blue >> 3) & 0x1F);
            srcColor++;
            dstColor = (RwUInt16 *)((RwUInt8 *)dstColor + stride);
        }
        bytesWritten = numVerts * 2;
        break;
    }
    case GX_RGB8: {
        RwInt32 i;
        RwUInt8 *dstColor;

        if (stride == 0) {
            stride = 3;
        }
        dstColor = (RwUInt8 *)mem;
        for (i = 0; i < numVerts; i++) {
            dstColor[0] = srcColor->red;
            dstColor[1] = srcColor->green;
            dstColor[2] = srcColor->blue;
            srcColor++;
            dstColor = (RwUInt8 *)((RwUInt8 *)dstColor + stride);
        }
        bytesWritten = numVerts * 3;
        break;
    }
    case GX_RGBA4: {
        RwInt32 i;
        RwUInt16 *dstColor;

        if (stride == 0) {
            stride = sizeof(RwUInt16);
        }
        dstColor = (RwUInt16 *)mem;
        for (i = 0; i < numVerts; i++) {
            *dstColor = (((srcColor->red >> 4) & 0x0F) << 12) |
                        (((srcColor->green >> 4) & 0x0F) << 8) |
                        (((srcColor->blue >> 4) & 0x0F) << 4) | ((srcColor->alpha >> 4) & 0x0F);
            srcColor++;
            dstColor = (RwUInt16 *)((RwUInt8 *)dstColor + stride);
        }
        bytesWritten = numVerts * 2;
        break;
    }
    case GX_RGBA6: {
        RwInt32 i;
        RwUInt8 *dstColor;

        if (stride == 0) {
            stride = 3;
        }
        dstColor = (RwUInt8 *)mem;
        for (i = 0; i < numVerts; i++) {
            dstColor[0] = (srcColor->red & 0xFC) | ((srcColor->green >> 6) & 0x03);
            dstColor[1] = ((srcColor->green << 2) & 0xF0) | ((srcColor->blue >> 4) & 0x0F);
            dstColor[2] = ((srcColor->blue << 4) & 0xC0) | ((srcColor->alpha >> 2) & 0x3F);
            srcColor++;
            dstColor += stride;
        }
        bytesWritten = numVerts * 3;
        break;
    }
    case GX_RGBX8:
    case GX_RGBA8: {
        RwInt32 i;
        RwRGBA *dstColor;

        if (stride == 0) {
            stride = sizeof(RwRGBA);
        }
        dstColor = (RwRGBA *)mem;
        for (i = 0; i < numVerts; i++) {
            *dstColor = *srcColor;
            srcColor++;
            dstColor = (RwRGBA *)((RwUInt8 *)dstColor + stride);
        }
        bytesWritten = numVerts * 4;
        break;
    }
    }
    return bytesWritten;
}

/* Writes texture coordinates scaled to the type's fixed point; floats are written unchanged */
RwUInt32 _rwGCNVtxFmtInstTex(RwUInt8 *mem, RwTexCoords *srcTexCoord, RwUInt32 fmt, RwReal scale,
                             RwInt32 numVerts, RwUInt32 stride) {
    RwUInt32 bytesWritten = 0;

    switch (fmt) {
    case GX_U8: {
        RwInt32 i;
        RwUInt8 *dstTexCoord;

        if (stride == 0) {
            stride = 2 * sizeof(RwUInt8);
        }
        dstTexCoord = mem;
        for (i = 0; i < numVerts; i++) {
            dstTexCoord[0] = (RwInt32)(srcTexCoord->u * scale);
            dstTexCoord[1] = (RwInt32)(srcTexCoord->v * scale);
            srcTexCoord++;
            dstTexCoord += stride;
        }
        bytesWritten = numVerts * 2;
        break;
    }
    case GX_S8: {
        RwInt32 i;
        RwInt8 *dstTexCoord;

        if (stride == 0) {
            stride = 2 * sizeof(RwInt8);
        }
        dstTexCoord = (RwInt8 *)mem;
        for (i = 0; i < numVerts; i++) {
            dstTexCoord[0] = (RwInt32)(srcTexCoord->u * scale);
            dstTexCoord[1] = (RwInt32)(srcTexCoord->v * scale);
            srcTexCoord++;
            dstTexCoord += stride;
        }
        bytesWritten = numVerts * 2;
        break;
    }
    case GX_U16: {
        RwInt32 i;
        RwUInt16 *dstTexCoord;

        if (stride == 0) {
            stride = 2 * sizeof(RwUInt16);
        }
        dstTexCoord = (RwUInt16 *)mem;
        for (i = 0; i < numVerts; i++) {
            dstTexCoord[0] = (RwInt32)(srcTexCoord->u * scale);
            dstTexCoord[1] = (RwInt32)(srcTexCoord->v * scale);
            srcTexCoord++;
            dstTexCoord = (RwUInt16 *)((RwUInt8 *)dstTexCoord + stride);
        }
        bytesWritten = numVerts * 4;
        break;
    }
    case GX_S16: {
        RwInt32 i;
        RwInt16 *dstTexCoord;

        if (stride == 0) {
            stride = 2 * sizeof(RwInt16);
        }
        dstTexCoord = (RwInt16 *)mem;
        for (i = 0; i < numVerts; i++) {
            dstTexCoord[0] = (RwInt32)(srcTexCoord->u * scale);
            dstTexCoord[1] = (RwInt32)(srcTexCoord->v * scale);
            srcTexCoord++;
            dstTexCoord = (RwInt16 *)((RwUInt8 *)dstTexCoord + stride);
        }
        bytesWritten = numVerts * 4;
        break;
    }
    case GX_F32: {
        RwInt32 i;
        RwTexCoords *dstTexCoord;

        if (stride == 0) {
            stride = sizeof(RwTexCoords);
        }
        dstTexCoord = (RwTexCoords *)mem;
        for (i = 0; i < numVerts; i++) {
            *dstTexCoord = *srcTexCoord;
            srcTexCoord++;
            dstTexCoord = (RwTexCoords *)((RwUInt8 *)dstTexCoord + stride);
        }
        bytesWritten = numVerts * 8;
        break;
    }
    }
    return bytesWritten;
}
