#ifndef GAME_EFFECT_EFFECTFILEDATA_H
#define GAME_EFFECT_EFFECTFILEDATA_H

#include "layout_check.h"

namespace Effect {
namespace System {

/* Definition flags ORed into EffectElement subclasses' m_definitionFlags from the serialized
 * element, emitter, particle, render, and shape flag words (names inferred from the code). All
 * values fit in signed int because EffectLocus keeps m_definitionFlags signed. */
enum DefinitionFlag {
    /* Skips the duration check (m_elapsed > duration + 0.0001f) (Arranger, Object, Particle, Ray,
     * Locus, Shimmer). */
    EFFECT_DEF_INFINITE_DURATION = 0x1,
    /* Disables RenderWare fog (rwRENDERSTATEFOGENABLE = FALSE) during Render (ParticleRW3,
     * Particle3DRW3, RayRW3, LocusRW3). */
    EFFECT_DEF_DISABLE_FOG = 0x2,
    /* Uses source-alpha blending in RW3 (rwBLENDSRCALPHA) and selects punch/trans render groups in
     * USA for EFFECT_BLEND_NORMAL (ParticleRW3, ParticleUSA, Particle3DUSA, RayUSA). */
    EFFECT_DEF_ALPHA_BLEND = 0x4,
    /* With EFFECT_DEF_ALPHA_BLEND and EFFECT_BLEND_NORMAL, selects RENDER_GROUP_PUNCH over
     * RENDER_GROUP_TRANS (ParticleUSA, Particle3DUSA, RayUSA). */
    EFFECT_DEF_PUNCH_THROUGH = 0x8,
    /* Looks up and binds definition->texture (ParticleRW3, ParticleUSA, Particle3DUSA). */
    EFFECT_DEF_USE_TEXTURE = 0x10,
    /* Negates initial velocity in EFFECT_EMITTER_SHAPE_SPHERE (Particle, Ray). */
    EFFECT_DEF_INVERT_VELOCITY = 0x20,
    /* Spaces spawn angles evenly across angleRange in EFFECT_EMITTER_SHAPE_CYLINDER when
     * quantity > 1 (Particle, Ray). */
    EFFECT_DEF_UNIFORM_ANGLE = 0x40,
    /* Uses the full data->radius when it exceeds 0.0001f instead of random [0, radius] in
     * EFFECT_EMITTER_SHAPE_CYLINDER and EFFECT_EMITTER_SHAPE_SPHERE (Particle, Ray). */
    EFFECT_DEF_FIXED_RADIUS = 0x80,
    /* Skips per-unit lifetime expiration (Particle, Ray, Locus); on stop request EffectLocus
     * drains units from m_head at m_interval. */
    EFFECT_DEF_INFINITE_LIFETIME = 0x100,
    /* Initializes m_gravity from m_particleData->gravity (Particle). */
    EFFECT_DEF_USE_GRAVITY = 0x200,
    /* Initializes m_friction from definition friction (Particle, Ray). */
    EFFECT_DEF_USE_FRICTION = 0x400,
    /* Keeps launched children or spawned units linked to m_transform instead of baking it at spawn
     * (Arranger, Particle, ParticleRW3, Particle3DRW3, Ray, RayRW3, Locus, LocusRW3). */
    EFFECT_DEF_LINK_TRANSFORM = 0x800,
    /* Adds emitter m_translationVelocity scaled by the absolute cosine of the angle between it and
     * the initial velocity when not EFFECT_DEF_LINK_TRANSFORM (Particle). */
    EFFECT_DEF_INHERIT_VELOCITY = 0x1000,
    /* Closes EffectLocus cross-section loop by duplicating the first point at the end (Locus,
     * LocusRW3). */
    EFFECT_DEF_CLOSE_LOOP = 0x2000,
    /* Defers EffectLocusRW3::BuildVertices to Render() and rotates cross-sections to face the
     * camera (LocusRW3). */
    EFFECT_DEF_BILLBOARD = 0x4000,
    /* Loads definition->modelName + ".dff" into m_clump (Particle3DUSA). */
    EFFECT_DEF_USE_MODEL = 0x8000,
    /* Enables the target global parameter or lens flare (GlobalParamRW3, GlobalParamUSA,
     * LensFlareRW3). */
    EFFECT_DEF_ENABLE_PARAM = 0x10000,
    /* Allows the effect to continue processing commands after a stop request while the command
     * list is nonempty (Arranger, Object, Particle, Ray, Locus, Shimmer). */
    EFFECT_DEF_FINISH_COMMANDS = 0x40000,
    /* Linearly interpolates EffectLocusRW3 row color from lastColor to topColor along the trail
     * (LocusRW3). */
    EFFECT_DEF_GRADIENT_COLOR = 0x100000
};

/* Serialized element type tags stored in EffectElementDefinition::type (names inferred from the
 * RTTI classes created by EffectManagerPJS::CreateElement and its bases; kept as short because the
 * file record and the PS2 release SLUS-21261 at 0x5D3EF8 load it as a signed 16-bit value). */
enum EffectElementType {
    EFFECT_ELEMENT_PARTICLE = 2,
    EFFECT_ELEMENT_ARRANGER = 3,
    EFFECT_ELEMENT_OBJECT = 4,
    EFFECT_ELEMENT_PARTICLE_3D = 5,
    EFFECT_ELEMENT_RAY = 6,
    EFFECT_ELEMENT_LOCUS = 7,
    EFFECT_ELEMENT_GLOBAL_PARAM = 8,
    EFFECT_ELEMENT_LENS_FLARE = 9,
    EFFECT_ELEMENT_SHIMMER = 10
};

/* Serialized element record header (0x2C bytes; type and member names inferred from
 * RelocateEffectFile and the element constructors). In STG0200_FX.EFD (17 records) and
 * SSHADOWEFFECT.EFD (29 records), bytes 0x00..0x1F hold the zero-padded ASCII record name (not
 * read at runtime) and bytes 0x22..0x23 are zero padding. */
struct EffectElementDefinition {
    /* 0x00 */ char name[0x20];
    /* 0x20 */ short type; /* an EffectElementType */
    /* 0x24 */ int id;
    /* 0x28 */ EffectElementDefinition *next;
};
CHECK_SIZEOF(EffectElementDefinition, 0x2C);

/* Serialized effect-file header (0x30 bytes; type and member names inferred from
 * RelocateEffectFile). RelocateEffectFile checks signature == "EFFD" and version >= 1, skips files
 * with relocated nonzero, and sets relocated to 1 once done. In STG0200_FX.EFD and
 * SSHADOWEFFECT.EFD, name holds the zero-padded ASCII file stem and recordCount matches the
 * linked-list length (17 and 29); neither is read at runtime. */
struct EffectFileHeader {
    /* 0x00 */ char signature[4];
    /* 0x04 */ short version;
    /* 0x06 */ short relocated;
    /* 0x08 */ char name[0x20];
    /* 0x28 */ int recordCount;
    /* 0x2C */ EffectElementDefinition *first;
};
CHECK_OFFSETOF(EffectFileHeader, recordCount, 0x28);
CHECK_SIZEOF(EffectFileHeader, 0x30);

struct EffectCommandData;
struct EffectGlobalParamData;
struct EffectShimmerParam;

/* Serialized emitter shape kind in EffectEmitterShape::type (names inferred from the
 * EffectParticle and EffectRay spawn switch cases). */
enum EffectEmitterShapeType {
    EFFECT_EMITTER_SHAPE_CYLINDER = 0,
    EFFECT_EMITTER_SHAPE_SPHERE = 1,
    EFFECT_EMITTER_SHAPE_BOX = 2
};

/* Serialized emitter shape and parameter subrecords (names and types inferred from EffectParticle
 * and EffectRay). These are accessed views; the full serialized extents are unknown. */
struct EffectEmitterShape {
    /* 0x00 */ int type; /* an EffectEmitterShapeType */
    /* 0x04 */ unsigned int flags;
};
CHECK_SIZEOF(EffectEmitterShape, 0x8);

/* Accessed shape prefixes. Type names, field names and qualifiers are inferred; complete
 * serialized extents are unknown. Each variant is read only after its original type test. */
struct EffectEmitterCylinder : EffectEmitterShape {
    /* 0x08 */ float radius;
    /* 0x0C */ float angle;
    /* 0x10 */ float spread;
    /* 0x14 */ float height;
};
CHECK_SIZEOF(EffectEmitterCylinder, 0x18);

struct EffectEmitterSphere : EffectEmitterShape {
    /* 0x08 */ float radius;
    /* 0x0C */ float angle;
    /* 0x10 */ float spread;
};
CHECK_SIZEOF(EffectEmitterSphere, 0x14);

struct EffectEmitterBox : EffectEmitterShape {
    /* 0x08 */ float width;
    /* 0x0C */ float height;
    /* 0x10 */ float depth;
};
CHECK_SIZEOF(EffectEmitterBox, 0x14);

struct EffectParticleParam {
    /* 0x00 */ unsigned int flags;
    /* 0x04 */ float speed;
    /* 0x08 */ float speedRange;
    /* 0x0C */ float lifetime;
    /* 0x10 */ float scale;
    /* 0x14 */ float gravity;
    /* 0x18 */ float friction;
    /* 0x1C */ const EffectCommandData *command;
};
CHECK_SIZEOF(EffectParticleParam, 0x20);

struct EffectEmitterParam {
    /* 0x00 */ unsigned int flags;
    /* 0x04 */ short capacity;
    /* 0x06 */ short commandCount;
    /* 0x08 */ float duration;
    /* 0x0C */ const EffectCommandData *command;
    /* 0x10 */ float generationRate;
    /* 0x14 */ const EffectEmitterShape *shape;
};
CHECK_SIZEOF(EffectEmitterParam, 0x18);

/* A texture reference in an effect file (name inferred from use). The RW3 particles look the
 * texture up by name; EffectParticleUSA and EffectParticle3DUSA first load the dictionary named
 * after it (with ".txd" appended, into a 0x24-byte buffer). The 0x20-byte name lengths are
 * inferred from the 0x20 offset of the dictionary name and that buffer size. */
struct EffectTextureName {
    /* 0x00 */ char name[0x20];
    /* 0x20 */ char dictionary[0x20];
};
CHECK_OFFSETOF(EffectTextureName, dictionary, 0x20);
CHECK_SIZEOF(EffectTextureName, 0x40);

/* Serialized blend mode stored in the blendMode member of particle, 3D particle, ray, and locus
 * definitions (names inferred from EffectParticleRW3 and the USA render-group switches; kept as
 * int because the file record and the PS2 release SLUS-21261 at 0x3F2FA8 load it as a 4-byte
 * word). */
enum EffectBlendMode {
    EFFECT_BLEND_NORMAL = 0,
    EFFECT_BLEND_ADD = 1,
    EFFECT_BLEND_MULTIPLY = 2,
    EFFECT_BLEND_SUB = 3
};

/* Accessed variant prefixes (type names inferred from the corresponding RTTI element classes), not
 * complete serialized record sizes; automatic alignment gaps are left to the compiler. */
struct EffectParticleDefinition : EffectElementDefinition {
    /* 0x2C */ EffectParticleParam particle;
    /* 0x4C */ unsigned int renderFlags;
    /* 0x50 */ int blendMode;          /* an EffectBlendMode */
    /* 0x54 */ unsigned char color[4]; /* ARGB */
    /* 0x58 */ const EffectTextureName *texture;
    /* 0x5C */ EffectEmitterParam emitter;
};
CHECK_SIZEOF(EffectParticleDefinition, 0x74);

struct EffectArrangerDefinition : EffectElementDefinition {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ short commandCount;
    /* 0x32 */ short launchCount;
    /* 0x34 */ float duration;
    /* 0x38 */ const EffectCommandData *command;
};
CHECK_SIZEOF(EffectArrangerDefinition, 0x3C);

/* Model reference in an effect file (name inferred from use). EffectObjectUSA appends ".dff" to
 * name and EffectObjectPJS appends ".uva" when hasUvAnim is nonzero; dictionary matches
 * EffectTextureName in both type-4 records of SSHADOWEFFECT.EFD ("SShadowEffect", unused at
 * runtime, followed by three zero bytes after hasUvAnim). */
struct EffectModelName {
    /* 0x00 */ char name[0x20];
    /* 0x20 */ char dictionary[0x20];
    /* 0x40 */ unsigned char hasUvAnim;
};
CHECK_OFFSETOF(EffectModelName, dictionary, 0x20);
CHECK_SIZEOF(EffectModelName, 0x41);

/* Accessed prefix; the complete serialized extent is unknown. */
struct EffectObjectDefinition : EffectElementDefinition {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ int commandCount;
    /* 0x34 */ float duration;
    /* 0x38 */ unsigned char alpha;
    /* 0x39 */ unsigned char color[3]; /* RGB */
    /* 0x3C */ EffectModelName *model;
    /* 0x40 */ const EffectCommandData *command;
};
CHECK_SIZEOF(EffectObjectDefinition, 0x44);

struct EffectParticle3DDefinition : EffectElementDefinition {
    /* 0x2C */ EffectParticleParam particle;
    /* 0x4C */ unsigned int renderFlags;
    /* 0x50 */ int blendMode;          /* EffectBlendMode; read signed by EffectParticle3DUSA. */
    /* 0x54 */ unsigned char color[4]; /* ARGB */
    /* 0x58 */ const EffectTextureName *texture;
    /* Model name: EffectParticle3DUSA's constructor appends ".dff" to it. */
    /* 0x5C */ const char *modelName;
    /* 0x60 */ EffectEmitterParam emitter;
};
CHECK_SIZEOF(EffectParticle3DDefinition, 0x78);

struct EffectRayDefinition : EffectElementDefinition {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ float speed;
    /* 0x34 */ float speedRange;
    /* 0x38 */ float lifetime;
    /* 0x3C */ float length;
    /* 0x40 */ float width;
    /* 0x44 */ float friction;
    /* 0x48 */ unsigned int renderFlags;
    /* 0x4C */ int blendMode;          /* EffectBlendMode; read signed by EffectRayUSA. */
    /* 0x50 */ unsigned char color[4]; /* ARGB */
    /* 0x54 */ const EffectCommandData *command;
    /* 0x58 */ EffectEmitterParam emitter;
};
CHECK_SIZEOF(EffectRayDefinition, 0x70);

struct EffectLocusDefinition : EffectElementDefinition {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ float lifetime;
    /* Per-frame node subdivision (inferred from EffectLocus): >= 0 adds that many extra nodes per
     * frame; < 0 emits one node every (1 - subdivision) frames. */
    /* 0x34 */ int subdivision;
    /* 0x38 */ unsigned int renderFlags;
    /* 0x3C */ int blendMode;          /* an EffectBlendMode */
    /* 0x40 */ unsigned char color[4]; /* ARGB */
    /* 0x44 */ unsigned int emitterFlags;
    /* Nominal trail length in frames; EffectLocus scales it by subdivision to size the node pool
     * (m_capacity). */
    /* 0x48 */ short frameCount;
    /* 0x4A */ short commandCount;
    /* 0x4C */ float duration;
    /* 0x50 */ const EffectCommandData *command;
    /* 0x54 */ const EffectCommandData *points;
};
CHECK_SIZEOF(EffectLocusDefinition, 0x58);

struct EffectGlobalParamDefinition : EffectElementDefinition {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ float duration;
    /* 0x34 */ const EffectGlobalParamData *paramData;
};
CHECK_SIZEOF(EffectGlobalParamDefinition, 0x38);

struct EffectLensFlareDefinition : EffectElementDefinition {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ unsigned char alpha;
    /* 0x31 */ unsigned char halation;
    /* 0x34 */ float duration;
    /* 0x38 */ float positionX;
    /* 0x3C */ float positionY;
    /* 0x40 */ float positionZ;
    /* 0x44 */ void *field_0x44;
    /* 0x48 */ void *field_0x48;
    /* 0x4C */ void *field_0x4C;
};
CHECK_SIZEOF(EffectLensFlareDefinition, 0x50);

struct EffectShimmerDefinition : EffectElementDefinition {
    /* 0x2C */ unsigned int flags;
    /* 0x30 */ unsigned char alpha;
    /* 0x32 */ short commandCount;
    /* 0x34 */ float duration;
    /* 0x38 */ EffectShimmerParam *parameters;
    /* 0x3C */ const EffectCommandData *command;
};
CHECK_SIZEOF(EffectShimmerDefinition, 0x40);

} // namespace System
} // namespace Effect

#endif
