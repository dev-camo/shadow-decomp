/* RenderWare palette quantization: colors are added to a tree of cells by the high bits of their
 * components, keeping weighted sums of the rest; the cells are then split into boxes of least
 * squared error, one per palette color, and images are matched to the palette through the tree. */
#include "rw/rwcore.h"

/* The weights of red and blue in color distances. The blue weight is written with eight digits:
 * the compiler rounds the seven-digit 0.1942078f to a float two units lower than the original. */
#define PALQUANTREDWEIGHT 0.5093697f
#define PALQUANTBLUEWEIGHT 0.19420783f

/* The number of bits of a color component */
#define PALQUANTCOMPONENTBITS 8

/* The number of bit levels of the tree */
static RwUInt32 QuantDepth = 6;

/* Each component value's bits, spread out to every fourth bit so that four components interleave
 * into a tree index */
static RwUInt32 splice[256];

/* The tree index of a color: its components' high bits interleaved, red highest (inferred
 * helper) */
static inline RwUInt32 PalQuantIndex(RwRGBA *color, RwInt32 shift) {
    return (splice[color->red >> shift] << 3) | (splice[color->green >> shift] << 2) |
           (splice[color->blue >> shift] << 1) | splice[color->alpha >> shift];
}

/* Turns weighted red and blue back into plain components */
static void FromMatchSpace(RwRGBAReal *color) {
    color->red /= PALQUANTREDWEIGHT;
    color->blue /= PALQUANTBLUEWEIGHT;
}

static void InitLeaf(_rwPalQuantLeafNode *leaf) {
    leaf->palIndex = 0;
    leaf->weight = 0.0f;
    leaf->ac.red = 0.0f;
    leaf->ac.green = 0.0f;
    leaf->ac.blue = 0.0f;
    leaf->ac.alpha = 0.0f;
    leaf->var = 0.0f;
}

/* Turns a leaf's sums of the colors' low bits into sums of whole colors: the error loses its mean
 * term, and the cell's corner color is added for every weighted color */
static void LeafCalcStats(_rwPalQuantLeafNode *leaf, RwRGBA *corner) {
    RwRGBAReal color;

    leaf->var -= (leaf->ac.red * leaf->ac.red + leaf->ac.green * leaf->ac.green +
                  leaf->ac.blue * leaf->ac.blue + leaf->ac.alpha * leaf->ac.alpha) /
                 leaf->weight;
    if (leaf->var < 0.0f) {
        leaf->var = 0.0f;
    }
    color.red = (1.0f / 255.0f) * (RwReal)corner->red;
    color.green = (1.0f / 255.0f) * (RwReal)corner->green;
    color.blue = (1.0f / 255.0f) * (RwReal)corner->blue;
    color.alpha = (1.0f / 255.0f) * (RwReal)corner->alpha;
    color.red *= PALQUANTREDWEIGHT;
    color.blue *= PALQUANTBLUEWEIGHT;
    RwRGBARealScale(&color, &color, leaf->weight);
    leaf->ac.red += color.red;
    leaf->ac.green += color.green;
    leaf->ac.blue += color.blue;
    leaf->ac.alpha += color.alpha;
}

/* Merges two leaves' statistics; the error gains the cost of merging their means */
static void StatsAdd(_rwPalQuantLeafNode *result, _rwPalQuantLeafNode *leaf1,
                     _rwPalQuantLeafNode *leaf2) {
    result->var = leaf1->var + leaf2->var;
    if (leaf1->weight > 0.0f && leaf2->weight > 0.0f) {
        RwReal recip1 = 1.0f / leaf1->weight;
        RwReal recip2 = 1.0f / leaf2->weight;
        RwRGBAReal mean1;
        RwRGBAReal mean2;

        RwRGBARealScale(&mean1, &leaf1->ac, recip1);
        RwRGBARealScale(&mean2, &leaf2->ac, recip2);
        mean1.red -= mean2.red;
        mean1.green -= mean2.green;
        mean1.blue -= mean2.blue;
        mean1.alpha -= mean2.alpha;
        result->var += (mean1.red * mean1.red + mean1.green * mean1.green +
                        mean1.blue * mean1.blue + mean1.alpha * mean1.alpha) /
                       (recip1 + recip2);
    }
    RwRGBARealAdd(&result->ac, &leaf1->ac, &leaf2->ac);
    result->weight = leaf1->weight + leaf2->weight;
}

