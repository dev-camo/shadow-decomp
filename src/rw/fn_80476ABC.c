/* RenderWare 2D toolkit path streaming and stroking. The original file name is unknown. */
#include "rw/rt2d.h"

/* The stream path flags */
#define rt2dSTREAMPATHCLOSED 0x1
#define rt2dSTREAMPATHFLAT 0x2
#define rt2dSTREAMPATHNEXT 0x4

/* Reads a subpath's points after its stream header, then the subpaths that follow it */
Rt2dPath *fn_80476ABC(Rt2dPath *path, rt2dStreamPath *header, RwStream *stream) {
    rt2dPathNode *points;
    RwInt32 i;
    Rt2dPath *subpath;

    fn_804760C8(path);
    path->curr = path;
    path->numPoints = header->numPoints;
    path->closed = header->flags & rt2dSTREAMPATHCLOSED;
    path->flat = (header->flags & rt2dSTREAMPATHFLAT) != 0;
    path->field_0x10 = header->inset;
    points = RwMalloc(path->numPoints * sizeof(rt2dPathNode), rwMEMHINTDUR_EVENT | rwID_2DPATH);
    if (points == NULL) {
        return NULL;
    }
    if (path->numPoints != 0) {
        if (path->numPoints * sizeof(rt2dPathNode) !=
            fn_80480D4C(stream, points, path->numPoints * sizeof(rt2dPathNode))) {
            return NULL;
        }
        fn_8047D158(points, path->numPoints * sizeof(rt2dPathNode));
    }
    for (i = 0; i < header->numPoints; i++) {
        rt2dPathNode *node = &points[i];

        RwMemFloat32ToReal(&node->pos, sizeof(node->pos));
        RwMemFloat32ToReal(&node->normal, sizeof(node->normal));
        RwMemFloat32ToReal(&node->dist, sizeof(node->dist));
    }
    path->points = points;
    if (header->flags & rt2dSTREAMPATHNEXT) {
        if (fn_8047CF50(stream, rwID_2DPATH, NULL, NULL)) {
            path->next = fn_80476C4C(stream);
        } else {
            return NULL;
        }
    }
    for (subpath = path->next; subpath != NULL; subpath = subpath->next) {
        subpath->curr = path;
    }
    return path;
}

/* Reads a path and the subpaths that follow it from a stream,
 * discarding the new path if reading fails */
Rt2dPath *fn_80476C4C(RwStream *stream) {
    Rt2dPath *result;
    Rt2dPath *path;
    rt2dStreamPath header;

    path = fn_80476490();
    result = path;
    if (fn_80480D4C(stream, &header, sizeof(header)) != sizeof(header)) {
        result = NULL;
    } else {
        fn_8047D254(&header, sizeof(header));
        switch (header.type) {
        case 1:
            result = fn_80476ABC(path, &header, stream);
            break;
        }
    }
    if (result == NULL) {
        fn_80475E2C(path);
    }
    return result;
}

/* Sets a stroke vertex's colour and texture coordinates from a brush edge.
 *
 * Matching workaround: the uniform colour is read into byte locals before it is stored; storing
 * each component straight from the brush changes register allocation. Revisit when the original
 * form of the colour copy is found. */
#define STROKEVERTEX(vertex, edge, dedge, dist, col)                                               \
    do {                                                                                           \
        if (brush->flag & FIELDRGBA) {                                                             \
            RwRGBARealScale(&(col), &brush->dedge.col, (dist) * invLength);                        \
            RwRGBARealAdd(&(col), &brush->edge.col, &(col));                                       \
            (vertex)->r = (RwInt32)(col).red;                                                      \
            (vertex)->g = (RwInt32)(col).green;                                                    \
            (vertex)->b = (RwInt32)(col).blue;                                                     \
            (vertex)->a = (RwInt32)(col).alpha;                                                    \
        } else {                                                                                   \
            RwUInt8 red_ = brush->colorCache.red;                                                  \
            RwUInt8 green_ = brush->colorCache.green;                                              \
            RwUInt8 blue_ = brush->colorCache.blue;                                                \
            RwUInt8 alpha_ = brush->colorCache.alpha;                                              \
                                                                                                   \
            (vertex)->r = red_;                                                                    \
            (vertex)->g = green_;                                                                  \
            (vertex)->b = blue_;                                                                   \
            (vertex)->a = alpha_;                                                                  \
        }                                                                                          \
        if (brush->flag & FIELDUV) {                                                               \
            RwReal t_ = (dist) * invLength;                                                        \
            RwV2d uv_;                                                                             \
                                                                                                   \
            uv_.x = brush->dedge.uv.x * t_;                                                        \
            uv_.y = brush->dedge.uv.y * t_;                                                        \
            uv_.x = brush->edge.uv.x + uv_.x;                                                      \
            uv_.y = brush->edge.uv.y + uv_.y;                                                      \
            (vertex)->u = uv_.x;                                                                   \
            (vertex)->v = uv_.y;                                                                   \
        }                                                                                          \
    } while (0)

