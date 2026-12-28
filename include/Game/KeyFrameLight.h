#ifndef GAME_KEYFRAMELIGHT_H
#define GAME_KEYFRAMELIGHT_H

#include "rw/rwcore.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

struct KeyFrameMotion;
struct REGLIGHT_STRUCT;
struct RP_LightInfo;

/* The lights of the key frame files (Game/KeyFrameFile.h) and the use of the light motions, which
 * LightMotionPlayer plays on the lights of the scene. All names are inferred. No file on the discs
 * of the GameCube releases has a light or a light motion. */

/* The settings of a light (KeyFrameLight::m_record): what those of all types begin with. */
struct KeyFrameLightRecord {
    /* The values that a light motion has set last (LightMotionSample::Flag). */
    /* 0x00 */ u32 flags;
    /* A light motion sets red, green and blue. */
    /* 0x04 */ RwRGBAReal color;
    /* A light motion sets it, and KeyFrameLight begins with 1. Nothing reads it. */
    /* 0x14 */ float field_0x14;
};
CHECK_SIZEOF(KeyFrameLightRecord, 0x18);

/* The settings of a directional light. */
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

/* The settings of a point light. */
struct PointLightRecord : public KeyFrameLightRecord {
    /* 0x18 */ RwV3d position;
    /* A light motion sets it, from two tracks. Nothing reads it. */
    /* 0x24 */ float field_0x24;
    /* 0x28 */ u32 field_0x28;
};
CHECK_SIZEOF(PointLightRecord, 0x2C);

/* The settings of the lights of type 4, 8 and 16. The game reverses the byte order of their words
 * and does nothing else with them. */
struct LightRecord4 : public KeyFrameLightRecord {
    /* 0x18 */ u32 field_0x18[10];
};
CHECK_SIZEOF(LightRecord4, 0x40);
struct LightRecord8 : public KeyFrameLightRecord {
    /* 0x18 */ u32 field_0x18[11];
};
CHECK_SIZEOF(LightRecord8, 0x44);
struct LightRecord16 : public KeyFrameLightRecord {
    /* 0x18 */ u32 field_0x18[2];
};
CHECK_SIZEOF(LightRecord16, 0x20);

/* A light: the record of a chunk "NSL?", and what LightMotionPlayer creates for its motion. The
 * class has no RTTI. The constructor and the destructor are expanded where they are used; the North
 * American Xbox release has the constructor as a function of its own (0x1D030). SetFromLight and
 * SetFromEntry are defined in Game/LightMotionPlayer.cpp. */
class KeyFrameLight {
  public:
    /* The other types are 4, 8 and 16. */
    enum Type { TYPE_DIRECTIONAL = 1, TYPE_POINT = 2 };

    /* Creates a zeroed record for type, then sets red, green and blue to 255 and field_0x14 to 1,
     * and for a directional light the direction to (0, -1, 0). A type other than 1, 2, 4, 8 and 16
     * leaves m_record null, and those stores then go through the null pointer. */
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
        case 4:
            m_record = new LightRecord4;
            memset(m_record, 0, sizeof(LightRecord4));
            break;
        case 8:
            m_record = new LightRecord8;
            memset(m_record, 0, sizeof(LightRecord8));
            break;
        case 16:
            m_record = new LightRecord16;
            memset(m_record, 0, sizeof(LightRecord16));
            break;
        }
        m_record->color.red = m_record->color.green = m_record->color.blue = 255.0f;
        m_record->field_0x14 = 1.0f;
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
        /* The members with these offsets, whose meaning is unknown. */
        TRACK_FIELD_0x10 = 0x2000000,
        TRACK_FIELD_0x2C = 0x4000000,
        TRACK_FIELD_0x30 = 0x8000000
    };
    /* The values that a track has given. */
    enum Flag {
        FLAG_RED = 0x1,
        FLAG_GREEN = 0x2,
        FLAG_BLUE = 0x4,
        FLAG_FIELD_0x10 = 0x8,
        FLAG_POSITION_X = 0x10,
        FLAG_POSITION_Y = 0x20,
        FLAG_POSITION_Z = 0x40,
        FLAG_ANGLE_X = 0x80,
        FLAG_ANGLE_Y = 0x100,
        FLAG_ANGLE_Z = 0x200,
        FLAG_FIELD_0x2C = 0x400,
        FLAG_FIELD_0x30 = 0x800
    };

    /* 0x00 */ u32 m_flags;
    /* 0x04 */ float m_red;
    /* 0x08 */ float m_green;
    /* 0x0C */ float m_blue;
    /* KeyFrameLightRecord::field_0x14. */
    /* 0x10 */ float field_0x10;
    /* 0x14 */ RwV3d m_position;
    /* In units of half a turn per 0x8000. */
    /* 0x20 */ s32 m_angle[3];
    /* Both are PointLightRecord::field_0x24. */
    /* 0x2C */ float field_0x2C;
    /* 0x30 */ float field_0x30;
};
CHECK_SIZEOF(LightMotionSample, 0x34);

/* Reverses the byte order of a light's words. Its pointer must have been converted before. */
void SwapKeyFrameLight(KeyFrameLight *light);
/* Reads the tracks of a light motion at frame. */
void SampleLightMotion(LightMotionSample *sample, const KeyFrameMotion *motion, float frame);
/* Stores the values that a light motion has at frame in the record of light: the color and, for a
 * directional light, the angles, for a point light the position. A value without a track keeps what
 * the record had, except the angles. Does nothing for a motion of another type. */
void ApplyLightMotion(KeyFrameLight *light, const KeyFrameMotion *motion, float frame);

#endif
