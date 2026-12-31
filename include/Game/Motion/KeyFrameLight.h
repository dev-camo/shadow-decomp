#ifndef GAME_MOTION_KEYFRAMELIGHT_H
#define GAME_MOTION_KEYFRAMELIGHT_H

#include "rw/rwcore.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

struct KeyFrameMotion;
struct REGLIGHT_STRUCT;
struct RP_LightInfo;

/* The lights of the key frame files (KeyFrameFile.h) and the use of the light motions, which
 * LightMotionPlayer plays on the lights of the scene. The names in brackets are those of the NN
 * library's own records, from which the meaning of the members is known; all other names are
 * inferred. No file on the discs of the GameCube releases has a light or a light motion. */

/* The settings of a light (KeyFrameLight::m_record): what those of all types begin with. */
struct KeyFrameLightRecord {
    /* A word that the library leaves to the program. The game keeps the values there that a light
     * motion has set last (LightMotionSample::Flag). */
    /* 0x00 */ u32 flags;
    /* A light motion sets red, green and blue. */
    /* 0x04 */ RwRGBAReal color;
    /* A light motion sets it, and KeyFrameLight begins with 1. Nothing reads it. */
    /* 0x14 */ float intensity;
};
CHECK_SIZEOF(KeyFrameLightRecord, 0x18);

/* The settings of a directional light (NNS_LIGHT_PARALLEL). */
struct DirectionalLightRecord : public KeyFrameLightRecord {
    union {
        /* About the x, y and z axes, in units of half a turn per 0x8000: what a light motion sets
         * and LightMotionPlayer reads. That the third is the angle about z is inferred from the
         * order; nothing reads it. */
        /* 0x18 */ s32 angle[3];
        /* What KeyFrameLight begins with, (0, -1, 0). Nothing reads it in this form. */
        /* 0x18 */ RwV3d direction;
    };
};
CHECK_SIZEOF(DirectionalLightRecord, 0x24);

/* The settings of a point light (NNS_LIGHT_POINT). */
struct PointLightRecord : public KeyFrameLightRecord {
    /* 0x18 */ RwV3d position;
    /* The distances at which the light begins to fade and at which it is gone. A light motion sets
     * the start only, also from the track of the end (see ApplyToPointLight). Nothing reads
     * them. */
    /* 0x24 */ float falloffStart;
    /* 0x28 */ float falloffEnd;
};
CHECK_SIZEOF(PointLightRecord, 0x2C);

/* The settings of the other three types. The game reverses the byte order of their words and does
 * nothing else with them. */

/* A spot light that points at a target (NNS_LIGHT_TARGET_SPOT). */
struct TargetSpotLightRecord : public KeyFrameLightRecord {
    /* 0x18 */ RwV3d position;
    /* 0x24 */ RwV3d target;
    /* 0x30 */ s32 innerAngle;
    /* 0x34 */ s32 outerAngle;
    /* 0x38 */ float falloffStart;
    /* 0x3C */ float falloffEnd;
};
CHECK_SIZEOF(TargetSpotLightRecord, 0x40);

/* A spot light with a rotation (NNS_LIGHT_ROTATION_SPOT). */
struct RotationSpotLightRecord : public KeyFrameLightRecord {
    /* 0x18 */ RwV3d position;
    /* The order of the rotations about the three axes. */
    /* 0x24 */ s32 rotationType;
    /* 0x28 */ s32 rotation[3];
    /* 0x34 */ s32 innerAngle;
    /* 0x38 */ s32 outerAngle;
    /* 0x3C */ float falloffStart;
    /* 0x40 */ float falloffEnd;
};
CHECK_SIZEOF(RotationSpotLightRecord, 0x44);

/* A specular light for the PlayStation 2 (NNS_LIGHT_SPECULAR_PS2). In the library's record the
 * direction follows the color, so the word that is the intensity of the others is its x. */
struct SpecularLightRecord : public KeyFrameLightRecord {
    /* 0x18 */ float directionY;
    /* 0x1C */ float directionZ;
};
CHECK_SIZEOF(SpecularLightRecord, 0x20);

/* A light: the record of a chunk "NSLI", and what LightMotionPlayer creates for its motion. The
 * class has no RTTI. The constructor and the destructor are expanded where they are used; the North
 * American Xbox release has the constructor as a function of its own (0x1D030). SetFromLight and
 * SetFromEntry are defined in LightMotionPlayer.cpp. */
class KeyFrameLight {
  public:
    enum Type {
        TYPE_DIRECTIONAL = 1,
        TYPE_POINT = 2,
        TYPE_TARGET_SPOT = 4,
        TYPE_ROTATION_SPOT = 8,
        /* Inferred from the size of its record and from the words that SwapKeyFrameLight converts.
         * In later versions of the library 16 is another type. */
        TYPE_SPECULAR = 16
    };