/* Draws the triangle strip so far */
#define FLUSHSTROKE()                                                                              \
    do {                                                                                           \
        if (fn_8049A82C(lbl_805E1950.vertexBuffer, numVertices, ltm,                               \
                        lbl_805E1950.field_0x31C | (brush->texture != NULL)) != NULL) {            \
            fn_8049A95C(rwPRIMTYPETRISTRIP, lbl_805E1950.indices, numVertices);                    \
            fn_8049A90C();                                                                         \
        }                                                                                          \
    } while (0)

/* Strokes each subpath with the brush as a triangle strip along it, the brush's half width out
 * from the path's inset on each side, coloured and textured along the path length */
Rt2dPath *fn_80476CF8(Rt2dPath *path, Rt2dBrush *brush) {
    if (path != NULL) {
        RwInt32 numPoints;
        rt2dPathNode *node;
        RwInt32 i;
        RwInt32 numVertices;
        RwMatrix *ltm;
        Rt2dPath *flat;
        RwIm3DVertex *vertex;
        RwReal outer;
        RwReal inner;
        RwReal invLength;
        RwReal layerDepth;
        RwReal halfwidth;
        RwReal inset;
        RwV2d offset;
        RwV2d position;
        RwRGBAReal col;

        ltm = fn_804749CC();
        halfwidth = brush->halfwidth;
        layerDepth = lbl_805E1950.layerDepth;
        inset = path->field_0x10;
        flat = path;

        if (!path->flat) {
            flat = fn_8047548C();
            fn_804758C8(flat, path);
        }
        if (flat->numPoints == rt2dPATHLOCKED) {
            node = fn_8047DFAC(flat->points);
        } else {
            node = flat->points;
        }
        numPoints = flat->numPoints;
        if (numPoints == rt2dPATHLOCKED) {
            numPoints = fn_8047E03C(flat->points);
        }

        if (brush->texture != NULL) {
            RwUInt32 address = 0;
            RwUInt32 filter = RwTextureGetFilterMode(brush->texture);
            RwUInt32 addressU = RwTextureGetAddressingU(brush->texture);

            if (addressU == RwTextureGetAddressingV(brush->texture)) {
                address = RwTextureGetAddressingV(brush->texture);
            }
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, brush->texture->raster);
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)filter);
            RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS, (void *)address);
        } else {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        }

        outer = halfwidth + inset;
        inner = halfwidth - inset;
        vertex = lbl_805E1950.vertexBuffer;
        numVertices = 0;
        invLength = 1.0f / node[numPoints - 1].dist;
        for (i = 0; i < numPoints; i++, node++) {
            /* each point adds two vertices, one on each side of the stroke */
            if (numVertices >= rt2dVERTEXBUFFERSIZE - 2) {
                FLUSHSTROKE();
                vertex = lbl_805E1950.vertexBuffer;
                numVertices = 0;
                /* the next strip starts again from the previous point */
                i--;
                node--;
            }
            offset.x = node->normal.x * outer;
            offset.y = node->normal.y * outer;
            position.x = node->pos.x - offset.x;
            position.y = node->pos.y - offset.y;
            vertex[0].x = position.x;
            vertex[0].y = position.y;
            vertex[0].z = layerDepth;
            STROKEVERTEX(&vertex[0], top, dtop, node->dist, col);
            offset.x = node->normal.x * inner;
            offset.y = node->normal.y * inner;
            position.x = node->pos.x + offset.x;
            position.y = node->pos.y + offset.y;
            vertex[1].x = position.x;
            vertex[1].y = position.y;
            vertex[1].z = layerDepth;
            STROKEVERTEX(&vertex[1], bottom, dbottom, node->dist, col);
            vertex += 2;
            numVertices += 2;
        }
        if (numVertices > 0) {
            FLUSHSTROKE();
        }
        fn_80476CF8(path->next, brush);
    }
    return path;
}

Rt2dPath *fn_804771C0(Rt2dPath *path, Rt2dBrush *brush) {
    return fn_80476CF8(path, brush);
}
