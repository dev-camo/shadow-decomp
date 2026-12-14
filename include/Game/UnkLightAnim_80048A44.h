#ifndef GAME_UNKLIGHTANIM_80048A44_H
#define GAME_UNKLIGHTANIM_80048A44_H

#include "Game/UnkRenderManager_800289B0.h"
#include "rw/rwcore.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

struct UnkCameraMotion_80012510;

/* The values that fn_80010EE0 reads from a light motion at one time (placeholder name; member
 * names inferred). Every value type of UnkLightMotionValue_80048D3C starts with these members. */
struct UnkLightMotionValues_80048D3C {
    /* The flags of the values that the motion set when fn_80010EE0 last read it. */
    /* 0x00 */ u32 m_flags;
    /* The motion sets red, green and blue, but not alpha. */
    /* 0x04 */ RwRGBAReal m_color;
    /* Set by the motion; not read by any recovered function. */
    /* 0x14 */ f32 field_0x14;
};
CHECK_SIZEOF(UnkLightMotionValues_80048D3C, 0x18);

/* The values of value type 1, which the animations of a lighting entry and of a directional
 * light use (placeholder name). fn_80010EE0 copies three integers of the motion to 0x18 without
 * checking that the motion has them; only the first two are read, as angles in units of half a
 * turn per 0x8000. */
struct UnkLightMotionAngles_80048D3C : public UnkLightMotionValues_80048D3C {
    union {
        /* About the x axis, then about the y axis. */
        /* 0x18 */ s32 m_angle[2];
        /* Written only by UnkLightMotionValue_80048D3C's constructor, which stores -1.0f in the
         * second word; the other functions read that word as the integer m_angle[1]. */
        /* 0x18 */ f32 field_0x18[2];
    };
    /* 0x20 */ s32 field_0x20;
};
CHECK_SIZEOF(UnkLightMotionAngles_80048D3C, 0x24);

/* The values of value type 2, which the animation of a point light uses (placeholder name). */
struct UnkLightMotionPosition_80048D3C : public UnkLightMotionValues_80048D3C {
    /* 0x18 */ RwV3d m_position;
    /* Set by the motion; not read by any recovered function. */
    /* 0x24 */ f32 field_0x24;
    /* 0x28 */ u8 field_0x28[0x2C - 0x28];
};
CHECK_SIZEOF(UnkLightMotionPosition_80048D3C, 0x2C);

/* Value types 4, 8 and 16 (placeholder names): only their sizes are known, from the allocations
 * in UnkLightMotionValue_80048D3C's constructor. No recovered function creates or reads them. */
struct UnkLightMotionValues4_80048D3C : public UnkLightMotionValues_80048D3C {
    /* 0x18 */ u8 field_0x18[0x40 - 0x18];
};
CHECK_SIZEOF(UnkLightMotionValues4_80048D3C, 0x40);
struct UnkLightMotionValues8_80048D3C : public UnkLightMotionValues_80048D3C {
    /* 0x18 */ u8 field_0x18[0x44 - 0x18];
};
CHECK_SIZEOF(UnkLightMotionValues8_80048D3C, 0x44);
struct UnkLightMotionValues16_80048D3C : public UnkLightMotionValues_80048D3C {
    /* 0x18 */ u8 field_0x18[0x20 - 0x18];
};
CHECK_SIZEOF(UnkLightMotionValues16_80048D3C, 0x20);

/* The values of a light motion and their type (placeholder name, after its first function; it
 * has no RTTI; member and function names inferred). The constructor and the destructor are
 * expanded where they are used. None of the value types has a destructor, so the destructor only
 * frees their storage, through the base pointer m_values. */
class UnkLightMotionValue_80048D3C {
  public:
    /* The value types that the light animations use (names inferred from what they hold). */
    enum { TYPE_ANGLES = 1, TYPE_POSITION = 2 };

    /* Creates zeroed values of type, then sets their red, green and blue to 255 and field_0x14
     * to 1. A type other than 1, 2, 4, 8 and 16 leaves m_values null, and those stores then go
     * through the null pointer. */
    UnkLightMotionValue_80048D3C(s32 type) : m_type(type), m_values(NULL) {
        switch (m_type) {
        case TYPE_ANGLES:
            m_values = new UnkLightMotionAngles_80048D3C;
            memset(m_values, 0, sizeof(UnkLightMotionAngles_80048D3C));
            static_cast<UnkLightMotionAngles_80048D3C *>(m_values)->field_0x18[1] = -1.0f;
            break;
        case TYPE_POSITION:
            m_values = new UnkLightMotionPosition_80048D3C;
            memset(m_values, 0, sizeof(UnkLightMotionPosition_80048D3C));
            break;
        case 4:
            m_values = new UnkLightMotionValues4_80048D3C;
            memset(m_values, 0, sizeof(UnkLightMotionValues4_80048D3C));
            break;
        case 8:
            m_values = new UnkLightMotionValues8_80048D3C;
            memset(m_values, 0, sizeof(UnkLightMotionValues8_80048D3C));
            break;
        case 16:
            m_values = new UnkLightMotionValues16_80048D3C;
            memset(m_values, 0, sizeof(UnkLightMotionValues16_80048D3C));
            break;
        }
        m_values->m_color.red = m_values->m_color.green = m_values->m_color.blue = 255.0f;
        m_values->field_0x14 = 1.0f;
    }
    ~UnkLightMotionValue_80048D3C() {
        /* operator delete rather than a delete expression: m_values may point to a derived value
         * type, and the base has no virtual destructor. The two compile to the same call. */
        ::operator delete(m_values);
    }

