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

/* The tree index of a color: its components' high bits interleaved, red highest */
static inline RwUInt32 GetOctAdr(RwRGBA *c) {
    RwInt32 ColShift = PALQUANTCOMPONENTBITS - QuantDepth;

    return (splice[c->red >> ColShift] << 3) | (splice[c->green >> ColShift] << 2) |
           (splice[c->blue >> ColShift] << 1) | splice[c->alpha >> ColShift];
}

/* Turns weighted red and blue back into plain components */
static void FromMatchSpace(RwRGBAReal *ms) {
    ms->red /= PALQUANTREDWEIGHT;
    ms->blue /= PALQUANTBLUEWEIGHT;
}

static void InitLeaf(_rwPalQuantLeafNode *Leaf) {
    Leaf->palIndex = 0;
    Leaf->weight = 0.0f;
    Leaf->ac.red = 0.0f;
    Leaf->ac.green = 0.0f;
    Leaf->ac.blue = 0.0f;
    Leaf->ac.alpha = 0.0f;
    Leaf->var = 0.0f;
}

/* Turns a leaf's sums of the colors' low bits into sums of whole colors: the error loses its mean
 * term, and the cell's corner color is added for every weighted color */
static void LeafCalcStats(_rwPalQuantLeafNode *leaf, RwRGBA *origin) {
    RwRGBAReal rColor;

    leaf->var -= (leaf->ac.red * leaf->ac.red + leaf->ac.green * leaf->ac.green +
                  leaf->ac.blue * leaf->ac.blue + leaf->ac.alpha * leaf->ac.alpha) /
                 leaf->weight;
    if (leaf->var < 0.0f) {
        leaf->var = 0.0f;
    }
    rColor.red = (1.0f / 255.0f) * (RwReal)origin->red;
    rColor.green = (1.0f / 255.0f) * (RwReal)origin->green;
    rColor.blue = (1.0f / 255.0f) * (RwReal)origin->blue;
    rColor.alpha = (1.0f / 255.0f) * (RwReal)origin->alpha;
    rColor.red *= PALQUANTREDWEIGHT;
    rColor.blue *= PALQUANTBLUEWEIGHT;
    RwRGBARealScale(&rColor, &rColor, leaf->weight);
    leaf->ac.red += rColor.red;
    leaf->ac.green += rColor.green;
    leaf->ac.blue += rColor.blue;
    leaf->ac.alpha += rColor.alpha;
}

/* Merges two leaves' statistics; the error gains the cost of merging their means */
static void StatsAdd(_rwPalQuantLeafNode *combined, _rwPalQuantLeafNode *set1,
                     _rwPalQuantLeafNode *set2) {
    combined->var = set1->var + set2->var;
    if (set1->weight > 0.0f && set2->weight > 0.0f) {
        RwReal recipWeight1 = 1.0f / set1->weight;
        RwReal recipWeight2 = 1.0f / set2->weight;
        RwRGBAReal c1;
        RwRGBAReal c2;

        RwRGBARealScale(&c1, &set1->ac, recipWeight1);
        RwRGBARealScale(&c2, &set2->ac, recipWeight2);
        c1.red -= c2.red;
        c1.green -= c2.green;
        c1.blue -= c2.blue;
        c1.alpha -= c2.alpha;
        combined->var +=
            (c1.red * c1.red + c1.green * c1.green + c1.blue * c1.blue + c1.alpha * c1.alpha) /
            (recipWeight1 + recipWeight2);
    }
    RwRGBARealAdd(&combined->ac, &set1->ac, &set2->ac);
    combined->weight = set1->weight + set2->weight;
}

/* A leaf's mean color, as bytes */
static void RepresentativeColor(RwRGBA *rgb, _rwPalQuantLeafNode *node) {
    RwRGBAReal rColor;
    RwInt32 rgba[4];

    RwRGBARealScale(&rColor, &node->ac, 1.0f / node->weight);
    FromMatchSpace(&rColor);

    rgba[0] = (RwInt32)(255.99f * rColor.red);
    rgba[1] = (RwInt32)(255.99f * rColor.green);
    rgba[2] = (RwInt32)(255.99f * rColor.blue);
    rgba[3] = (RwInt32)(255.99f * rColor.alpha);
    rgb->red = 255;
    if (rgba[0] < 255) {
        rgb->red = rgba[0];
    }
    rgb->green = 255;
    if (rgba[1] < 255) {
        rgb->green = rgba[1];
    }
    rgb->blue = 255;
    if (rgba[2] < 255) {
        rgb->blue = rgba[2];
    }
    rgb->alpha = 255;
    if (rgba[3] < 255) {
        rgb->alpha = rgba[3];
    }
}