/* A leaf's mean color, as bytes */
static void RepresentativeColor(RwRGBA *color, _rwPalQuantLeafNode *leaf) {
    RwRGBAReal mean;
    RwInt32 rgba[4];

    RwRGBARealScale(&mean, &leaf->ac, 1.0f / leaf->weight);
    FromMatchSpace(&mean);

    rgba[0] = (RwInt32)(255.99f * mean.red);
    rgba[1] = (RwInt32)(255.99f * mean.green);
    rgba[2] = (RwInt32)(255.99f * mean.blue);
    rgba[3] = (RwInt32)(255.99f * mean.alpha);
    color->red = 255;
    if (rgba[0] < 255) {
        color->red = rgba[0];
    }
    color->green = 255;
    if (rgba[1] < 255) {
        color->green = rgba[1];
    }
    color->blue = 255;
    if (rgba[2] < 255) {
        color->blue = rgba[2];
    }
    color->alpha = 255;
    if (rgba[3] < 255) {
        color->alpha = rgba[3];
    }
}

static void InitBranch(_rwPalQuantBranchNode *Branch) {
    RwInt32 i;

    for (i = 0; i < 16; i++) {
        Branch->dir[i] = NULL;
    }
}

/* The leaf of a tree index, creating the nodes on the way */
static _rwPalQuantOctNode *AllocateToLeaf(RwPalQuant *palQuant, _rwPalQuantOctNode *node,
                                          RwUInt32 index, RwInt32 level) {
    if (level == 0) {
        return node;
    }
    if (node->Branch.dir[index & 0xF] == NULL) {
        _rwPalQuantOctNode *child = (_rwPalQuantOctNode *)RwFreeListAlloc(
            palQuant->cubefreelist, rwMEMHINTDUR_EVENT | rwID_DRIVERMODULE);

        node->Branch.dir[index & 0xF] = child;
        InitBranch(&child->Branch);
        if (level == 1) {
            InitLeaf(&child->Leaf);
        }
    }
    return AllocateToLeaf(palQuant, node->Branch.dir[index & 0xF], index >> 4, level - 1);
}

/* Adds a weighted color's low bits to its leaf (inferred helper) */
static inline void PalQuantAddColor(_rwPalQuantLeafNode *leaf, RwRGBA *color, RwReal weight) {
    RwUInt8 mask;
    RwRGBAReal low;

    mask = (RwUInt8)((1 << (PALQUANTCOMPONENTBITS - QuantDepth)) - 1);
    low.red = (1.0f / 255.0f) * (RwReal)(RwUInt8)(color->red & mask);
    low.green = (1.0f / 255.0f) * (RwReal)(RwUInt8)(color->green & mask);
    low.blue = (1.0f / 255.0f) * (RwReal)(RwUInt8)(color->blue & mask);
    low.alpha = (1.0f / 255.0f) * (RwReal)(RwUInt8)(color->alpha & mask);
    low.red *= PALQUANTREDWEIGHT;
    low.blue *= PALQUANTBLUEWEIGHT;
    leaf->weight += weight;
    leaf->var += weight * (low.red * low.red + low.green * low.green + low.blue * low.blue +
                           low.alpha * low.alpha);
    RwRGBARealScale(&low, &low, weight);
    RwRGBARealAdd(&leaf->ac, &leaf->ac, &low);
}

/* Adds an image's colors to the quantizer, each with the weight */
void RwPalQuantAddImage(RwPalQuant *palQuant, RwImage *image, RwReal weight) {
    RwInt32 columns;
    RwInt32 rows;
    RwInt32 stride;
    RwUInt8 *row;
    RwRGBA *palette;
    RwUInt8 *pixel;
    RwRGBA *color;
    RwRGBA *rgba;
    _rwPalQuantOctNode *leaf;
    RwInt32 level;

    stride = image->stride;
    row = image->cpPixels;
    palette = image->palette;
    rows = image->height;
    switch (image->depth) {
    case 4:
    case 8:
        while (rows-- != 0) {
            columns = image->width;
            pixel = row;
            while (columns-- != 0) {
                color = &palette[*pixel];
                level = QuantDepth;
                leaf = AllocateToLeaf(palQuant, palQuant->root,
                                      PalQuantIndex(color, PALQUANTCOMPONENTBITS - level), level);
                PalQuantAddColor(&leaf->Leaf, color, weight);
                pixel++;
            }
            row += stride;
        }
        break;
    case 32:
        while (rows-- != 0) {
            columns = image->width;
            rgba = (RwRGBA *)row;
            while (columns-- != 0) {
                level = QuantDepth;
                leaf = AllocateToLeaf(palQuant, palQuant->root,
                                      PalQuantIndex(rgba, PALQUANTCOMPONENTBITS - level), level);
                PalQuantAddColor(&leaf->Leaf, rgba, weight);
                rgba++;
            }
            row += stride;
        }
        break;
    }
}

