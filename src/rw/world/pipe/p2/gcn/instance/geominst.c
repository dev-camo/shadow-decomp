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
RwUInt32 rwGCNPosGetSize(const RpGameCubeVertexDescBuilder *builder) {
    RwUInt32 vatA = builder->vat[0];
    RwUInt32 count = vatA & 1;

    if (count == GX_POS_XYZ) {
        count = 3;
    } else if (count == GX_POS_XY) {
        count = 2;
    }
    switch ((RwInt32)((vatA >> 1) & 7)) {
    case GX_U8:
    case GX_S8:
        return count;
    case GX_U16:
    case GX_S16:
        return count * 2;
    case GX_F32:
        return count * 4;
    default:
        return 0;
    }
}

/* The byte size of a vertex normal in the format */
RwUInt32 rwGCNNrmGetSize(const RpGameCubeVertexDescBuilder *builder) {
    switch ((RwInt32)((builder->vat[0] >> 10) & 7)) {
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
RwUInt32 rwGCNClrGetSize(const RpGameCubeVertexDescBuilder *builder, RwUInt8 channel) {
    switch ((RwInt32)((builder->vat[0] >> (14 + channel * 4)) & 7)) {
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
RwUInt32 rwGCNTexGetSize(const RpGameCubeVertexDescBuilder *builder, RwUInt8 set) {
    RwUInt32 count;
    RwInt32 type;

    switch (set) {
    case 0:
        count = (builder->vat[0] >> 21) & 1;
        type = (builder->vat[0] >> 22) & 7;
        break;
    case 1:
        count = builder->vat[1] & 1;
        type = (builder->vat[1] >> 1) & 7;
        break;
    case 2:
        count = (builder->vat[1] >> 9) & 1;
        type = (builder->vat[1] >> 10) & 7;
        break;
    case 3:
        count = (builder->vat[1] >> 18) & 1;
        type = (builder->vat[1] >> 19) & 7;
        break;
    case 4:
        count = (builder->vat[1] >> 27) & 1;
        type = (builder->vat[1] >> 28) & 7;
        break;
    case 5:
        count = (builder->vat[2] >> 5) & 1;
        type = (builder->vat[2] >> 6) & 7;
        break;
    case 6:
        count = (builder->vat[2] >> 14) & 1;
        type = (builder->vat[2] >> 15) & 7;
        break;
    case 7:
        count = (builder->vat[2] >> 23) & 1;
        type = (builder->vat[2] >> 24) & 7;
        break;
    default:
        return 0;
    }

    if (count == GX_TEX_ST) {
        count = 2;
    } else if (count == GX_TEX_S) {
        count = 1;
    }
    switch (type) {
    case GX_U8:
    case GX_S8:
        return count;
    case GX_U16:
    case GX_S16:
        return count * 2;
    case GX_F32:
        return count * 4;
    default:
        return 0;
    }
}

/* Writes positions relative to the origin truncated toward zero to a multiple of the fixed point
 * step, scaled to the type's fixed point; floats are written unchanged */
RwUInt32 _rwGCNVtxFmtInstPos3D(void *data, RwV3d *positions, RwInt32 type, RwInt32 numVertices,
                               RwUInt32 stride, const RwV3d *origin, RwReal scale) {
    RwUInt32 size = 0;
    void *destination;
    RwReal originX;
    RwReal originY;
    RwReal originZ;
    RwInt32 i;

    if (origin != NULL) {
        RwReal step = 1.0f / scale;

        originX = origin->x - (RwReal)fmod(origin->x, step);
        originY = origin->y - (RwReal)fmod(origin->y, step);
        originZ = origin->z - (RwReal)fmod(origin->z, step);
    } else {
        originX = 0.0f;
        originY = originX;
        originZ = originX;
    }

    switch (type) {
    case GX_U8:
        if (stride == 0) {
            stride = 3 * sizeof(RwUInt8);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwV3d *position = positions++;
            ((RwUInt8 *)destination)[0] = scale * (position->x - originX);
            ((RwUInt8 *)destination)[1] = scale * (position->y - originY);
            ((RwUInt8 *)destination)[2] = scale * (position->z - originZ);
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 3;
        break;
    case GX_S8:
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwV3d *position = positions++;
            ((RwInt8 *)destination)[0] = scale * (position->x - originX);
            ((RwInt8 *)destination)[1] = scale * (position->y - originY);
            ((RwInt8 *)destination)[2] = scale * (position->z - originZ);
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 3;
        break;
    case GX_U16:
        if (stride == 0) {
            stride = 3 * sizeof(RwUInt16);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwV3d *position = positions++;
            ((RwUInt16 *)destination)[0] = scale * (position->x - originX);
            ((RwUInt16 *)destination)[1] = scale * (position->y - originY);
            ((RwUInt16 *)destination)[2] = scale * (position->z - originZ);
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 6;
        break;
    case GX_S16:
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwV3d *position = positions++;
            ((RwInt16 *)destination)[0] = scale * (position->x - originX);
            ((RwInt16 *)destination)[1] = scale * (position->y - originY);
            ((RwInt16 *)destination)[2] = scale * (position->z - originZ);
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 6;
        break;
    case GX_F32:
        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            *(RwV3d *)destination = *positions;
            positions++;
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 12;
        break;
    }
    return size;
}

/* Writes normals in a signed fixed point type, or as floats */
RwUInt32 _rwGCNVtxFmtInstNrm(void *data, RwV3d *normals, RwInt32 type, RwInt32 numVertices,
                             RwUInt32 stride) {
    RwUInt32 size = 0;
    void *destination;
    RwInt32 i;
    RwReal scale;

    switch (type) {
    case GX_U8:
    case GX_U16:
        break;
    case GX_S8:
        scale = NORMALSCALES8;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwV3d *normal = normals++;
            ((RwInt8 *)destination)[0] = normal->x * scale;
            ((RwInt8 *)destination)[1] = normal->y * scale;
            ((RwInt8 *)destination)[2] = normal->z * scale;
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 3;
        break;
    case GX_S16:
        scale = NORMALSCALES16;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwV3d *normal = normals++;
            ((RwInt16 *)destination)[0] = normal->x * scale;
            ((RwInt16 *)destination)[1] = normal->y * scale;
            ((RwInt16 *)destination)[2] = normal->z * scale;
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 6;
        break;
    case GX_F32:
        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            *(RwV3d *)destination = *normals;
            normals++;
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 12;
        break;
    }
    return size;
}

/* Writes compressed normals in a signed fixed point type, or as floats */
RwUInt32 _rwGCNVtxFmtInstNrmCmp(void *data, RpVertexNormal *normals, RwInt32 type,
                                RwInt32 numVertices, RwUInt32 stride) {
    RwUInt32 size = 0;
    void *destination;
    RwInt32 i;
    RwReal scale;

    switch (type) {
    case GX_U8:
    case GX_U16:
        break;
    case GX_S8:
        scale = NORMALSCALES8;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            RwV3d normal;
            const RpVertexNormal *source = normals++;

            normal.x = VERTEXNORMALCOMPONENT(source->x);
            normal.y = VERTEXNORMALCOMPONENT(source->y);
            normal.z = VERTEXNORMALCOMPONENT(source->z);
            ((RwInt8 *)destination)[0] = (RwInt32)(normal.x * scale);
            ((RwInt8 *)destination)[1] = (RwInt32)(normal.y * scale);
            ((RwInt8 *)destination)[2] = (RwInt32)(normal.z * scale);
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 3;
        break;
    case GX_S16:
        scale = NORMALSCALES16;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            RwV3d normal;
            const RpVertexNormal *source = normals++;

            normal.x = VERTEXNORMALCOMPONENT(source->x);
            normal.y = VERTEXNORMALCOMPONENT(source->y);
            normal.z = VERTEXNORMALCOMPONENT(source->z);
            ((RwInt16 *)destination)[0] = (RwInt32)(normal.x * scale);
            ((RwInt16 *)destination)[1] = (RwInt32)(normal.y * scale);
            ((RwInt16 *)destination)[2] = (RwInt32)(normal.z * scale);
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 6;
        break;
    case GX_F32:
        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            RwV3d normal;

            normal.x = VERTEXNORMALCOMPONENT(normals->x);
            normal.y = VERTEXNORMALCOMPONENT(normals->y);
            normal.z = VERTEXNORMALCOMPONENT(normals->z);
            normals++;
            *(RwV3d *)destination = normal;
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 12;
        break;
    }
    return size;
}

/* Writes normals for a format with binormals and tangents; the sizes returned count all three
 * vectors only for floats */
RwUInt32 _rwGCNVtxFmtInstNBT(void *data, RwV3d *normals, RwInt32 type, RwInt32 numVertices,
                             RwUInt32 stride) {
    RwUInt32 size = 0;
    void *destination;
    RwInt32 i;
    RwReal scale;

    switch (type) {
    case GX_U8:
    case GX_U16:
        break;
    case GX_S8:
        scale = NORMALSCALES8;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwV3d *normal = normals++;
            ((RwInt8 *)destination)[0] = normal->x * scale;
            ((RwInt8 *)destination)[1] = normal->y * scale;
            ((RwInt8 *)destination)[2] = normal->z * scale;
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 3;
        break;
    case GX_S16:
        scale = NORMALSCALES16;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwV3d *normal = normals++;
            ((RwInt16 *)destination)[0] = normal->x * scale;
            ((RwInt16 *)destination)[1] = normal->y * scale;
            ((RwInt16 *)destination)[2] = normal->z * scale;
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 6;
        break;
    case GX_F32:
        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            *(RwV3d *)destination = *normals;
            normals++;
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 36;
        break;
    }
    return size;
}

/* Writes compressed normals for a format with binormals and tangents */
RwUInt32 _rwGCNVtxFmtInstNBTCmp(void *data, RpVertexNormal *normals, RwInt32 type,
                                RwInt32 numVertices, RwUInt32 stride) {
    RwUInt32 size = 0;
    void *destination;
    RwInt32 i;
    RwReal scale;

    switch (type) {
    case GX_U8:
    case GX_U16:
        break;
    case GX_S8:
        scale = NORMALSCALES8;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt8);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            RwV3d normal;
            const RpVertexNormal *source = normals++;

            normal.x = VERTEXNORMALCOMPONENT(source->x);
            normal.y = VERTEXNORMALCOMPONENT(source->y);
            normal.z = VERTEXNORMALCOMPONENT(source->z);
            ((RwInt8 *)destination)[0] = (RwInt32)(normal.x * scale);
            ((RwInt8 *)destination)[1] = (RwInt32)(normal.y * scale);
            ((RwInt8 *)destination)[2] = (RwInt32)(normal.z * scale);
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 3;
        break;
    case GX_S16:
        scale = NORMALSCALES16;
        if (stride == 0) {
            stride = 3 * sizeof(RwInt16);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            RwV3d normal;
            const RpVertexNormal *source = normals++;

            normal.x = VERTEXNORMALCOMPONENT(source->x);
            normal.y = VERTEXNORMALCOMPONENT(source->y);
            normal.z = VERTEXNORMALCOMPONENT(source->z);
            ((RwInt16 *)destination)[0] = (RwInt32)(normal.x * scale);
            ((RwInt16 *)destination)[1] = (RwInt32)(normal.y * scale);
            ((RwInt16 *)destination)[2] = (RwInt32)(normal.z * scale);
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 6;
        break;
    case GX_F32:
        if (stride == 0) {
            stride = sizeof(RwV3d);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            RwV3d normal;

            normal.x = VERTEXNORMALCOMPONENT(normals->x);
            normal.y = VERTEXNORMALCOMPONENT(normals->y);
            normal.z = VERTEXNORMALCOMPONENT(normals->z);
            normals++;
            *(RwV3d *)destination = normal;
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 36;
        break;
    }
    return size;
}

/* Writes prelit colours in a GX colour type */
RwUInt32 _rwGCNVtxFmtInstClr(void *data, RwRGBA *colors, RwInt32 type, RwInt32 numVertices,
                             RwUInt32 stride) {
    RwUInt32 size = 0;

    switch (type) {
    case GX_RGB565: {
        void *destination;
        RwInt32 i;

        if (stride == 0) {
            stride = sizeof(RwUInt16);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            *(RwUInt16 *)destination = (((colors->red >> 3) & 0x1F) << 11) |
                                       (((colors->green >> 2) & 0x3F) << 5) |
                                       ((colors->blue >> 3) & 0x1F);
            colors++;
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 2;
        break;
    }
    case GX_RGB8: {
        void *destination;
        RwInt32 i;

        if (stride == 0) {
            stride = 3;
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwRGBA *color = colors++;
            ((RwUInt8 *)destination)[0] = color->red;
            ((RwUInt8 *)destination)[1] = color->green;
            ((RwUInt8 *)destination)[2] = color->blue;
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 3;
        break;
    }
    case GX_RGBA4: {
        void *destination;
        RwInt32 i;

        if (stride == 0) {
            stride = sizeof(RwUInt16);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwRGBA *color = colors++;
            *(RwUInt16 *)destination = ((color->red & 0xF0) << 8) | ((color->green & 0xF0) << 4) |
                                       (color->blue & 0xF0) | ((color->alpha >> 4) & 0x0F);
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 2;
        break;
    }
    case GX_RGBA6: {
        RwUInt8 *bytes;
        RwInt32 i;

        if (stride == 0) {
            stride = 3;
        }
        bytes = data;
        for (i = 0; i < numVertices; i++) {
            bytes[0] = (colors->red & 0xFC) | ((colors->green >> 6) & 0x03);
            bytes[1] = ((colors->green << 2) & 0xF0) | ((colors->blue >> 4) & 0x0F);
            bytes[2] = ((colors->blue << 4) & 0xC0) | ((colors->alpha >> 2) & 0x3F);
            colors++;
            bytes += stride;
        }
        size = numVertices * 3;
        break;
    }
    case GX_RGBX8:
    case GX_RGBA8: {
        void *destination;
        RwInt32 i;

        if (stride == 0) {
            stride = sizeof(RwRGBA);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            *(RwRGBA *)destination = *colors;
            colors++;
            destination = (RwUInt8 *)destination + stride;
        }
        size = numVertices * 4;
        break;
    }
    }
    return size;
}

/* Writes texture coordinates scaled to the type's fixed point; floats are written unchanged */
RwUInt32 _rwGCNVtxFmtInstTex(void *data, RwTexCoords *texCoords, RwInt32 type, RwInt32 numVertices,
                             RwUInt32 stride, RwReal scale) {
    RwUInt32 size = 0;

    switch (type) {
    case GX_U8: {
        RwUInt8 *destination;
        RwInt32 i;

        if (stride == 0) {
            stride = 2 * sizeof(RwUInt8);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwTexCoords *texCoord = texCoords++;
            destination[0] = texCoord->u * scale;
            destination[1] = texCoord->v * scale;
            destination += stride;
        }
        size = numVertices * 2;
        break;
    }
    case GX_S8: {
        RwInt8 *destination;
        RwInt32 i;

        if (stride == 0) {
            stride = 2 * sizeof(RwInt8);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwTexCoords *texCoord = texCoords++;
            destination[0] = texCoord->u * scale;
            destination[1] = texCoord->v * scale;
            destination += stride;
        }
        size = numVertices * 2;
        break;
    }
    case GX_U16: {
        RwUInt16 *destination;
        RwInt32 i;

        if (stride == 0) {
            stride = 2 * sizeof(RwUInt16);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwTexCoords *texCoord = texCoords++;
            destination[0] = texCoord->u * scale;
            destination[1] = texCoord->v * scale;
            destination = (RwUInt16 *)((RwUInt8 *)destination + stride);
        }
        size = numVertices * 4;
        break;
    }
    case GX_S16: {
        RwInt16 *destination;
        RwInt32 i;

        if (stride == 0) {
            stride = 2 * sizeof(RwInt16);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            const RwTexCoords *texCoord = texCoords++;
            destination[0] = texCoord->u * scale;
            destination[1] = texCoord->v * scale;
            destination = (RwInt16 *)((RwUInt8 *)destination + stride);
        }
        size = numVertices * 4;
        break;
    }
    case GX_F32: {
        RwTexCoords *destination;
        RwInt32 i;

        if (stride == 0) {
            stride = sizeof(RwTexCoords);
        }
        destination = data;
        for (i = 0; i < numVertices; i++) {
            *destination = *texCoords;
            texCoords++;
            destination = (RwTexCoords *)((RwUInt8 *)destination + stride);
        }
        size = numVertices * 8;
        break;
    }
    }
    return size;
}