static void InitBranch(_rwPalQuantBranchNode *Branch) {
    RwInt32 i;

    for (i = 0; i < 16; i++) {
        Branch->dir[i] = NULL;
    }
}

/* The leaf of a tree index, creating the nodes on the way */
static _rwPalQuantOctNode *AllocateToLeaf(RwPalQuant *pq, _rwPalQuantOctNode *root, RwUInt32 Octs,
                                          RwInt32 depth) {
    if (depth == 0) {
        return root;
    }
    if (root->Branch.dir[Octs & 0xF] == NULL) {
        _rwPalQuantOctNode *node = (_rwPalQuantOctNode *)RwFreeListAlloc(
            pq->cubefreelist, rwMEMHINTDUR_EVENT | rwID_DRIVERMODULE);

        root->Branch.dir[Octs & 0xF] = node;
        InitBranch(&node->Branch);
        if (depth == 1) {
            InitLeaf(&node->Leaf);
        }
    }
    return AllocateToLeaf(pq, root->Branch.dir[Octs & 0xF], Octs >> 4, depth - 1);
}

/* Adds a weighted color's low bits to its leaf */
static inline void LeafAddPixel(_rwPalQuantLeafNode *leaf, RwRGBA *color, RwReal weight) {
    RwRGBAReal rColor;
    RwRGBA offset;
    RwUInt8 mask;

    mask = (RwUInt8)((1 << (PALQUANTCOMPONENTBITS - QuantDepth)) - 1);
    offset.red = color->red & mask;
    offset.green = color->green & mask;
    offset.blue = color->blue & mask;
    offset.alpha = color->alpha & mask;
    RwRGBARealFromRwRGBA(&rColor, &offset);
    rColor.red *= PALQUANTREDWEIGHT;
    rColor.blue *= PALQUANTBLUEWEIGHT;
    leaf->weight += weight;
    leaf->var += weight * (rColor.red * rColor.red + rColor.green * rColor.green +
                           rColor.blue * rColor.blue + rColor.alpha * rColor.alpha);
    RwRGBARealScale(&rColor, &rColor, weight);
    RwRGBARealAdd(&leaf->ac, &leaf->ac, &rColor);
}

/* Adds an image's colors to the quantizer, each with the weight */
void RwPalQuantAddImage(RwPalQuant *pq, RwImage *img, RwReal weight) {
    RwInt32 width;
    RwInt32 height;
    RwInt32 stride;
    RwUInt8 *pixels;
    RwRGBA *palette;
    RwUInt8 *linePixels;

    stride = img->stride;
    pixels = img->cpPixels;
    palette = img->palette;
    height = img->height;
    switch (img->depth) {
    case 4:
    case 8:
        while (height-- != 0) {
            width = img->width;
            linePixels = pixels;
            while (width-- != 0) {
                RwRGBA *color = &palette[*linePixels];
                RwUInt32 Octs = GetOctAdr(color);
                _rwPalQuantOctNode *leaf = AllocateToLeaf(pq, pq->root, Octs, QuantDepth);

                LeafAddPixel(&leaf->Leaf, color, weight);
                linePixels++;
            }
            pixels += stride;
        }
        break;
    case 32:
        while (height-- != 0) {
            RwRGBA *color = (RwRGBA *)pixels;

            width = img->width;
            while (width-- != 0) {
                RwUInt32 Octs = GetOctAdr(color);
                _rwPalQuantOctNode *leaf = AllocateToLeaf(pq, pq->root, Octs, QuantDepth);

                LeafAddPixel(&leaf->Leaf, color, weight);
                color++;
            }
            pixels += stride;
        }
        break;
    }
}