/* Gives the leaves of a cell (corner, 1 << level wide) that are in a box a palette index */
static void assignindex(_rwPalQuantOctNode *node, RwInt32 *corner, RwInt32 level,
                        _rwPalQuantRGBABox *box, RwInt32 index) {
    _rwPalQuantRGBABox cell;
    RwInt32 i;
    RwInt32 d0;
    RwInt32 d1;
    RwInt32 d2;
    RwInt32 d3;

    if (node == NULL) {
        return;
    }
    cell.col0[0] = corner[0];
    cell.col0[1] = corner[1];
    cell.col0[2] = corner[2];
    cell.col0[3] = corner[3];
    cell.col1[0] = corner[0] + (1 << level);
    cell.col1[1] = corner[1] + (1 << level);
    cell.col1[2] = corner[2] + (1 << level);
    cell.col1[3] = corner[3] + (1 << level);

    /* Nothing to do unless the cell overlaps the box */
    d0 = cell.col1[0] - box->col0[0];
    d1 = cell.col1[1] - box->col0[1];
    d2 = cell.col1[2] - box->col0[2];
    d3 = cell.col1[3] - box->col0[3];
    if (d0 <= 0 || d1 <= 0 || d2 <= 0 || d3 <= 0) {
        return;
    }
    d0 = cell.col0[0] - box->col1[0];
    d1 = cell.col0[1] - box->col1[1];
    d2 = cell.col0[2] - box->col1[2];
    d3 = cell.col0[3] - box->col1[3];
    if (d0 >= 0 || d1 >= 0 || d2 >= 0 || d3 >= 0) {
        return;
    }

    if (level == 0) {
        node->Leaf.palIndex = index;
    } else {
        level--;
        for (i = 0; i < 16; i++) {
            RwInt32 subCorner[4];

            subCorner[0] = corner[0] + (((i >> 3) & 1) << level);
            subCorner[1] = corner[1] + (((i >> 2) & 1) << level);
            subCorner[2] = corner[2] + (((i >> 1) & 1) << level);
            subCorner[3] = corner[3] + ((i & 1) << level);
            assignindex(node->Branch.dir[i], subCorner, level, box, index);
        }
    }
}

/* Adds the statistics of the leaves of a cell (corner, 1 << level wide) that are in a box */
static void addvolume(_rwPalQuantOctNode *node, RwInt32 *corner, RwInt32 level,
                      _rwPalQuantRGBABox *box, _rwPalQuantLeafNode *result) {
    _rwPalQuantRGBABox cell;
    RwInt32 i;
    RwInt32 d0;
    RwInt32 d1;
    RwInt32 d2;
    RwInt32 d3;

    if (node == NULL) {
        return;
    }
    cell.col0[0] = corner[0];
    cell.col0[1] = corner[1];
    cell.col0[2] = corner[2];
    cell.col0[3] = corner[3];
    cell.col1[0] = corner[0] + (1 << level);
    cell.col1[1] = corner[1] + (1 << level);
    cell.col1[2] = corner[2] + (1 << level);
    cell.col1[3] = corner[3] + (1 << level);

    /* Nothing to add unless the cell overlaps the box */
    d0 = cell.col1[0] - box->col0[0];
    d1 = cell.col1[1] - box->col0[1];
    d2 = cell.col1[2] - box->col0[2];
    d3 = cell.col1[3] - box->col0[3];
    if (d0 <= 0 || d1 <= 0 || d2 <= 0 || d3 <= 0) {
        return;
    }
    d0 = cell.col0[0] - box->col1[0];
    d1 = cell.col0[1] - box->col1[1];
    d2 = cell.col0[2] - box->col1[2];
    d3 = cell.col0[3] - box->col1[3];
    if (d0 >= 0 || d1 >= 0 || d2 >= 0 || d3 >= 0) {
        return;
    }

    d0 = cell.col0[0] - box->col0[0];
    d1 = cell.col0[1] - box->col0[1];
    d2 = cell.col0[2] - box->col0[2];
    d3 = cell.col0[3] - box->col0[3];
    if (d0 >= 0 && d1 >= 0 && d2 >= 0 && d3 >= 0) {
        d0 = box->col1[0] - cell.col1[0];
        d1 = box->col1[1] - cell.col1[1];
        d2 = box->col1[2] - cell.col1[2];
        d3 = box->col1[3] - cell.col1[3];
        if (d0 >= 0 && d1 >= 0 && d2 >= 0 && d3 >= 0) {
            /* The cell is inside the box */
            StatsAdd(result, result, &node->Leaf);
            return;
        }
    }

    if (level > 0) {
        level--;
        for (i = 0; i < 16; i++) {
            RwInt32 subCorner[4];

            subCorner[0] = corner[0] + (((i >> 3) & 1) << level);
            subCorner[1] = corner[1] + (((i >> 2) & 1) << level);
            subCorner[2] = corner[2] + (((i >> 1) & 1) << level);
            subCorner[3] = corner[3] + ((i & 1) << level);
            addvolume(node->Branch.dir[i], subCorner, level, box, result);
        }
    }
}

