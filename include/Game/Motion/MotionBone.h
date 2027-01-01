#ifndef GAME_MOTION_MOTIONBONE_H
#define GAME_MOTION_MOTIONBONE_H

#include "layout_check.h"

/* The bones of a model: a tree of named nodes. A .BON file has the bones of one model, a .BOP file
 * those of several (the discs have no .BOP file). The messages of MotionControl.cpp call the data
 * "bone data" and its kind "bonetype"; every other name here is inferred, from the loader in
 * MotionBone.cpp, from the motion control and from the files. The files are written in either byte
 * order, and the loader reverses the values of the opposite one in place. */

struct BoneNode;

/* A link between nodes. The file stores the offset of the target from the start of its BoneData;
 * the loader replaces it by the address. */
union BoneNodeLink {
    unsigned int offset;
    BoneNode *node;
};
CHECK_SIZEOF(BoneNodeLink, 0x4);

/* BoneNode.type (name inferred): the root of a tree. All other nodes of the files on the discs have
 * the type 0. The motion control also has code for the types 3 and 4, which no file has. */
#define BONE_NODE_ROOT 1

/* The bits of BoneNode.curveFlags (names inferred): the curves that a motion for these bones has
 * for the node. A motion stores those of the parent's scale first and then the others in the order
 * of their bits. On the discs every node has all of them but the quaternion, and the roots, which
 * have no parent, not those of the parent's scale either. */
#define BONE_CURVE_TRANSLATION_X 0x1
#define BONE_CURVE_TRANSLATION_Y 0x2
#define BONE_CURVE_TRANSLATION_Z 0x4
#define BONE_CURVES_TRANSLATION                                                                    \
    (BONE_CURVE_TRANSLATION_X | BONE_CURVE_TRANSLATION_Y | BONE_CURVE_TRANSLATION_Z)
#define BONE_CURVE_ROTATION_X 0x8
#define BONE_CURVE_ROTATION_Y 0x10
#define BONE_CURVE_ROTATION_Z 0x20
#define BONE_CURVES_ROTATION (BONE_CURVE_ROTATION_X | BONE_CURVE_ROTATION_Y | BONE_CURVE_ROTATION_Z)
/* A quaternion instead of the three angles: the motion control has only empty functions for it and
 * reads no curves. The meaning is inferred from its place, as SEGA's NN format has the same order
 * in the types of its motions, and from the fourth value of BoneNode.rotation. */
#define BONE_CURVES_QUATERNION 0x40
#define BONE_CURVE_SCALE_X 0x80
#define BONE_CURVE_SCALE_Y 0x100
#define BONE_CURVE_SCALE_Z 0x200
#define BONE_CURVES_SCALE (BONE_CURVE_SCALE_X | BONE_CURVE_SCALE_Y | BONE_CURVE_SCALE_Z)
/* Three curves with the scale of the parent, which the first step of the node takes back, so that a
 * scaled node does not scale its children. In the .MTP files on the discs they have the values of
 * the parent's own scale with few exceptions. */
#define BONE_CURVES_PARENT_SCALE 0x400

/* The bits of BoneNode.mirrorFlags (names inferred): what a mirrored motion does with the node. The
 * first three negate a component of its translation. The next three reverse an angle, measured from
 * the node's own rotation. */
#define BONE_MIRROR_TRANSLATION_X 0x1
#define BONE_MIRROR_TRANSLATION_Y 0x2
#define BONE_MIRROR_TRANSLATION_Z 0x4
#define BONE_MIRROR_ROTATION_X 0x8
#define BONE_MIRROR_ROTATION_Y 0x10
#define BONE_MIRROR_ROTATION_Z 0x20
/* A node of the left side ("_l" in its name), which exchanges its values with the node of the right
 * side ("_r"). That one has the bit 0x4000 in the files, which the code does not read. */
#define BONE_MIRROR_PAIR 0x8000

/* A node. The three vectors are its values without a motion, relative to its parent; their fourth
 * values are 0 in the files. */