/* Gives the leaves of a cell (origin, 1 << depth wide) that are in a box a palette index */
static void assignindex(_rwPalQuantOctNode *root, RwInt32 *origin, RwInt32 depth,
                        _rwPalQuantRGBABox *region, RwInt32 palIndex) {
    _rwPalQuantRGBABox testbox;
    RwInt32 i;
    RwInt32 dR;
    RwInt32 dG;
    RwInt32 dB;
    RwInt32 dA;

    if (root == NULL) {
        return;
    }
    testbox.col0[0] = origin[0];
    testbox.col0[1] = origin[1];
    testbox.col0[2] = origin[2];
    testbox.col0[3] = origin[3];
    testbox.col1[0] = origin[0] + (1 << depth);
    testbox.col1[1] = origin[1] + (1 << depth);
    testbox.col1[2] = origin[2] + (1 << depth);
    testbox.col1[3] = origin[3] + (1 << depth);

    /* Nothing to do unless the cell overlaps the box */
    dR = testbox.col1[0] - region->col0[0];
    dG = testbox.col1[1] - region->col0[1];
    dB = testbox.col1[2] - region->col0[2];
    dA = testbox.col1[3] - region->col0[3];
    if (dR <= 0 || dG <= 0 || dB <= 0 || dA <= 0) {
        return;
    }
    dR = testbox.col0[0] - region->col1[0];
    dG = testbox.col0[1] - region->col1[1];
    dB = testbox.col0[2] - region->col1[2];
    dA = testbox.col0[3] - region->col1[3];
    if (dR >= 0 || dG >= 0 || dB >= 0 || dA >= 0) {
        return;
    }

    if (depth == 0) {
        root->Leaf.palIndex = palIndex;
    } else {
        depth--;
        for (i = 0; i < 16; i++) {
            RwInt32 suborigin[4];

            suborigin[0] = origin[0] + (((i >> 3) & 1) << depth);
            suborigin[1] = origin[1] + (((i >> 2) & 1) << depth);
            suborigin[2] = origin[2] + (((i >> 1) & 1) << depth);
            suborigin[3] = origin[3] + ((i & 1) << depth);
            assignindex(root->Branch.dir[i], suborigin, depth, region, palIndex);
        }
    }
}

/* Adds the statistics of the leaves of a cell (origin, 1 << depth wide) that are in a box */
static void addvolume(_rwPalQuantOctNode *root, RwInt32 *origin, RwInt32 depth,
                      _rwPalQuantRGBABox *region, _rwPalQuantLeafNode *volume) {
    _rwPalQuantRGBABox testbox;
    RwInt32 i;
    RwInt32 dR;
    RwInt32 dG;
    RwInt32 dB;
    RwInt32 dA;

    if (root == NULL) {
        return;
    }
    testbox.col0[0] = origin[0];
    testbox.col0[1] = origin[1];
    testbox.col0[2] = origin[2];
    testbox.col0[3] = origin[3];
    testbox.col1[0] = origin[0] + (1 << depth);
    testbox.col1[1] = origin[1] + (1 << depth);
    testbox.col1[2] = origin[2] + (1 << depth);
    testbox.col1[3] = origin[3] + (1 << depth);

    /* Nothing to add unless the cell overlaps the box */
    dR = testbox.col1[0] - region->col0[0];
    dG = testbox.col1[1] - region->col0[1];
    dB = testbox.col1[2] - region->col0[2];
    dA = testbox.col1[3] - region->col0[3];
    if (dR <= 0 || dG <= 0 || dB <= 0 || dA <= 0) {
        return;
    }
    dR = testbox.col0[0] - region->col1[0];
    dG = testbox.col0[1] - region->col1[1];
    dB = testbox.col0[2] - region->col1[2];
    dA = testbox.col0[3] - region->col1[3];
    if (dR >= 0 || dG >= 0 || dB >= 0 || dA >= 0) {
        return;
    }

    dR = testbox.col0[0] - region->col0[0];
    dG = testbox.col0[1] - region->col0[1];
    dB = testbox.col0[2] - region->col0[2];
    dA = testbox.col0[3] - region->col0[3];
    if (dR >= 0 && dG >= 0 && dB >= 0 && dA >= 0) {
        dR = region->col1[0] - testbox.col1[0];
        dG = region->col1[1] - testbox.col1[1];
        dB = region->col1[2] - testbox.col1[2];
        dA = region->col1[3] - testbox.col1[3];
        if (dR >= 0 && dG >= 0 && dB >= 0 && dA >= 0) {
            /* The cell is inside the box */
            StatsAdd(volume, volume, &root->Leaf);
            return;
        }
    }

    if (depth > 0) {
        depth--;
        for (i = 0; i < 16; i++) {
            RwInt32 suborigin[4];

            suborigin[0] = origin[0] + (((i >> 3) & 1) << depth);
            suborigin[1] = origin[1] + (((i >> 2) & 1) << depth);
            suborigin[2] = origin[2] + (((i >> 1) & 1) << depth);
            suborigin[3] = origin[3] + ((i & 1) << depth);
            addvolume(root->Branch.dir[i], suborigin, depth, region, volume);
        }
    }
}