/* The statistics of a set (whole) without a subset (part) (inferred helper) */
static inline void PalQuantSubtract(_rwPalQuantLeafNode *result, _rwPalQuantLeafNode *whole,
                                    _rwPalQuantLeafNode *part) {
    result->weight = whole->weight - part->weight;
    result->ac.red = whole->ac.red - part->ac.red;
    result->ac.green = whole->ac.green - part->ac.green;
    result->ac.blue = whole->ac.blue - part->ac.blue;
    result->ac.alpha = whole->ac.alpha - part->ac.alpha;
    result->var = whole->var - part->var;
    if (result->weight > 0.0f && part->weight > 0.0f) {
        RwReal recip1 = 1.0f / part->weight;
        RwReal recip2 = 1.0f / result->weight;
        RwRGBAReal mean1;
        RwRGBAReal mean2;

        RwRGBARealScale(&mean1, &part->ac, recip1);
        RwRGBARealScale(&mean2, &result->ac, recip2);
        mean1.red -= mean2.red;
        mean1.green -= mean2.green;
        mean1.blue -= mean2.blue;
        mean1.alpha -= mean2.alpha;
        result->var -= (mean1.red * mean1.red + mean1.green * mean1.green +
                        mean1.blue * mean1.blue + mean1.alpha * mean1.alpha) /
                       (recip1 + recip2);
    }
}

/* Searches one axis of a box for the cut that leaves the least error in its two halves; returns
 * that error, and the cut through cut[axis], when it is less than the box's own */
static RwReal FindBestCut(_rwPalQuantOctNode *root, _rwPalQuantRGBABox *box, RwInt32 axis,
                          RwInt32 *cut, _rwPalQuantLeafNode *whole) {
    _rwPalQuantRGBABox half;
    _rwPalQuantLeafNode inner;
    RwInt32 corner[4];
    RwReal best = whole->var;
    RwInt32 middle;
    RwInt32 lower;
    RwInt32 upper;

    half = *box;
    lower = box->col0[axis];
    upper = box->col1[axis];
    while (upper - lower > 1) {
        _rwPalQuantLeafNode outer;

        middle = lower + ((upper - lower) >> 1);

        /* The statistics of the lower half... */
        half.col1[axis] = middle;
        corner[0] = 0;
        corner[1] = 0;
        corner[2] = 0;
        corner[3] = 0;
        InitLeaf(&inner);
        addvolume(root, corner, QuantDepth, &half, &inner);

        /* ...and of the upper half, the rest of the box */
        PalQuantSubtract(&outer, whole, &inner);

        if (inner.weight == 0.0f) {
            lower = middle;
        } else if (outer.weight == 0.0f) {
            upper = middle;
        } else {
            RwReal error = inner.var + outer.var;

            if (error < best) {
                best = error;
                cut[axis] = half.col1[axis];
            }
            if (inner.var < outer.var) {
                lower = middle;
            } else {
                upper = middle;
            }
        }
    }
    return best;
}

