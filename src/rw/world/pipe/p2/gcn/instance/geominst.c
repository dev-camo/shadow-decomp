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
RwUInt32 rwGCNPosGetSize(const rwVertexDescriptor *vtxDesc) {
    RwUInt32 cnt;
    RwUInt32 fmt = vtxDesc->VATRegA;

    cnt = fmt & 1;
    if (cnt == GX_POS_XYZ) {
        cnt = 3;
    } else if (cnt == GX_POS_XY) {
        cnt = 2;
    }
    switch ((RwInt32)((fmt >> 1) & 7)) {
    case GX_U8:
    case GX_S8:
        return cnt;
    case GX_U16:
    case GX_S16:
        return cnt * 2;
    case GX_F32:
        return cnt * 4;
    default:
        return 0;
    }
}

/* The byte size of a vertex normal in the format */
RwUInt32 rwGCNNrmGetSize(const rwVertexDescriptor *vtxDesc) {
    switch ((RwInt32)((vtxDesc->VATRegA >> 10) & 7)) {
    case GX_S8:
        return 3;
    case GX_S16:
        return 6;
    case GX_F32:
        return 12;
    default:
        return 0;
    }
}

/* The byte size of a vertex colour of the colour channel in the format */
RwUInt32 rwGCNClrGetSize(const rwVertexDescriptor *vtxDesc, RwUInt8 clrNum) {
    switch ((RwInt32)((vtxDesc->VATRegA >> (14 + clrNum * 4)) & 7)) {
    case GX_RGB565:
    case GX_RGBA4:
        return 2;
    case GX_RGB8:
    case GX_RGBA6:
        return 3;
    case GX_RGBX8:
    case GX_RGBA8:
        return 4;
    default:
        return 0;
    }
}

/* The byte size of a vertex texture coordinate of the set in the format */
RwUInt32 rwGCNTexGetSize(const rwVertexDescriptor *vtxDesc, RwUInt8 texNum) {
    RwUInt32 cnt;
    RwInt32 type;

    switch (texNum) {
    case 0:
        cnt = (vtxDesc->VATRegA >> 21) & 1;
        type = (vtxDesc->VATRegA >> 22) & 7;
        break;
    case 1:
        cnt = vtxDesc->VATRegB & 1;
        type = (vtxDesc->VATRegB >> 1) & 7;
        break;
    case 2:
        cnt = (vtxDesc->VATRegB >> 9) & 1;
        type = (vtxDesc->VATRegB >> 10) & 7;
        break;
    case 3:
        cnt = (vtxDesc->VATRegB >> 18) & 1;
        type = (vtxDesc->VATRegB >> 19) & 7;
        break;
    case 4:
        cnt = (vtxDesc->VATRegB >> 27) & 1;
        type = (vtxDesc->VATRegB >> 28) & 7;
        break;
    case 5:
        cnt = (vtxDesc->VATRegC >> 5) & 1;
        type = (vtxDesc->VATRegC >> 6) & 7;
        break;
    case 6:
        cnt = (vtxDesc->VATRegC >> 14) & 1;
        type = (vtxDesc->VATRegC >> 15) & 7;
        break;
    case 7:
        cnt = (vtxDesc->VATRegC >> 23) & 1;
        type = (vtxDesc->VATRegC >> 24) & 7;
        break;
    default:
        return 0;
    }

    if (cnt == GX_TEX_ST) {
        cnt = 2;
    } else if (cnt == GX_TEX_S) {
        cnt = 1;
    }
    switch (type) {
    case GX_U8:
    case GX_S8:
        return cnt;
    case GX_U16:
    case GX_S16:
        return cnt * 2;
    case GX_F32:
        return cnt * 4;
    default:
        return 0;
    }
}

/* Writes positions relative to the origin truncated toward zero to a multiple of the fixed point
 * step, scaled to the type's fixed point; floats are written unchanged */