struct BoneNode {
    /* 0x00 */ unsigned int id;
    /* 0x04 */ unsigned short type;
    /* 0x06 */ unsigned short curveFlags;
    /* 0x08 */ unsigned short field_0x08; /* 0 in the files; bit 0x4 gives it a MotionTransform */
    /* 0x0A */ unsigned short mirrorFlags;
    /* 0x0C */ unsigned short rotationType; /* 0 in the files; 6: no step for a fixed rotation */
    /* 0x10 */ float translation[4];
    /* 0x20 */ float rotation[4]; /* angles in radians */
    /* 0x30 */ float scale[4];
    /* 0x40 */ unsigned char field_0x40[8]; /* 0 in the files */
    /* 0x48 */ BoneNodeLink child;
    /* 0x4C */ BoneNodeLink sibling;
    /* 0x50 */ char name[32];
};
CHECK_SIZEOF(BoneNode, 0x70);

/* The part of the bone data that BoneFindInfo returns; the root node follows it. All files have the
 * bone type 0xFF, the only one that stMtnCreatePlayWork takes. The reference length is that of the
 * first translation in the file that is not close to 0, for a character usually the height of its
 * root above the ground; the files skip lengths up to 0.0004 and store 0 when none is longer. The
 * translations of a motion that was made for other bones are scaled by the ratio of the two
 * lengths, unless one is close to 0 (MotionBindMotion). */
struct BoneInfo {
    /* 0x00 */ unsigned int id;
    /* 0x04 */ unsigned short boneType;
    /* 0x06 */ unsigned short nodeCount;
    /* 0x08 */ float referenceLength;
    /* 0x0C */ char name[32];
};
CHECK_SIZEOF(BoneInfo, 0x2C);

/* The bones of a model, a .BON file: this header and its nodes, with the root first. */
struct BoneData {
    /* 0x00 */ unsigned char version; /* 4 in the files, the lowest that the loader takes */
    /* 0x01 */ unsigned char byteOrderFlag;
    /* 0x04 */ BoneInfo info;
};
CHECK_SIZEOF(BoneData, 0x30);

/* The bones in a pack: the file stores their offset from the start of the pack, and the loader
 * replaces it by the address. */
union BoneDataLink {
    unsigned int offset;
    BoneData *data;
};
CHECK_SIZEOF(BoneDataLink, 0x4);

/* The header of a .BOP file, which the loader links into the list of the loaded packs. The loader
 * allocates one for a .BON file. */
struct BonePack {
    /* 0x00 */ int count;
    /* 0x04 */ unsigned int id; /* that of its last bones */
    /* 0x08 */ unsigned char ownsHeader;
    /* 0x09 */ unsigned char byteOrderFlag;
    /* 0x0C */ void (*release)(void *);
    /* 0x10 */ BoneDataLink bones;
    /* 0x14 */ BonePack *next;
    /* 0x18 */ unsigned char field_0x18[8];
};
CHECK_SIZEOF(BonePack, 0x20);

extern "C" {

/* The two tables of the names. The game passes four numbers that the function does not use. */
void BoneInit(int arg0, int arg1, int arg2, int arg3);
void BoneShutdown();

/* Takes the contents of a .BON file. Returns the id of the bones, or 0. BoneUnload gives the
 * contents to the release function. */
unsigned int BoneLoadData(BoneData *bones, void (*release)(void *));
/* Takes the contents of a .BOP file. Returns the id of the last bones in it, or 0. */
unsigned int BoneLoadPack(void *file, void (*release)(void *));
/* Takes the id that one of the two functions returned. */
void BoneUnload(unsigned int id);

BoneInfo *BoneFindInfo(unsigned int id);
unsigned int BoneFindIdByName(const char *name);
unsigned int BoneFindNodeIdByName(const char *name);
/* The name is that of the file without folders, up to the first "." or "_". */
unsigned int BoneFindIdByPath(const char *path);
/* Writes that name. Returns 0 if it does not fit into 32 characters with the final 0. */
int BoneExtractBaseName(char *name, const char *path);
}

#endif