/* Cuts a box along the axis that leaves the least error, into it and a new box, when that error is
 * less than the box's own */
static RwBool nCut(_rwPalQuantOctNode *root, _rwPalQuantLeafNode *whole, _rwPalQuantRGBABox *box,
                   _rwPalQuantRGBABox *newBox) {
    RwReal errors[4];
    RwInt32 cut[4];
    RwInt32 axis;
    RwInt32 i;

    errors[0] = FindBestCut(root, box, 0, cut, whole);
    errors[1] = FindBestCut(root, box, 1, cut, whole);
    errors[2] = FindBestCut(root, box, 2, cut, whole);
    errors[3] = FindBestCut(root, box, 3, cut, whole);

    axis = 0;
    for (i = 0; i < 4; i++) {
        if (errors[i] < errors[axis]) {
            axis = i;
        }
    }

    if (errors[axis] < whole->var) {
        RwUInt8 cutValue;

        *newBox = *box;
        cutValue = cut[axis];
        newBox->col0[axis] = cutValue;
        box->col1[axis] = cutValue;
        return TRUE;
    }
    return FALSE;
}

/* Turns the statistics of a cell (corner color, level) and its descendants into sums of whole
 * colors, merging them into each node; returns the node's statistics, NULL without a node */
static _rwPalQuantLeafNode *CalcNodeWeights(_rwPalQuantOctNode *node, RwRGBA *corner,
                                            RwInt32 level) {
    _rwPalQuantLeafNode *leaf;
    RwInt32 i;

    leaf = NULL;
    if (node != NULL) {
        leaf = &node->Leaf;
        if (level > 0) {
            InitLeaf(leaf);
            for (i = 0; i < 16; i++) {
                RwRGBA subCorner;
                _rwPalQuantLeafNode *child;
                RwUInt32 shift = level - 1 + (PALQUANTCOMPONENTBITS - QuantDepth);

                subCorner.red = corner->red + (((i >> 3) & 1) << shift);
                subCorner.green = corner->green + (((i >> 2) & 1) << shift);
                subCorner.blue = corner->blue + (((i >> 1) & 1) << shift);
                subCorner.alpha = corner->alpha + ((i & 1) << shift);
                child = CalcNodeWeights(node->Branch.dir[i], &subCorner, level - 1);
                if (child != NULL) {
                    StatsAdd(leaf, leaf, child);
                }
            }
        } else {
            LeafCalcStats(leaf, corner);
        }
    }
    return leaf;
}

static RwInt32 CountLeafs(_rwPalQuantOctNode *node, RwInt32 level) {
    RwInt32 i;
    RwInt32 count = 0;

    if (node != NULL) {
        if (level > 0) {
            for (i = 0; i < 16; i++) {
                count += CountLeafs(node->Branch.dir[i], level - 1);
            }
        } else {
            count = 1;
        }
    }
    return count;
}

/* Gives each leaf the next palette index and its mean color; returns the next index */
static RwInt32 ExtractNodes(_rwPalQuantOctNode *node, RwRGBA *palette, RwInt32 index,
                            RwInt32 level) {
    RwInt32 i;

    if (node != NULL) {
        if (level > 0) {
            for (i = 0; i < 16; i++) {
                index = ExtractNodes(node->Branch.dir[i], palette, index, level - 1);
            }
        } else {
            RepresentativeColor(&palette[index], &node->Leaf);
            node->Leaf.palIndex = index;
            index++;
        }
    }
    return index;
}

static RwUInt8 GetIndex(_rwPalQuantOctNode *node, RwUInt32 index, RwInt32 level) {
    if (level == 0) {
        return node->Leaf.palIndex;
    }
    return GetIndex(node->Branch.dir[index & 0xF], index >> 4, level - 1);
}

/* The statistics of the colors in a box (inferred helper) */
static inline void PalQuantBoxStats(_rwPalQuantOctNode *root, _rwPalQuantRGBABox *box,
                                    _rwPalQuantLeafNode *stats) {
    RwInt32 origin[4];

    origin[0] = 0;
    origin[1] = 0;
    origin[2] = 0;
    origin[3] = 0;
    InitLeaf(stats);
    addvolume(root, origin, QuantDepth, box, stats);
}