    /* Copy the colour, and the angles of a TYPE_ANGLES value converted from degrees, or the
     * position of a TYPE_POSITION value, of a light's description (USA (GUPE8P) 0x80048D3C) or of
     * a lighting entry (0x80048DF4). The entry's angles are copied whatever the type, so its
     * values must be of TYPE_ANGLES. (The const parameters are inferred.) */
    void SetFromLight(const UnkLightParams_80047848 *params);
    void SetFromEntry(const UnkLightEntry_80047F34 *entry);

    /* 0x0 */ s32 m_type;
    /* 0x4 */ UnkLightMotionValues_80048D3C *m_values;
};
CHECK_SIZEOF(UnkLightMotionValue_80048D3C, 0x8);

extern "C" {
/* Reads motion at time into value when the motion is a light motion (bits 0 to 15 of its flags
 * are 4): the colour and field_0x14 that the motion sets, then, by value's type, the three
 * integers of a TYPE_ANGLES value or the position and field_0x24 of a TYPE_POSITION value. It
 * changes nothing for other motions (behaviour from its body, USA (GUPE8P) 0x80010EE0; the const
 * motion is inferred). */
void fn_80010EE0(UnkLightMotionValue_80048D3C *value, const UnkCameraMotion_80012510 *motion,
                 f32 time);
}

/* Plays a light motion on a light of UnkRenderManager_800289B0 or on the directional colour and
 * angles of one of its lighting entries (placeholder name, after its constructor; it has no
 * RTTI; member and function names inferred). The .SNN loader (Game/fn_8022873C.cpp) creates one
 * for entry 0. The motion is the data of a light file's "NSML" chunk, which fn_80011B7C advances
 * as it does a camera motion. */
class UnkLightAnim_80048A44 {
  public:
    /* What the animation sets (names inferred from Update). */
    enum Kind {
        /* The directional colour and the angles of lighting entry m_index. */
        KIND_ENTRY = 0,
        /* The colour and the angles of light m_index, a directional light. */
        KIND_DIRECTIONAL = 1,
        /* The colour and the position of light m_index, a point light. */
        KIND_POINT = 2
    };

    /* Starts the motion at time 0 and creates the values of kind's value type. For KIND_ENTRY,
     * an entry index of 0 to 15 takes the entry's colour and angles, if the manager has its
     * directional light. For the other kinds, a negative index adds a light of kind's light type
     * with zeroed parameters and keeps its index; otherwise the light must exist and, when the
     * type of the manager's field_0x394[index] is kind's light type, the values take that
     * element's colour and angles or position. For those kinds only, when no check failed and
     * values is not null, the holder then becomes a copy of *values: the values just created are
     * leaked, and the destructor frees values->m_values.
     * Unchecked: when motion is null the constructor returns before it creates the values,
     * leaving the floats at 0xC to 0x14 unset and, in matching builds, m_value too, which the
     * destructor then deletes; other builds clear m_value. Update reads through the motion and
     * m_value without testing them, so it must not be called on such an animation. kind must
     * be 0, 1 or 2 (it indexes two tables of three). For the light kinds a
     * non-negative index is not bounded: an index of LIGHT_COUNT or more reads past the
     * manager's m_lights, and for an existing light an index above 3 reads past field_0x394.
     * The parameter types are inferred: the only caller (Game/fn_8022873C.cpp) passes a motion,
     * KIND_ENTRY, 0 and null, and index is stored and tested as a signed byte. */
    UnkLightAnim_80048A44(const UnkCameraMotion_80012510 *motion, Kind kind, s8 index,
                          const UnkLightMotionValue_80048D3C *values);
    /* Deletes field_0x1C and the values. */
    ~UnkLightAnim_80048A44();
    /* Reads the motion at m_time into the values, advances m_time by step with fn_80011B7C and
     * returns its result (nonzero when the motion reached an end; the return type is inferred),
     * then sets what the kind names from the values. It does not check whether the constructor
     * found the entry or the light: m_index is used as it is, including the -1 of a failed
     * AddLight. */
    s32 Update(f32 step);

    /* 0x00 */ Kind m_kind;
    /* 0x04 */ const UnkCameraMotion_80012510 *m_motion;
    /* 0x08 */ f32 m_time;
    /* Zeroed by the constructor; not otherwise accessed by any recovered function. */
    /* 0x0C */ f32 field_0xC;
    /* 0x10 */ f32 field_0x10;
    /* 0x14 */ f32 field_0x14;
    /* 0x18 */ UnkLightMotionValue_80048D3C *m_value;
    /* Freed by the destructor; no recovered function stores anything here but the constructor's
     * null pointer. */
    /* 0x1C */ void *field_0x1C;
    /* The lighting entry or the light that the animation sets. */
    /* 0x20 */ s8 m_index;
};
CHECK_OFFSETOF(UnkLightAnim_80048A44, m_value, 0x18);
CHECK_OFFSETOF(UnkLightAnim_80048A44, m_index, 0x20);
/* fn_8022873C allocates 0x24 bytes for it. */
CHECK_SIZEOF(UnkLightAnim_80048A44, 0x24);

#endif
