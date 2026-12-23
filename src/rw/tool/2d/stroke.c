/* RenderWare 2D toolkit: stroking paths. */
#include "rw/rt2d.h"

/* Sets a stroke vertex's colour and texture coordinates from a brush edge.
 *
 * Matching workaround: the uniform colour is read into byte locals before it is stored. Storing
 * each component straight from the brush makes DefaultPathStroke2d differ in 22 words. Revisit when
 * the original form of the colour copy is found. */
#define STROKEVERTEX(vertex, edge, dedge, dist, col)                                               \
    do {                                                                                           \
        if (brush->flag & FIELDRGBA) {                                                             \
            RT2DEDGECOLORTO(vertex, brush->edge.col, brush->dedge.col, (dist) * invLength, col);   \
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
        if (RwIm3DTransform(Rt2dGlobals.vertexBuffer, numVertices, ltm,                            \
                            Rt2dGlobals.field_0x31C | (brush->texture != NULL)) != NULL) {         \
            RwIm3DRenderIndexedPrimitive(rwPRIMTYPETRISTRIP, Rt2dGlobals.indices, numVertices);    \
            RwIm3DEnd();                                                                           \
        }                                                                                          \
    } while (0)

/* Strokes each subpath with the brush as a triangle strip along it, the brush's half width out
 * from the path's inset on each side, coloured and textured along the path length */
static Rt2dPath *DefaultPathStroke2d(Rt2dPath *path, Rt2dBrush *brush) {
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

        ltm = _rt2dCTMGet();
        halfwidth = brush->halfwidth;
        layerDepth = Rt2dGlobals.layerDepth;
        inset = path->field_0x10;
        flat = path;

        if (!path->flat) {
            flat = _rt2dScratchPath();
            _rt2dSubPathFlatten(flat, path);
        }
        if (flat->numPoints == rt2dPATHLOCKED) {
            node = _rwSListGetArray(flat->points);
        } else {
            node = flat->points;
        }
        numPoints = flat->numPoints;
        if (numPoints == rt2dPATHLOCKED) {
            numPoints = _rwSListGetNumEntries(flat->points);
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
        vertex = Rt2dGlobals.vertexBuffer;
        numVertices = 0;
        invLength = 1.0f / node[numPoints - 1].dist;
        for (i = 0; i < numPoints; i++, node++) {
            /* each point adds two vertices, one on each side of the stroke */
            if (numVertices >= rt2dVERTEXBUFFERSIZE - 2) {
                FLUSHSTROKE();
                vertex = Rt2dGlobals.vertexBuffer;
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
        DefaultPathStroke2d(path->next, brush);
    }
    return path;
}

Rt2dPath *Rt2dPathStroke(Rt2dPath *path, Rt2dBrush *brush) {
    return DefaultPathStroke2d(path, brush);
}
