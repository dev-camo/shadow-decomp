#ifndef GAME_GADGET_CYBER_ELECSEARCHLIGHT_H
#define GAME_GADGET_CYBER_ELECSEARCHLIGHT_H

#include "Game/Common/CharCommand.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/System/Render.h"
#include "Game/Math/Geometry.h"
#include "rw/rwcore.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class ColliDetectArgs;

/* The gadget parameters in the order of the ELEC_LIGHT descriptor's table, whose entry names give
 * the member names. SetAdapter::GetParams reads them from the owner. */
struct ElecSearchLightParams {
    /* 0x00 */ s32 type;          /* ElecSearchLight::Type */
    /* 0x04 */ float rotateRange; /* degrees */
    /* 0x08 */ float rotateSpeed; /* degrees per unit of the timer */
    /* 0x0C */ float lightLength; /* the length of the beam in metres */
};
CHECK_SIZEOF(ElecSearchLightParams, 0x10);

/* ElecSearchLight (class name from RTTI; the gadget's descriptor is "ELEC_LIGHT"): a search light
 * of the electric circuit area that shows LIGHT.BIN and draws its beam as a cone of 26 vertices.
 * A TYPE_NORMAL light sweeps its beam from side to side and catches the nearest character info
 * when it lies inside the cone, or within 50 units behind the light or 25 units beyond the
 * beam's end (the test takes the radius from the fraction along the beam, and points outside the
 * beam get the fraction of the other end; see Search). A TYPE_ENEMY_ID light waits until its com
 * id's switch turns on, then picks the character info nearest to its beam and turns towards it
 * until it points at it. A caught
 * character info is taken out of control and pulled towards the light; once it is close the light
 * lets it go with a jump and breaks (an effect and a sound). From three seconds later on it starts
 * to fade back in once the nearest character info is more than 100 units away, and stays broken
 * while there is none (behaviour inferred); see FadeIn for which parts reappear. Method and
 * member names are inferred. */
class ElecSearchLight : public Gadget {
  public:
    /* The values of the "Type" parameter, named after the table's labels "NORMAL" and
     * "ENEMY_ID". */
    enum Type { TYPE_NORMAL = 0, TYPE_ENEMY_ID = 1, TYPE_COUNT = 2 };

    /* The values of m_state (names inferred from what each state does). */
    enum State {
        STATE_SEARCHING = 0,
        STATE_TURNING = 1, /* towards m_target; TYPE_ENEMY_ID only */
        STATE_PULLING = 2,
        /* PullTarget has sent m_target the commands that let it go; the next update breaks the
         * light. */
        STATE_RELEASED = 3,
        STATE_BROKEN = 4,
        STATE_FADING_IN = 5
    };

    ElecSearchLight(Task *parent, SetAdapter *owner);
    virtual ~ElecSearchLight();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root. */
    static void Create(SetAdapter *owner);
    /* Requests LIGHT.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Copies the owner's position, rotation, parameters and com id into the gadget. */
    void CopyFromOwner(SetAdapter *owner);
    /* Places the model at the character info, turned by its rotation and then by the beam's yaw
     * and pitch, moves the beam's end point and rebuilds the cone. */
    void UpdateModelMatrix();
    /* Sets the cone's positions and normals from the model matrix and its colours from the
     * brightness. */
    void UpdateCone(const Matrix34 *matrix);
    /* Advances the timer by g_gameState.frameTime.playFrameTime and sets the yaw to the sine
     * of the timer times the rotation speed, scaled by the rotation range. */
    void Sweep();
    /* Catches the nearest character when its distance to the segment is strictly less than
     * the interpolated radius. Inside the segment the radius grows from 25 towards 50. At or
     * behind the start it is 50, and at or beyond the end it is 25 (see GetSegmentDistance). */
    void Search();
    /* Turns the beam towards m_target by at most s_turnSpeed * dt per angle and catches the
     * target once the beam points at it. */
    void TurnToTarget(float dt);
    /* Takes m_target out of control, places it at position, facing the beam, and enters
     * STATE_PULLING. */
    void Catch(const Vector3 *position);
    /* Stores the angles of the beam's direction (the model rotation turned half a turn about y). */
    void GetBeamAngles(Angle3 *angles);
    /* Pulls m_target 20 units towards the light; within 50 units it lets the target go with a jump
     * and enters STATE_RELEASED. */
    void PullTarget();
    /* Starts the break effect of model entry 4, when there is one, and plays
     * SE_Z2049_SEARCHLIGHT. */
    void StartBreakEffect();
    /* Fades the beam's materials back in over 1.5 seconds and returns to STATE_SEARCHING. The parts
     * are shown when the timer crosses 0.666667 (part 0) or 1.0 (parts 1 and 2, and part 3 hidden),
     * but the two crossings are tested as if / else if: when one update crosses both, only part 0
     * is shown, and parts 1 and 2 stay hidden from the break. */
    void FadeIn(float dt);
    /* Returns the squared distance from point to the segment, storing the closest point and its
     * fraction along the segment. A projection at or before the start gets fraction 1, even
     * for a zero-length segment. A projection at or beyond the other end gets 0. Either output
     * may be null. */
    float GetSegmentDistance(const Vector3 *point, const Sonicteam::System::Geometry::Line *segment,
                             Vector3 *closest, float *fraction);
    /* The character info's command handler; it ignores every command. */
    void OnCommand(CharCommand &command);
    /* The model's collision callback: passes the hits to a callback that ignores them. */
    void OnCollision(ColliDetectArgs &args);
    /* The draw layer's callback: draws the cone as a triangle strip with vertex alpha, additive
     * blending and without culling, depth writes or fog. */
    void OnDraw(RednerDrawArgs &args);

    static const char *s_name;

    /* 0x030 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x038 */ GadgetModelInfo *m_model;
    /* 0x03C */ ElecSearchLightParams m_params;
    /* 0x04C */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
    /* The state of the com id's switch at the previous update in STATE_SEARCHING; a TYPE_ENEMY_ID
     * light picks its target when it changes to 1. */
    /* 0x050 */ s32 m_switchState;
    /* 0x054 */ State m_state;
    /* 0x058 */ float m_pitch; /* the beam's angles relative to the gadget (radians) */
    /* 0x05C */ float m_yaw;
    /* 0x060 */ float m_timer;
    /* 0x064 */ Vector3 m_beamEnd;
    /* 0x070 */ boost::shared_ptr<CharInfo> m_target;
    /* 0x078 */ boost::shared_ptr<Render> m_layer;
    /* Twelve pairs of a vertex near the light and one at the beam's end, around the beam, and a
     * copy of the first pair that closes the strip. */
    /* 0x080 */ RwIm3DVertex m_cone[26];
    /* 0x428 */ float m_brightness; /* scales the cone's colours; 0 while broken */
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(ElecSearchLight, 0x430);
CHECK_SIZEOF_PS2(ElecSearchLight, 0x440);

#endif