/* Gives the leaves in a box a palette index (inferred helper) */
static inline void PalQuantSetBoxIndex(_rwPalQuantOctNode *root, _rwPalQuantRGBABox *box,
                                       RwInt32 index) {
    RwInt32 origin[4];

    origin[0] = 0;
    origin[1] = 0;
    origin[2] = 0;
    origin[3] = 0;
    assignindex(root, origin, QuantDepth, box, index);
}

/* Makes a palette of at most maxColors colors from the colors added; returns how many it has */
RwInt32 RwPalQuantResolvePalette(RwRGBA *palette, RwInt32 maxColors, RwPalQuant *palQuant) {
    RwRGBA corner = {0, 0, 0, 0};
    RwInt32 numColors;
    RwInt32 numLeaves;
    RwInt32 i;

    CalcNodeWeights(palQuant->root, &corner, QuantDepth);
    for (i = 0; i < maxColors; i++) {
        palette[i].red = 0;
        palette[i].green = 0;
        palette[i].blue = 0;
        palette[i].alpha = 0;
    }

    numColors = maxColors;
    numLeaves = CountLeafs(palQuant->root, QuantDepth);
    if (numLeaves <= numColors) {
        /* Every leaf has its own color */
        numColors = numLeaves;
        ExtractNodes(palQuant->root, palette, 0, QuantDepth);
    } else {
        /* One box holds every color... */
        palQuant->Mcube[0].col0[0] = 0;
        palQuant->Mcube[0].col0[1] = 0;
        palQuant->Mcube[0].col0[2] = 0;
        palQuant->Mcube[0].col0[3] = 0;
        palQuant->Mcube[0].col1[0] = 1 << QuantDepth;
        palQuant->Mcube[0].col1[1] = 1 << QuantDepth;
        palQuant->Mcube[0].col1[2] = 1 << QuantDepth;
        palQuant->Mcube[0].col1[3] = 1 << QuantDepth;
        PalQuantBoxStats(palQuant->root, &palQuant->Mcube[0], &palQuant->Mvol[0]);
        palQuant->Mvv[0] = palQuant->Mvol[0].var;

        /* ...and the box of most error is cut, the new box becoming box i, until there are
         * enough, or no box can be cut */
        for (i = 1; i < numColors; i++) {
            RwReal maxError = 0.0f;
            RwInt32 next = -1;
            RwInt32 k;

            for (k = 0; k < i; k++) {
                if (palQuant->Mvv[k] > maxError) {
                    maxError = palQuant->Mvv[k];
                    next = k;
                }
            }
            if (next == -1) {
                break;
            }

            if (nCut(palQuant->root, &palQuant->Mvol[next], &palQuant->Mcube[next],
                     &palQuant->Mcube[i])) {
                PalQuantBoxStats(palQuant->root, &palQuant->Mcube[next], &palQuant->Mvol[next]);
                PalQuantBoxStats(palQuant->root, &palQuant->Mcube[i], &palQuant->Mvol[i]);
                palQuant->Mvv[next] = palQuant->Mvol[next].var;
                palQuant->Mvv[i] = palQuant->Mvol[i].var;
            } else {
                /* The box cannot be cut usefully */
                palQuant->Mvv[next] = 0.0f;
                i--;
            }
        }

        /* Each box's leaves take its index, and the palette its mean color */
        for (i = 0; i < numColors; i++) {
            PalQuantSetBoxIndex(palQuant->root, &palQuant->Mcube[i], i);
            RepresentativeColor(&palette[i], &palQuant->Mvol[i]);
        }
    }
    return numColors;
}

/* Writes an image's pixels as the palette indices of their colors: two to a byte (the first in the
 * low nibble) for packed 4-bit pixels */
