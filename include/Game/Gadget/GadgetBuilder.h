#ifndef GAME_GADGET_GADGETBUILDER_H
#define GAME_GADGET_GADGETBUILDER_H

#include "Game/Math/ColorARGB.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The data of a gadget: its models with their parts, and the motions, collisions, materials, crash
 * infos and sounds that belong to them. The files are the .BIN members of the gadget archives, and
 * ResourceManager::GetData returns the GadgetData of one.
 *
 * GadgetBuilder::CrashInfoCtrl (class name from RTTI) reads this data, so the records are in its
 * namespace. That is inferred, and so are the names of the records and of their members. The words
 * motion, material setting, collision setting, rotate order and culling group are the original's:
 * the North American Xbox release has them in its messages about these records.
 *
 * Each table of GadgetData is a pointer to its first record and the number of records. The
 * functions that search a table do not check the pointer, and every name that they compare has to
 * be there. */
namespace GadgetBuilder {

/* A part of a model: a clump and its place in the model. */
struct ModelPartInfo {
    /* The bits of flags. */
    enum {
        HAS_PARENT = 0x1,     /* the part is attached to the part parentName */
        CLUMP_HAS_WORLD = 0x2 /* the clump's own data selects its world */
    };

    /* 0x00 */ const char *name;
    /* 0x04 */ const char *clumpFile;       /* a .DFF file */
    /* 0x08 */ const char *uvAnimFile;      /* a .UVA file, or null */
    /* 0x0C */ const char *textureAnimFile; /* an .ADB file, or null */
    /* 0x10 */ const char *parentName;
    /* 0x14 */ s32 parentFrameId; /* the frame of the parent that the part is attached to */
    /* 0x18 */ RwV3d position;
    /* The rotation about each axis in degrees. The one about z comes first, then x, then y. */
    /* 0x24 */ float angleX;
    /* 0x28 */ float angleY;
    /* 0x2C */ float angleZ;
    /* 0x30 */ s32 worldType; /* selects the world when the clump's data does not (0 to 13) */
    /* 0x34 */ s32 lightType; /* selects the lights of the part (0 to 15) */
    /* 0x38 */ u32 flags;
    /* 0x3C */ s32 id;
};
CHECK_SIZEOF(ModelPartInfo, 0x40);

/* A part that a model has. A file only gives the name: when ResourceOneFileReq loads it, it sets
 * index to the part's place in the table of the parts, or to -1 when there is no part of this
 * name. */
struct ModelPartRef {
    /* 0x0 */ const char *name;
    /* 0x4 */ s32 index;
};
CHECK_SIZEOF(ModelPartRef, 0x8);

/* A model: the parts that it consists of. */
struct ModelInfo {
    /* 0x0 */ const char *name;
    /* 0x4 */ ModelPartRef *parts;
    /* 0x8 */ s32 id;
    /* 0xC */ s32 partCount;
};
CHECK_SIZEOF(ModelInfo, 0x10);

/* A motion of a part. */
struct MotionInfo {
    /* 0x00 */ const char *name;
    /* 0x04 */ const char *partName;
    /* 0x08 */ const char *boneFile; /* a .BON file */
    /* 0x0C */ const char *boneName;
    /* 0x10 */ const char *motionFile; /* a pack of motions (.MTP) or a single one (.MTN) */
    /* 0x14 */ const char *motionName; /* of the single motion */
    /* 0x18 */ s32 id;
};
CHECK_SIZEOF(MotionInfo, 0x1C);

/* A collision of the gadget. */
struct CollisionSetting {
    /* 0x00 */ const char *name;
    /* 0x04 */ const char *fileName; /* a .CCL file */
    /* 0x08 */ s32 rotateOrder;      /* 0 to 2, the values of RotateOrder */
    /* 0x0C */ s32 cullingGroup;     /* 0 to 10, counted without the unused group 9 */
    /* 0x10 */ s32 field_0x10;       /* 0 in every file, and nothing reads it */
    /* 0x14 */ s32 id;
};
CHECK_SIZEOF(CollisionSetting, 0x18);

/* A colour for the materials of a part. */
struct MaterialSetting {
    enum Mode {
        MODE_MATERIAL, /* the materials get the colour once */
        MODE_RENDER    /* they get it each time the part is drawn, so that it can change */
    };

    /* 0x00 */ const char *name;
    /* 0x04 */ const char *partName;
    /* 0x08 */ Mode mode;
    /* 0x0C */ ColorARGB color;
    /* 0x10 */ s32 id;
};
CHECK_SIZEOF(MaterialSetting, 0x14);

/* How a gadget breaks: its model and collision before and after that, the part whose pieces fly
 * off, and the sound. All names after modelName may be null. */
struct CrashInfo {
    /* 0x00 */ const char *name;
    /* 0x04 */ s32 id;
    /* 0x08 */ const char *modelName;
    /* 0x0C */ const char *collisionName;
    /* 0x10 */ const char *wreckModelName; /* the model of what is left */
    /* 0x14 */ const char *wreckCollisionName;
    /* 0x18 */ const char *crashPartName;
    /* 0x1C */ const char *crashSoundName;
    /* 0x20 */ float health;
    /* 0x24 */ u8 field_0x24[0x48 - 0x24]; /* nothing reads it */
};
CHECK_SIZEOF(CrashInfo, 0x48);

/* A sound of the gadget. */
struct SoundInfo {
    /* 0x00 */ const char *name;
    /* 0x04 */ s32 id;
    /* 0x08 */ u32 soundId;       /* for AudioManager */
    /* 0x0C */ u8 field_0xC[0x4]; /* nothing reads it */
    /* 0x10 */ RwV3d offset;      /* added to the gadget's position; 0 in every file */
};
CHECK_SIZEOF(SoundInfo, 0x1C);

struct GadgetData {
    /* 0x00 */ ModelPartInfo *parts;
    /* 0x04 */ s32 partCount;
    /* 0x08 */ ModelInfo *models;
    /* 0x0C */ s32 modelCount;
    /* 0x10 */ MotionInfo *motions;
    /* 0x14 */ s32 motionCount;
    /* 0x18 */ CollisionSetting *collisionSettings;
    /* 0x1C */ s32 collisionSettingCount;
    /* 0x20 */ MaterialSetting *materialSettings;
    /* 0x24 */ s32 materialSettingCount;
    /* 0x28 */ CrashInfo *crashInfos;
    /* 0x2C */ s32 crashInfoCount;
    /* 0x30 */ SoundInfo *sounds;
    /* 0x34 */ s32 soundCount;
};
CHECK_SIZEOF(GadgetData, 0x38);

/* The first sound with the id or the name and the first model with the name, or null when
 * gadgetData is null or has none (names inferred). */
SoundInfo *FindSoundInfo(GadgetData *gadgetData, int id);
SoundInfo *FindSoundInfo(GadgetData *gadgetData, const char *name);
ModelInfo *FindModelInfo(GadgetData *gadgetData, const char *name);

} // namespace GadgetBuilder

#endif