RwUInt32 _rwGCNVtxFmtInstPos3D(void *mem, RwV3d *srcPosition, RwInt32 fmt, RwInt32 numVerts,
                               RwUInt32 stride, const RwV3d *offset, RwReal scale) {
    RwUInt32 bytesWritten = 0;
    void *destination;
    RwReal offsetX;
    RwReal offsetY;
    RwReal offsetZ;
    RwInt32 i;

    if (offset != NULL) {
        RwReal step = 1.0f / scale;

        offsetX = offset->x - (RwReal)fmod(offset->x, step);
        offsetY = offset->y - (RwReal)fmod(offset->y, step);
        offsetZ = offset->z - (RwReal)fmod(offset->z, step);
    } else {
        offsetX = 0.0f;
        offsetY = offsetX;
        offsetZ = offsetX;
    }

    switch (fmt) {
    case GX_U8:
        if (stride == 0) {
            stride = 3 * sizeof(RwUInt8);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            const RwV3d *position = srcPosition++;
            ((RwUInt8 *)destination)[0] = scale * (position->x - offsetX);
            ((RwUInt8 *)destination)[1] = scale * (position->y - offsetY);
            ((RwUInt8 *)destination)[2] = scale * (position->z - offsetZ);
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 3;
        break;
    case GX_S8:
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            const RwV3d *position = srcPosition++;
            ((RwInt8 *)destination)[0] = scale * (position->x - offsetX);
            ((RwInt8 *)destination)[1] = scale * (position->y - offsetY);
            ((RwInt8 *)destination)[2] = scale * (position->z - offsetZ);
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 3;
        break;
    case GX_U16:
        if (stride == 0) {
            stride = 3 * sizeof(RwUInt16);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            const RwV3d *position = srcPosition++;
            ((RwUInt16 *)destination)[0] = scale * (position->x - offsetX);
            ((RwUInt16 *)destination)[1] = scale * (position->y - offsetY);
            ((RwUInt16 *)destination)[2] = scale * (position->z - offsetZ);
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 6;
        break;
    case GX_S16:
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            const RwV3d *position = srcPosition++;
            ((RwInt16 *)destination)[0] = scale * (position->x - offsetX);
            ((RwInt16 *)destination)[1] = scale * (position->y - offsetY);
            ((RwInt16 *)destination)[2] = scale * (position->z - offsetZ);
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 6;
        break;
    case GX_F32:
        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            *(RwV3d *)destination = *srcPosition;
            srcPosition++;
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 12;
        break;
    }
    return bytesWritten;
}

/* Writes normals in a signed fixed point type, or as floats */
RwUInt32 _rwGCNVtxFmtInstNrm(void *mem, RwV3d *srcNormal, RwInt32 fmt, RwInt32 numVerts,
                             RwUInt32 stride) {
    RwUInt32 bytesWritten = 0;
    void *destination;
    RwInt32 i;
    RwReal scale;

    switch (fmt) {
    case GX_U8:
    case GX_U16:
        break;
    case GX_S8:
        scale = NORMALSCALES8;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            const RwV3d *normal = srcNormal++;
            ((RwInt8 *)destination)[0] = normal->x * scale;
            ((RwInt8 *)destination)[1] = normal->y * scale;
            ((RwInt8 *)destination)[2] = normal->z * scale;
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 3;
        break;
    case GX_S16:
        scale = NORMALSCALES16;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            const RwV3d *normal = srcNormal++;
            ((RwInt16 *)destination)[0] = normal->x * scale;
            ((RwInt16 *)destination)[1] = normal->y * scale;
            ((RwInt16 *)destination)[2] = normal->z * scale;
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 6;
        break;
    case GX_F32:
        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            *(RwV3d *)destination = *srcNormal;
            srcNormal++;
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 12;
        break;
    }
    return bytesWritten;
}

/* Writes compressed normals in a signed fixed point type, or as floats */
RwUInt32 _rwGCNVtxFmtInstNrmCmp(void *mem, RpVertexNormal *srcNormal, RwInt32 fmt, RwInt32 numVerts,
                                RwUInt32 stride) {
    RwUInt32 bytesWritten = 0;
    void *destination;
    RwInt32 i;
    RwReal scale;

    switch (fmt) {
    case GX_U8:
    case GX_U16:
        break;
    case GX_S8:
        scale = NORMALSCALES8;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            RwV3d normal;
            const RpVertexNormal *source = srcNormal++;

            normal.x = VERTEXNORMALCOMPONENT(source->x);
            normal.y = VERTEXNORMALCOMPONENT(source->y);
            normal.z = VERTEXNORMALCOMPONENT(source->z);
            ((RwInt8 *)destination)[0] = (RwInt32)(normal.x * scale);
            ((RwInt8 *)destination)[1] = (RwInt32)(normal.y * scale);
            ((RwInt8 *)destination)[2] = (RwInt32)(normal.z * scale);
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 3;
        break;
    case GX_S16:
        scale = NORMALSCALES16;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            RwV3d normal;
            const RpVertexNormal *source = srcNormal++;

            normal.x = VERTEXNORMALCOMPONENT(source->x);
            normal.y = VERTEXNORMALCOMPONENT(source->y);
            normal.z = VERTEXNORMALCOMPONENT(source->z);
            ((RwInt16 *)destination)[0] = (RwInt32)(normal.x * scale);
            ((RwInt16 *)destination)[1] = (RwInt32)(normal.y * scale);
            ((RwInt16 *)destination)[2] = (RwInt32)(normal.z * scale);
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 6;
        break;
    case GX_F32:
        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            RwV3d normal;

            normal.x = VERTEXNORMALCOMPONENT(srcNormal->x);
            normal.y = VERTEXNORMALCOMPONENT(srcNormal->y);
            normal.z = VERTEXNORMALCOMPONENT(srcNormal->z);
            srcNormal++;
            *(RwV3d *)destination = normal;
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 12;
        break;
    }
    return bytesWritten;
}

/* Writes normals for a format with binormals and tangents; the sizes returned count all three
 * vectors only for floats */
RwUInt32 _rwGCNVtxFmtInstNBT(void *mem, RwV3d *srcNormal, RwInt32 fmt, RwInt32 numVerts,
                             RwUInt32 stride) {
    RwUInt32 bytesWritten = 0;
    void *destination;
    RwInt32 i;
    RwReal scale;

    switch (fmt) {
    case GX_U8:
    case GX_U16:
        break;
    case GX_S8:
        scale = NORMALSCALES8;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            const RwV3d *normal = srcNormal++;
            ((RwInt8 *)destination)[0] = normal->x * scale;
            ((RwInt8 *)destination)[1] = normal->y * scale;
            ((RwInt8 *)destination)[2] = normal->z * scale;
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 3;
        break;
    case GX_S16:
        scale = NORMALSCALES16;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            const RwV3d *normal = srcNormal++;
            ((RwInt16 *)destination)[0] = normal->x * scale;
            ((RwInt16 *)destination)[1] = normal->y * scale;
            ((RwInt16 *)destination)[2] = normal->z * scale;
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 6;
        break;
    case GX_F32:
        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            *(RwV3d *)destination = *srcNormal;
            srcNormal++;
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 36;
        break;
    }
    return bytesWritten;
}

/* Writes compressed normals for a format with binormals and tangents */
RwUInt32 _rwGCNVtxFmtInstNBTCmp(void *mem, RpVertexNormal *srcNormal, RwInt32 fmt, RwInt32 numVerts,
                                RwUInt32 stride) {
    RwUInt32 bytesWritten = 0;
    void *destination;
    RwInt32 i;
    RwReal scale;

    switch (fmt) {
    case GX_U8:
    case GX_U16:
        break;
    case GX_S8:
        scale = NORMALSCALES8;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            RwV3d normal;
            const RpVertexNormal *source = srcNormal++;

            normal.x = VERTEXNORMALCOMPONENT(source->x);
            normal.y = VERTEXNORMALCOMPONENT(source->y);
            normal.z = VERTEXNORMALCOMPONENT(source->z);
            ((RwInt8 *)destination)[0] = (RwInt32)(normal.x * scale);
            ((RwInt8 *)destination)[1] = (RwInt32)(normal.y * scale);
            ((RwInt8 *)destination)[2] = (RwInt32)(normal.z * scale);
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 3;
        break;
    case GX_S16:
        scale = NORMALSCALES16;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            RwV3d normal;
            const RpVertexNormal *source = srcNormal++;

            normal.x = VERTEXNORMALCOMPONENT(source->x);
            normal.y = VERTEXNORMALCOMPONENT(source->y);
            normal.z = VERTEXNORMALCOMPONENT(source->z);
            ((RwInt16 *)destination)[0] = (RwInt32)(normal.x * scale);
            ((RwInt16 *)destination)[1] = (RwInt32)(normal.y * scale);
            ((RwInt16 *)destination)[2] = (RwInt32)(normal.z * scale);
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 6;
        break;
    case GX_F32:
        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            RwV3d normal;

            normal.x = VERTEXNORMALCOMPONENT(srcNormal->x);
            normal.y = VERTEXNORMALCOMPONENT(srcNormal->y);
            normal.z = VERTEXNORMALCOMPONENT(srcNormal->z);
            srcNormal++;
            *(RwV3d *)destination = normal;
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 36;
        break;
    }
    return bytesWritten;
}

/* Writes prelit colours in a GX colour type */
RwUInt32 _rwGCNVtxFmtInstClr(void *mem, RwRGBA *srcColor, RwInt32 fmt, RwInt32 numVerts,
                             RwUInt32 stride) {
    RwUInt32 bytesWritten = 0;

    switch (fmt) {
    case GX_RGB565: {
        void *destination;
        RwInt32 i;

        if (stride == 0) {
            stride = sizeof(RwUInt16);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            *(RwUInt16 *)destination = (((srcColor->red >> 3) & 0x1F) << 11) |
                                       (((srcColor->green >> 2) & 0x3F) << 5) |
                                       ((srcColor->blue >> 3) & 0x1F);
            srcColor++;
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 2;
        break;
    }
    case GX_RGB8: {
        void *destination;
        RwInt32 i;

        if (stride == 0) {
            stride = 3;
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            const RwRGBA *color = srcColor++;
            ((RwUInt8 *)destination)[0] = color->red;
            ((RwUInt8 *)destination)[1] = color->green;
            ((RwUInt8 *)destination)[2] = color->blue;
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 3;
        break;
    }
    case GX_RGBA4: {
        void *destination;
        RwInt32 i;

        if (stride == 0) {
            stride = sizeof(RwUInt16);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            const RwRGBA *color = srcColor++;
            *(RwUInt16 *)destination = ((color->red & 0xF0) << 8) | ((color->green & 0xF0) << 4) |
                                       (color->blue & 0xF0) | ((color->alpha >> 4) & 0x0F);
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 2;
        break;
    }
    case GX_RGBA6: {
        RwUInt8 *dstColor;
        RwInt32 i;

        if (stride == 0) {
            stride = 3;
        }
        dstColor = mem;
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
        void *destination;
        RwInt32 i;

        if (stride == 0) {
            stride = sizeof(RwRGBA);
        }
        destination = mem;
        for (i = 0; i < numVerts; i++) {
            *(RwRGBA *)destination = *srcColor;
            srcColor++;
            destination = (RwUInt8 *)destination + stride;
        }
        bytesWritten = numVerts * 4;
        break;
    }
    }
    return bytesWritten;
}

/* Writes texture coordinates scaled to the type's fixed point; floats are written unchanged */
RwUInt32 _rwGCNVtxFmtInstTex(void *mem, RwTexCoords *srcTexCoord, RwInt32 fmt, RwInt32 numVerts,
                             RwUInt32 stride, RwReal scale) {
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
            const RwTexCoords *texCoord = srcTexCoord++;
            dstTexCoord[0] = texCoord->u * scale;
            dstTexCoord[1] = texCoord->v * scale;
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
        dstTexCoord = mem;
        for (i = 0; i < numVerts; i++) {
            const RwTexCoords *texCoord = srcTexCoord++;
            dstTexCoord[0] = texCoord->u * scale;
            dstTexCoord[1] = texCoord->v * scale;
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
        dstTexCoord = mem;
        for (i = 0; i < numVerts; i++) {
            const RwTexCoords *texCoord = srcTexCoord++;
            dstTexCoord[0] = texCoord->u * scale;
            dstTexCoord[1] = texCoord->v * scale;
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
        dstTexCoord = mem;
        for (i = 0; i < numVerts; i++) {
            const RwTexCoords *texCoord = srcTexCoord++;
            dstTexCoord[0] = texCoord->u * scale;
            dstTexCoord[1] = texCoord->v * scale;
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
        dstTexCoord = mem;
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
