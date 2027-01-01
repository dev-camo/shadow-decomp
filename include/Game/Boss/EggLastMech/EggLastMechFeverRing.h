#ifndef GAME_BOSS_EGGLASTMECH_EGGLASTMECHFEVERRING_H
#define GAME_BOSS_EGGLASTMECH_EGGLASTMECHFEVERRING_H

#include "Game/Collision/CharaColliBase.h"
#include "Game/Boss/EggLastMech/EggLastMech.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/System/Render.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "rw/rpworld.h"
#include "layout_check.h"

class CharInfo;
class ColliDetectArgs;

namespace EggLastMechFeverRing {

/* The state of one ring, which the generator fills in and the ring's constructor copies (struct
 * and member names inferred; the copies of its implicit constructor and assignment are at USA
 * (GUPE8P) 0x80357B10 and 0x803586B4). It has the members of ScatteringRing's ring state up to the
 * clump. */
struct FeverRingState {
    /* 0x00 */ Vector3 position;
    /* 0x0C */ Vector3 velocity;
    /* y is the angle the ring is drawn at (Update adds to it); the generator zeroes all three. */
    /* 0x18 */ Angle3 rotation;
    /* 0x24 */ float field_0x24; /* the generator stores 0; not read here */
    /* Counted down by dt in each update that gets past the hit check; the ring finishes when it
     * is below 0 (the generator stores 9). */
    /* 0x28 */ float time;
    /* The height the ring bounces at (the generator stores 5, or 25 in
     * Stage::BossEggmanRobbo_0615). */
    /* 0x2C */ float floor;
    /* 0x30 */ RpClump *clump; /* the clump of RING.DFF, drawn at the ring's position */
};
CHECK_SIZEOF_GC(FeverRingState, 0x34);

/* EggLastMechFeverRing::EggLastMechFeverRing (class name from RTTI): one of the rings the generator
 * throws out, which flies, falls, bounces at its floor height, can be collected and finishes after
 * a while (behaviour inferred). Method names are inferred.
 *
 * The constructor sets FLAG_COLLECTABLE in m_flags, so Update tests the collision object's hits
 * from the start. After the hit check, an update that finds FLAG_BLINKING clear sets it when
 * m_param.time <= 1.5 (a NaN time never is); one that finds FLAG_BLINKING already set toggles
 * FLAG_HIDDEN instead. OnDraw draws nothing while FLAG_HIDDEN is set. */
class EggLastMechFeverRing : public Task {
  public:
    /* m_flags bits (names inferred; ScatteringRing has the same three). */
    enum Flag {
        /* Set by the constructor: Update tests the collision object's hits. */
        FLAG_COLLECTABLE = 0,
        /* Set once m_param.time <= 1.5; later updates toggle FLAG_HIDDEN. */
        FLAG_BLINKING = 1,
        /* Toggled each update while FLAG_BLINKING is set; OnDraw skips drawing while set. */
        FLAG_HIDDEN = 2
    };

    /* Builds the Task under parent, sets the task name to s_name, copies param, builds the
     * character info (CreateGadgetCharInfo with ID_RING), creates the draw layer
     * "EggLastMechFeverRing" with OnDraw as its callback and a collision sphere of radius 5 at the
     * ring's position (CreateSphere with 0x40000, CULLING_GROUP_TRIGGER, 0, an empty owner and
     * g_zeroVector), and sets FLAG_COLLECTABLE in m_flags. The reference spelling of param is
     * inferred. */
    EggLastMechFeverRing(Task *parent, const FeverRingState &param);
    /* Releases the collision object (CharaColliManager::Release) when there is one. */
    virtual ~EggLastMechFeverRing();
    /* In order, within one update:
     * - Once FLAG_COLLECTABLE is set: when the collision object exists and has hits (a list whose
     *   count at 0x4 is > 0) and IsTouched returns true, tries to play SE_SY11_GETRING
     *   (AudioManager::PlayRing), plays COMMON_EFFECT_RING_GET at the position (PlayCommonEffect;
     *   the returned weak pointer is discarded), finishes the task and returns.
     * - Toggles FLAG_HIDDEN when FLAG_BLINKING is set; otherwise sets FLAG_BLINKING when
     *   m_param.time, before this update's subtraction, is <= 1.5 (a NaN time is not).
     * - Subtracts dt from m_param.time; when it is then < 0 (a NaN time is not), finishes the task
     *   and returns.
     * - Moves the position with the horizontal velocity under a drag of 0.3 and with the vertical
     *   velocity under a gravity of 100 (IntegrateMotion twice) and stores their sum as the
     *   velocity. When the position's y is then < the floor and the velocity's y is < 0 (both false
     *   for NaN), sets the position's y to the floor, scales x and z by 1 / e^(0.9 dt) and y by
     *   -0.45.
     * - Adds 90 degrees per second times dt (in radians) to the y rotation, and moves the collision
     *   object (SetPosition) to the position when it exists. */
    virtual void Update(float dt);