/* The statistics of a set (whole) without a subset (part) */
static inline void StatsSub(_rwPalQuantLeafNode *remainder, _rwPalQuantLeafNode *whole,
                            _rwPalQuantLeafNode *subset) {
    remainder->weight = whole->weight - subset->weight;
    remainder->ac.red = whole->ac.red - subset->ac.red;
    remainder->ac.green = whole->ac.green - subset->ac.green;
    remainder->ac.blue = whole->ac.blue - subset->ac.blue;
    remainder->ac.alpha = whole->ac.alpha - subset->ac.alpha;
    remainder->var = whole->var - subset->var;
    if (remainder->weight > 0.0f && subset->weight > 0.0f) {
        RwReal recipWeight1 = 1.0f / subset->weight;
        RwReal recipWeight2 = 1.0f / remainder->weight;
        RwRGBAReal c1;
        RwRGBAReal c2;

        RwRGBARealScale(&c1, &subset->ac, recipWeight1);
        RwRGBARealScale(&c2, &remainder->ac, recipWeight2);
        c1.red -= c2.red;
        c1.green -= c2.green;
        c1.blue -= c2.blue;
        c1.alpha -= c2.alpha;
        remainder->var -=
            (c1.red * c1.red + c1.green * c1.green + c1.blue * c1.blue + c1.alpha * c1.alpha) /
            (recipWeight1 + recipWeight2);
    }
}

/* Searches one axis of a box for the cut that leaves the least error in its two halves; returns
 * that error, and the cut through cuts[chn], when it is less than the box's own */
static RwReal FindBestCut(_rwPalQuantOctNode *root, _rwPalQuantRGBABox *cube, RwInt32 chn,
                          RwInt32 *cuts, _rwPalQuantLeafNode *whole) {
    _rwPalQuantRGBABox leftcube;
    _rwPalQuantLeafNode left;
    RwInt32 corner[4];
    RwReal minsum = whole->var;
    RwInt32 i;
    RwInt32 min;
    RwInt32 max;

    leftcube = *cube;
    min = cube->col0[chn];
    max = cube->col1[chn];
    while (max - min > 1) {
        _rwPalQuantLeafNode right;

        i = min + ((max - min) >> 1);

        /* The statistics of the lower half... */
        leftcube.col1[chn] = i;
        corner[0] = 0;
        corner[1] = 0;
        corner[2] = 0;
        corner[3] = 0;
        InitLeaf(&left);
        addvolume(root, corner, QuantDepth, &leftcube, &left);

        /* ...and of the upper half, the rest of the box */
        StatsSub(&right, whole, &left);

        if (left.weight == 0.0f) {
            min = i;
        } else if (right.weight == 0.0f) {
            max = i;
        } else {
            RwReal sumvar = left.var + right.var;

            if (sumvar < minsum) {
                minsum = sumvar;
                cuts[chn] = leftcube.col1[chn];
            }
            if (left.var < right.var) {
                min = i;
            } else {
                max = i;
            }
        }
    }
    return minsum;
}

/* Cuts a box along the axis that leaves the least error, into it and a new box, when that error is
 * less than the box's own */