    /* Creates a zeroed record for type, then sets red, green and blue to 255 and the intensity to
     * 1, and for a directional light the direction to (0, -1, 0). A type that is not a Type leaves
     * m_record null, and those stores then go through the null pointer. */
    KeyFrameLight(s32 type) : m_type(type), m_record(NULL) {
        switch (m_type) {
        case TYPE_DIRECTIONAL:
            m_record = new DirectionalLightRecord;
            memset(m_record, 0, sizeof(DirectionalLightRecord));
            static_cast<DirectionalLightRecord *>(m_record)->direction.y = -1.0f;
            break;
        case TYPE_POINT:
            m_record = new PointLightRecord;
            memset(m_record, 0, sizeof(PointLightRecord));
            break;
        case TYPE_TARGET_SPOT:
            m_record = new TargetSpotLightRecord;
            memset(m_record, 0, sizeof(TargetSpotLightRecord));
            break;
        case TYPE_ROTATION_SPOT:
            m_record = new RotationSpotLightRecord;
            memset(m_record, 0, sizeof(RotationSpotLightRecord));
            break;
        case TYPE_SPECULAR:
            m_record = new SpecularLightRecord;
            memset(m_record, 0, sizeof(SpecularLightRecord));
            break;
        }
        m_record->color.red = m_record->color.green = m_record->color.blue = 255.0f;
        m_record->intensity = 1.0f;
    }
    ~KeyFrameLight() {
        /* operator delete rather than a delete expression: m_record may point to a derived record,
         * and the base has no virtual destructor. The two compile to the same call. */
        ::operator delete(m_record);
    }

    /* Copy the color, and the angles of a directional light converted from degrees or the position
     * of a point light, from a light's description or from a lighting entry. The entry's angles are
     * copied whatever the type is, so the light must be a directional one. (The const parameters
     * are inferred.) */
    void SetFromLight(const RP_LightInfo *info);
    void SetFromEntry(const REGLIGHT_STRUCT *entry);

    /* A Type; ApplyLightMotion looks at the low byte only. */
    /* 0x0 */ s32 m_type;
    /* 0x4 */ KeyFrameLightRecord *m_record;
};
CHECK_SIZEOF(KeyFrameLight, 0x8);

/* The values of a light motion at a frame. */
struct LightMotionSample {
    /* What a track of a light motion drives: the bits of KeyFrameTrack::type above the low byte. */
    enum Track {
        TRACK_POSITION_X = 0x100,
        TRACK_POSITION_Y = 0x200,
        TRACK_POSITION_Z = 0x400,
        TRACK_ANGLE_X = 0x800,
        TRACK_ANGLE_Y = 0x1000,
        TRACK_ANGLE_Z = 0x2000,
        TRACK_RED = 0x200000,
        TRACK_GREEN = 0x400000,
        TRACK_BLUE = 0x800000,
        TRACK_INTENSITY = 0x2000000,
        TRACK_FALLOFF_START = 0x4000000,
        TRACK_FALLOFF_END = 0x8000000
    };
    /* The values that a track has given. */
    enum Flag {
        FLAG_RED = 0x1,
        FLAG_GREEN = 0x2,
        FLAG_BLUE = 0x4,
        FLAG_INTENSITY = 0x8,
        FLAG_POSITION_X = 0x10,
        FLAG_POSITION_Y = 0x20,
        FLAG_POSITION_Z = 0x40,
        FLAG_ANGLE_X = 0x80,
        FLAG_ANGLE_Y = 0x100,
        FLAG_ANGLE_Z = 0x200,
        FLAG_FALLOFF_START = 0x400,
        FLAG_FALLOFF_END = 0x800
    };

    /* 0x00 */ u32 m_flags;
    /* 0x04 */ float m_red;
    /* 0x08 */ float m_green;
    /* 0x0C */ float m_blue;
    /* 0x10 */ float m_intensity;
    /* 0x14 */ RwV3d m_position;
    /* In units of half a turn per 0x8000. */
    /* 0x20 */ s32 m_angle[3];
    /* 0x2C */ float m_falloffStart;
    /* 0x30 */ float m_falloffEnd;
};
CHECK_SIZEOF(LightMotionSample, 0x34);

/* Reverses the byte order of a light's words. Its pointer must have been converted before. */
void SwapKeyFrameLight(KeyFrameLight *light);
/* Reads the tracks of a light motion at frame. */
void SampleLightMotion(LightMotionSample *sample, const KeyFrameMotion *motion, float frame);
/* Stores the values that a light motion has at frame in the record of light: the color and the
 * intensity, for a directional light also the angles, for a point light also the position and the
 * start of the falloff. A value without a track keeps what the record had, except the angles. Does
 * nothing for a motion of another type. */
void ApplyLightMotion(KeyFrameLight *light, const KeyFrameMotion *motion, float frame);

#endif