    /* Gives the ring to the first player or NPC of args that takes items (GiveRing); true when
     * there was one. */
    bool IsTouched(ColliDetectArgs &args);
    /* The draw layer's callback: unless FLAG_HIDDEN is set, draws the clump at the position, turned
     * by the y rotation, when there is a clump and a sphere of radius 5 there is in the camera's
     * view. */
    void OnDraw(RednerDrawArgs &args);

    /* The class name the constructor stores in m_name. */
    static const char *s_name;

    /* 0x28 */ boost::shared_ptr<Render> m_layer;
    /* 0x30 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x38 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x40 */ FeverRingState m_param;
    /* 0x74 */ BitSet32 m_flags; /* Flag bits (hides Task::m_flags) */
};
CHECK_SIZEOF_GC(EggLastMechFeverRing, 0x78);
CHECK_SIZEOF_PS2(EggLastMechFeverRing, 0x90);

/* EggLastMechFeverRing::EggLastMechFeverRingGenerator (class name from RTTI): throws out three
 * waves of m_params.ringCount rings from one position (behaviour inferred). During a wave each
 * frame subtracts its time from m_interval. Only when m_interval falls below zero does the frame
 * throw rings: one, plus one for each further 0.03 seconds of overshoot, and m_interval restarts
 * at 0.03 with the rest of the overshoot dropped. The first wave starts at once. After a wave's
 * last ring the next one waits 0.3 seconds (m_delay); the frame that ends the wait plays the
 * wave's sound and throws rings only if m_interval also falls below zero in it. The generator
 * finishes after the third wave. */
class EggLastMechFeverRingGenerator : public Task {
  public:
    /* Builds the Task under parent, copies params (a count that is not positive becomes 10), sets
     * the task name and starts the first wave at once, with its sound. The reference spelling of
     * params is inferred. */
    EggLastMechFeverRingGenerator(Task *parent, const EggLastMechFeverRingParams &params);
    virtual ~EggLastMechFeverRingGenerator() {}
    /* Waits until m_delay has run out; then plays SE_SY12_LOSTRINGS at the position once per wave
     * (AudioManager::Play), throws one ring for each 0.03 seconds that have passed (at least one
     * when m_interval runs out in this update), up to the rings left in the wave. When the wave is
     * empty, starts the next one after 0.3 seconds, or finishes the task after the third. */
    virtual void Update(float dt);

    /* Creates one ring under the Gadget root at the position, thrown in a random direction with a
     * random upward and outward speed. */
    void ThrowRing();

    /* 0x28 */ EggLastMechFeverRingParams m_params;
    /* 0x38 */ int m_ringsLeft;  /* the rings still to throw in this wave */
    /* 0x3C */ float m_interval; /* the time to the next ring */
    /* 0x40 */ int m_wavesLeft;  /* the waves left, this one included */
    /* 0x44 */ float m_delay;    /* the wait before the wave starts */
    /* 0x48 */ bool m_playSound; /* set when the wave's sound is still to play */
};
CHECK_SIZEOF_GC(EggLastMechFeverRingGenerator, 0x50);
CHECK_SIZEOF_PS2(EggLastMechFeverRingGenerator, 0x70);

} // namespace EggLastMechFeverRing

#endif