static RwBool nCut(_rwPalQuantOctNode *root, _rwPalQuantLeafNode *whole, _rwPalQuantRGBABox *set1,
                   _rwPalQuantRGBABox *set2) {
    RwReal minvar[4];
    RwInt32 cuts[4];
    RwInt32 best;
    RwInt32 i;

    minvar[0] = FindBestCut(root, set1, 0, cuts, whole);
    minvar[1] = FindBestCut(root, set1, 1, cuts, whole);
    minvar[2] = FindBestCut(root, set1, 2, cuts, whole);
    minvar[3] = FindBestCut(root, set1, 3, cuts, whole);

    best = 0;
    for (i = 0; i < 4; i++) {
        if (minvar[i] < minvar[best]) {
            best = i;
        }
    }

    if (minvar[best] < whole->var) {
        RwUInt8 cutValue;

        *set2 = *set1;
        cutValue = cuts[best];
        set2->col0[best] = cutValue;
        set1->col1[best] = cutValue;
        return TRUE;
    }
    return FALSE;
}

/* Turns the statistics of a cell (corner color, level) and its descendants into sums of whole
 * colors, merging them into each node; returns the node's statistics, NULL without a node */
static _rwPalQuantLeafNode *CalcNodeWeights(_rwPalQuantOctNode *root, RwRGBA *origin,
                                            RwInt32 depth) {
    _rwPalQuantLeafNode *Leaf;
    RwInt32 i;

    Leaf = NULL;
    if (root != NULL) {
        Leaf = &root->Leaf;
        if (depth > 0) {
            InitLeaf(Leaf);
            for (i = 0; i < 16; i++) {
                RwRGBA suborigin;
                _rwPalQuantLeafNode *SubNode;
                RwUInt32 shift = depth - 1 + (PALQUANTCOMPONENTBITS - QuantDepth);

                suborigin.red = origin->red + (((i >> 3) & 1) << shift);
                suborigin.green = origin->green + (((i >> 2) & 1) << shift);
                suborigin.blue = origin->blue + (((i >> 1) & 1) << shift);
                suborigin.alpha = origin->alpha + ((i & 1) << shift);
                SubNode = CalcNodeWeights(root->Branch.dir[i], &suborigin, depth - 1);
                if (SubNode != NULL) {
                    StatsAdd(Leaf, Leaf, SubNode);
                }
            }
        } else {
            LeafCalcStats(Leaf, origin);
        }
    }
    return Leaf;
}

static RwInt32 CountLeafs(_rwPalQuantOctNode *root, RwInt32 depth) {
    RwInt32 i;
    RwInt32 n = 0;

    if (root != NULL) {
        if (depth > 0) {
            for (i = 0; i < 16; i++) {
                n += CountLeafs(root->Branch.dir[i], depth - 1);
            }
        } else {
            n = 1;
        }
    }
    return n;
}

/* Gives each leaf the next palette index and its mean color; returns the next index */
static RwInt32 ExtractNodes(_rwPalQuantOctNode *root, RwRGBA *palette, RwInt32 nodeIndex,
                            RwInt32 depth) {
    RwInt32 i;

    if (root != NULL) {
        if (depth > 0) {
            for (i = 0; i < 16; i++) {
                nodeIndex = ExtractNodes(root->Branch.dir[i], palette, nodeIndex, depth - 1);
            }
        } else {
            RepresentativeColor(&palette[nodeIndex], &root->Leaf);
            root->Leaf.palIndex = nodeIndex;
            nodeIndex++;
        }
    }
    return nodeIndex;
}

static RwUInt8 GetIndex(_rwPalQuantOctNode *root, RwUInt32 Octs, RwInt32 depth) {
    if (depth == 0) {
        return root->Leaf.palIndex;
    }
    return GetIndex(root->Branch.dir[Octs & 0xF], Octs >> 4, depth - 1);
}

/* The statistics of the colors in a box */
static inline void BoxStats(_rwPalQuantOctNode *root, _rwPalQuantRGBABox *cube,
                            _rwPalQuantLeafNode *stats) {
    RwInt32 origin[4];

    origin[0] = 0;
    origin[1] = 0;
    origin[2] = 0;
    origin[3] = 0;
    InitLeaf(stats);
    addvolume(root, origin, QuantDepth, cube, stats);
}

/* Gives the leaves in a box a palette index */
static inline void AssignPalIndex(_rwPalQuantOctNode *root, _rwPalQuantRGBABox *cube,
                                  RwInt32 palIndex) {
    RwInt32 origin[4];

    origin[0] = 0;
    origin[1] = 0;
    origin[2] = 0;
    origin[3] = 0;
    assignindex(root, origin, QuantDepth, cube, palIndex);
}