void RwPalQuantMatchImage(RwUInt8 *pixels, RwInt32 stride, RwInt32 depth, RwBool packed,
                          RwPalQuant *palQuant, RwImage *image) {
    RwUInt32 width;
    RwUInt32 x;
    RwUInt32 rows;
    RwInt32 sourceStride;
    RwUInt8 *sourceRow;
    RwUInt8 *destination;
    RwUInt8 index;

    sourceStride = image->stride;
    sourceRow = image->cpPixels;
    if (depth == 4 && packed == TRUE) {
        switch (image->depth) {
        case 4:
        case 8: {
            RwRGBA *palette = image->palette;

            rows = image->height;
            while (rows-- != 0) {
                RwUInt8 *source = sourceRow;

                destination = pixels;
                width = image->width;
                for (x = 0; x < width; x++) {
                    RwRGBA *color = &palette[*source++];

                    index = GetIndex(palQuant->root,
                                     PalQuantIndex(color, PALQUANTCOMPONENTBITS - QuantDepth),
                                     QuantDepth);
                    if (x & 1) {
                        *destination &= 0x0F;
                        *destination |= (index & 0x0F) << 4;
                        destination++;
                    } else {
                        *destination &= 0xF0;
                        *destination |= index & 0x0F;
                    }
                }
                sourceRow += sourceStride;
                pixels += stride;
            }
            break;
        }
        case 32: {
            rows = image->height;
            while (rows-- != 0) {
                RwRGBA *source = (RwRGBA *)sourceRow;

                destination = pixels;
                width = image->width;
                for (x = 0; x < width; x++) {
                    RwRGBA *color = source++;

                    index = GetIndex(palQuant->root,
                                     PalQuantIndex(color, PALQUANTCOMPONENTBITS - QuantDepth),
                                     QuantDepth);
                    if (x & 1) {
                        *destination &= 0x0F;
                        *destination |= (index & 0x0F) << 4;
                        destination++;
                    } else {
                        *destination &= 0xF0;
                        *destination |= index & 0x0F;
                    }
                }
                sourceRow += sourceStride;
                pixels += stride;
            }
            break;
        }
        }
    } else {
        switch (image->depth) {
        case 4:
        case 8: {
            RwRGBA *palette = image->palette;

            rows = image->height;
            while (rows-- != 0) {
                RwUInt8 *source = sourceRow;

                destination = pixels;
                width = image->width;
                while (width-- != 0) {
                    RwRGBA *color = &palette[*source++];

                    index = GetIndex(palQuant->root,
                                     PalQuantIndex(color, PALQUANTCOMPONENTBITS - QuantDepth),
                                     QuantDepth);
                    *destination++ = index;
                }
                sourceRow += sourceStride;
                pixels += stride;
            }
            break;
        }
        case 32: {
            rows = image->height;
            while (rows-- != 0) {
                RwRGBA *source = (RwRGBA *)sourceRow;

                destination = pixels;
                width = image->width;
                while (width-- != 0) {
                    RwRGBA *color = source++;

                    index = GetIndex(palQuant->root,
                                     PalQuantIndex(color, PALQUANTCOMPONENTBITS - QuantDepth),
                                     QuantDepth);
                    *destination++ = index;
                }
                sourceRow += sourceStride;
                pixels += stride;
            }
            break;
        }
        }
    }
}

/* Initializes a quantizer: the bit spreading table, the free list of tree nodes and the root */
RwBool RwPalQuantInit(RwPalQuant *palQuant) {
    RwUInt32 value;
    RwUInt32 bit;
    RwUInt32 numValues;

    numValues = 1 << QuantDepth;
    for (value = 0; value < numValues; value++) {
        RwUInt32 bits = 0;

        for (bit = 0; bit < QuantDepth; bit++) {
            bits |= (value & (1 << bit)) ? (1 << ((QuantDepth - 1 - bit) * 4)) : 0;
        }
        splice[value] = bits;
    }

    palQuant->cubefreelist = RwFreeListCreate(sizeof(_rwPalQuantOctNode), 1024, 4,
                                              rwMEMHINTDUR_EVENT | rwID_DRIVERMODULE);
    palQuant->root = (_rwPalQuantOctNode *)RwFreeListAlloc(palQuant->cubefreelist,
                                                           rwMEMHINTDUR_EVENT | rwID_DRIVERMODULE);
    InitBranch(&palQuant->root->Branch);
    return TRUE;
}

/* Frees a node and its descendants */
static void DeleteOctTree(RwPalQuant *palQuant, _rwPalQuantOctNode *node, RwInt32 level) {
    if (node != NULL) {
        if (level > 0) {
            RwInt32 i;

            for (i = 0; i < 16; i++) {
                DeleteOctTree(palQuant, node->Branch.dir[i], level - 1);
            }
        }
        RwFreeListFree(palQuant->cubefreelist, node);
    }
}

void RwPalQuantTerm(RwPalQuant *palQuant) {
    DeleteOctTree(palQuant, palQuant->root, QuantDepth);
    palQuant->root = NULL;
    RwFreeListDestroy(palQuant->cubefreelist);
}
