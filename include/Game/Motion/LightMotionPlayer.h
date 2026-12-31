#ifndef GAME_MOTION_LIGHTMOTIONPLAYER_H
#define GAME_MOTION_LIGHTMOTIONPLAYER_H

#include "Game/System/CLIGHT.h"
#include "Game/Motion/KeyFrameLight.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct KeyFrameMotion;

/* Plays a light motion on a light of CLIGHT, or on the directional color and the angles of one of
 * its lighting entries. PjsEventLight creates one for entry 0. The class has no RTTI; its name and
 * those of its members and functions are inferred. */
class LightMotionPlayer {
  public:
    /* What the player sets. The value is a word in the PS2 release (SLUS-21261, 0x46AEB4) too,
     * where enumerations are bytes, so the member and the parameter are integers. */
    enum Kind {
        /* The directional color and the angles of lighting entry m_index. */
        KIND_ENTRY = 0,
        /* The color and the angles of light m_index, a directional light. */
        KIND_DIRECTIONAL = 1,
        /* The color and the position of light m_index, a point light. */
        KIND_POINT = 2
    };

    /* Starts the motion at frame 0 and creates a light of the type that belongs to kind. For
     * KIND_ENTRY, an entry index of 0 to 15 takes the entry's color and angles, if the manager has
     * its directional light. For the other kinds, a negative index adds a light of kind's light
     * type with zeroed parameters and keeps its index; otherwise the light must exist and, when the
     * type of the manager's field_0x394[index] is kind's light type, m_light takes that element's
     * color and angles or position. For those kinds only, when no check failed and light is not
     * null, m_light then becomes a copy of *light: the record just created is leaked, and the
     * destructor frees light's record.
     * Unchecked: when motion is null the constructor returns before it creates the light, leaving
     * the floats at 0xC to 0x14 unset and, in matching builds, m_light too, which the destructor
     * then deletes; other builds clear m_light. Update reads through the motion and m_light without
     * testing them, so it must not be called on such a player. kind must be 0, 1 or 2 (it indexes
     * two tables of three). For the light kinds a non-negative index is not bounded: an index of
     * LIGHT_COUNT or more reads past the manager's m_lights, and for an existing light an index
     * above 3 reads past field_0x394.
     * The parameter types are inferred: the only caller (PjsEventLight::OnLoaded) passes a motion,
     * KIND_ENTRY, 0 and null, and index is stored and tested as a signed byte. */
    LightMotionPlayer(const KeyFrameMotion *motion, int kind, s8 index, const KeyFrameLight *light);
    /* Deletes field_0x1C and the light. */
    ~LightMotionPlayer();
    /* Stores the values of the motion at m_frame in m_light, moves m_frame on by step with
     * AdvanceMotionFrame and returns its result (nonzero when the motion reached an end; the return
     * type is inferred), then sets what the kind names from m_light. It does not check whether the
     * constructor found the entry or the light: m_index is used as it is, including the -1 of a
     * failed CreateSpecialLight. */
    s32 Update(f32 step);

    /* 0x00 */ int m_kind; /* a Kind */
    /* 0x04 */ const KeyFrameMotion *m_motion;
    /* 0x08 */ f32 m_frame;
    /* Zeroed by the constructor; not otherwise accessed by any recovered function. */
    /* 0x0C */ f32 field_0xC;
    /* 0x10 */ f32 field_0x10;
    /* 0x14 */ f32 field_0x14;
    /* 0x18 */ KeyFrameLight *m_light;
    /* Freed by the destructor; no recovered function stores anything here but the constructor's
     * null pointer. */
    /* 0x1C */ void *field_0x1C;
    /* The lighting entry or the light that the player sets. */
    /* 0x20 */ s8 m_index;
};
CHECK_OFFSETOF(LightMotionPlayer, m_light, 0x18);
CHECK_OFFSETOF(LightMotionPlayer, m_index, 0x20);
/* PjsEventLight::OnLoaded allocates 0x24 bytes for it. */
CHECK_SIZEOF(LightMotionPlayer, 0x24);

#endif