/* Makes a palette of at most maxcols colors from the colors added; returns how many it has */
RwInt32 RwPalQuantResolvePalette(RwRGBA *palette, RwInt32 maxcols, RwPalQuant *pq) {
    RwRGBA origin = {0, 0, 0, 0};
    RwInt32 numcols;
    RwInt32 uniquecols;
    RwInt32 i;

    CalcNodeWeights(pq->root, &origin, QuantDepth);
    for (i = 0; i < maxcols; i++) {
        palette[i].red = 0;
        palette[i].green = 0;
        palette[i].blue = 0;
        palette[i].alpha = 0;
    }

    numcols = maxcols;
    uniquecols = CountLeafs(pq->root, QuantDepth);
    if (uniquecols <= numcols) {
        /* Every leaf has its own color */
        numcols = uniquecols;
        ExtractNodes(pq->root, palette, 0, QuantDepth);
    } else {
        /* One box holds every color... */
        pq->Mcube[0].col0[0] = 0;
        pq->Mcube[0].col0[1] = 0;
        pq->Mcube[0].col0[2] = 0;
        pq->Mcube[0].col0[3] = 0;
        pq->Mcube[0].col1[0] = 1 << QuantDepth;
        pq->Mcube[0].col1[1] = 1 << QuantDepth;
        pq->Mcube[0].col1[2] = 1 << QuantDepth;
        pq->Mcube[0].col1[3] = 1 << QuantDepth;
        BoxStats(pq->root, &pq->Mcube[0], &pq->Mvol[0]);
        pq->Mvv[0] = pq->Mvol[0].var;

        /* ...and the box of most error is cut, the new box becoming box i, until there are
         * enough, or no box can be cut */
        for (i = 1; i < numcols; i++) {
            RwReal maxvar = 0.0f;
            RwInt32 nextsplit = -1;
            RwInt32 k;

            for (k = 0; k < i; k++) {
                if (pq->Mvv[k] > maxvar) {
                    maxvar = pq->Mvv[k];
                    nextsplit = k;
                }
            }
            if (nextsplit == -1) {
                break;
            }

            if (nCut(pq->root, &pq->Mvol[nextsplit], &pq->Mcube[nextsplit], &pq->Mcube[i])) {
                BoxStats(pq->root, &pq->Mcube[nextsplit], &pq->Mvol[nextsplit]);
                BoxStats(pq->root, &pq->Mcube[i], &pq->Mvol[i]);
                pq->Mvv[nextsplit] = pq->Mvol[nextsplit].var;
                pq->Mvv[i] = pq->Mvol[i].var;
            } else {
                /* The box cannot be cut usefully */
                pq->Mvv[nextsplit] = 0.0f;
                i--;
            }
        }

        /* Each box's leaves take its index, and the palette its mean color */
        for (i = 0; i < numcols; i++) {
            AssignPalIndex(pq->root, &pq->Mcube[i], i);
            RepresentativeColor(&palette[i], &pq->Mvol[i]);
        }
    }
    return numcols;
}

/* Writes an image's pixels as the palette indices of their colors: two to a byte (the first in the
 * low nibble) for packed 4-bit pixels */
void RwPalQuantMatchImage(RwUInt8 *dstpixels, RwInt32 dststride, RwInt32 dstdepth, RwBool dstPacked,
                          RwPalQuant *pq, RwImage *img) {
    RwUInt32 width;
    RwUInt32 x;
    RwUInt32 height;
    RwInt32 stride;
    RwUInt8 *pixels;
    RwUInt8 *dstLinePixels;
    RwUInt8 nodeIndex;
    RwUInt32 Octs;

    stride = img->stride;
    pixels = img->cpPixels;
    if (dstdepth == 4 && dstPacked == TRUE) {
        switch (img->depth) {
        case 4:
        case 8: {
            RwRGBA *palette = img->palette;

            height = img->height;
            while (height-- != 0) {
                RwUInt8 *srcLinePixels = pixels;

                dstLinePixels = dstpixels;
                width = img->width;
                for (x = 0; x < width; x++) {
                    RwRGBA *color = &palette[*srcLinePixels++];

                    Octs = GetOctAdr(color);
                    nodeIndex = GetIndex(pq->root, Octs, QuantDepth);
                    if (x & 1) {
                        *dstLinePixels &= 0x0F;
                        *dstLinePixels |= (nodeIndex & 0x0F) << 4;
                        dstLinePixels++;
                    } else {
                        *dstLinePixels &= 0xF0;
                        *dstLinePixels |= nodeIndex & 0x0F;
                    }
                }
                pixels += stride;
                dstpixels += dststride;
            }
            break;
        }
        case 32: {
            height = img->height;
            while (height-- != 0) {
                RwRGBA *srcLinePixels = (RwRGBA *)pixels;

                dstLinePixels = dstpixels;
                width = img->width;
                for (x = 0; x < width; x++) {
                    RwRGBA *color = srcLinePixels++;

                    Octs = GetOctAdr(color);
                    nodeIndex = GetIndex(pq->root, Octs, QuantDepth);
                    if (x & 1) {
                        *dstLinePixels &= 0x0F;
                        *dstLinePixels |= (nodeIndex & 0x0F) << 4;
                        dstLinePixels++;
                    } else {
                        *dstLinePixels &= 0xF0;
                        *dstLinePixels |= nodeIndex & 0x0F;
                    }
                }
                pixels += stride;
                dstpixels += dststride;
            }
            break;
        }
        }
    } else {
        switch (img->depth) {
        case 4:
        case 8: {
            RwRGBA *palette = img->palette;

            height = img->height;
            while (height-- != 0) {
                RwUInt8 *srcLinePixels = pixels;

                dstLinePixels = dstpixels;
                width = img->width;
                while (width-- != 0) {
                    RwRGBA *color = &palette[*srcLinePixels++];

                    Octs = GetOctAdr(color);
                    nodeIndex = GetIndex(pq->root, Octs, QuantDepth);
                    *dstLinePixels++ = nodeIndex;
                }
                pixels += stride;
                dstpixels += dststride;
            }
            break;
        }
        case 32: {
            height = img->height;
            while (height-- != 0) {
                RwRGBA *srcLinePixels = (RwRGBA *)pixels;

                dstLinePixels = dstpixels;
                width = img->width;
                while (width-- != 0) {
                    RwRGBA *color = srcLinePixels++;

                    Octs = GetOctAdr(color);
                    nodeIndex = GetIndex(pq->root, Octs, QuantDepth);
                    *dstLinePixels++ = nodeIndex;
                }
                pixels += stride;
                dstpixels += dststride;
            }
            break;
        }
        }
    }
}

/* Initializes a quantizer: the bit spreading table, the free list of tree nodes and the root */
RwBool RwPalQuantInit(RwPalQuant *pq) {
    RwUInt32 i;
    RwUInt32 j;
    RwUInt32 maxval;

    maxval = 1 << QuantDepth;
    for (i = 0; i < maxval; i++) {
        RwUInt32 mask = 0;

        for (j = 0; j < QuantDepth; j++) {
            mask |= (i & (1 << j)) ? (1 << ((QuantDepth - 1 - j) * 4)) : 0;
        }
        splice[i] = mask;
    }

    pq->cubefreelist = RwFreeListCreate(sizeof(_rwPalQuantOctNode), 1024, 4,
                                        rwMEMHINTDUR_EVENT | rwID_DRIVERMODULE);
    pq->root = (_rwPalQuantOctNode *)RwFreeListAlloc(pq->cubefreelist,
                                                     rwMEMHINTDUR_EVENT | rwID_DRIVERMODULE);
    InitBranch(&pq->root->Branch);
    return TRUE;
}

/* Frees a node and its descendants */
static void DeleteOctTree(RwPalQuant *pq, _rwPalQuantOctNode *root, RwInt32 depth) {
    if (root != NULL) {
        if (depth > 0) {
            RwInt32 i;

            for (i = 0; i < 16; i++) {
                DeleteOctTree(pq, root->Branch.dir[i], depth - 1);
            }
        }
        RwFreeListFree(pq->cubefreelist, root);
    }
}

void RwPalQuantTerm(RwPalQuant *pq) {
    DeleteOctTree(pq, pq->root, QuantDepth);
    pq->root = NULL;
    RwFreeListDestroy(pq->cubefreelist);
}
