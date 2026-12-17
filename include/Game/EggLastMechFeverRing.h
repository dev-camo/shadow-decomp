#ifndef GAME_EGGLASTMECHFEVERRING_H
#define GAME_EGGLASTMECHFEVERRING_H

#include "Game/CharaColliBase.h"
#include "Game/EggLastMech.h"
#include "Game/GadgetCharInfo.h"
#include "Game/Render.h"
#include "Game/Task.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "rw/rpworld.h"
#include "layout_check.h"

class CharInfo;
class ColliDetectArgs;

namespace EggLastMechFeverRing {

/* The state of one ring, which the generator fills in and the ring's constructor copies
 * (placeholder name; constructor 0x80357B10, assignment 0x803586B4). It has the members of
 * ScatteringRing's ring state up to the clump. */
struct UnkRingParams_80357B10 {
    UnkRingParams_80357B10() : rotation(0.0f, 0.0f, 0.0f) {}

    /* 0x00 */ Fn8040Vector3 position;
    /* 0x0C */ Fn8040Vector3 velocity;
    /* y is the angle the ring is drawn at (Update adds to it); the generator zeroes all three. */
    /* 0x18 */ UnkRotation3 rotation;
    /* 0x24 */ float field_0x24; /* the generator stores 0; not read here */
    /* Counted down by dt in each update that gets past the hit check; the ring finishes when it
     * is below 0 (the generator stores 9). */
    /* 0x28 */ float time;
    /* The height the ring bounces at (the generator stores 5, or 25 when lbl_8057D6A0's word at
     * 0xAC is 0x28). */
    /* 0x2C */ float floor;
    /* 0x30 */ RpClump *clump; /* the clump of resource 0x7C, drawn at the ring's position */
};
CHECK_SIZEOF(UnkRingParams_80357B10, 0x34);

/* EggLastMechFeverRing::EggLastMechFeverRing (class name from RTTI): one of the rings the
 * generator throws out, which flies, falls, bounces at its floor height, can be collected and
 * finishes after a while (behaviour inferred). Method names marked "(name inferred)" are not
 * original.
 *
 * The constructor sets bit 0 of m_flags, so Update tests the probe's hits from the start. After
 * the hit check, an update that finds bit 1 clear sets it when m_param.time <= 1.5 (a NaN time
 * never is); one that finds bit 1 already set toggles bit 2 instead. OnDraw draws nothing while
 * bit 2 is set. */
class EggLastMechFeverRing : public Task {
  public:
    /* Builds the Task under parent, sets the task name to s_name, copies param, builds the
     * character info (fn_8015CD90(0x26, 4)), creates the draw layer "EggLastMechFeverRing" with
     * OnDraw as its callback and a probe sphere of radius 5 at the ring's position (fn_800C7EA8
     * with 0x40000, 0xA, 0, an empty owner and lbl_805E07A0), and sets bit 0 of m_flags. The
     * reference spelling of param is inferred. */
    EggLastMechFeverRing(Task *parent, const UnkRingParams_80357B10 &param);
    /* Releases the probe (fn_800C78B0) when there is one. */
    virtual ~EggLastMechFeverRing();
    /* In order, within one update:
     * - Once bit 0 of m_flags is set: when the probe exists and has hits (a list whose count at 0x4
     *   is > 0) and IsTouched returns true, tries to play sound 0xE00B (fn_801D5300), passes the
     *   position and 0x8A to fn_8015D794 (an effect, inferred; the returned weak pointer is
     *   discarded), sets Task flag 0x01 and returns.
     * - Toggles bit 2 when bit 1 is set; otherwise sets bit 1 when m_param.time, before this
     *   update's subtraction, is <= 1.5 (a NaN time is not).
     * - Subtracts dt from m_param.time; when it is then < 0 (a NaN time is not), sets Task flag
     *   0x01 and returns.
     * - Moves the position with the horizontal velocity under a drag of 0.3 and with the vertical
     *   velocity under a gravity of 100 (fn_804103E8 twice) and stores their sum as the velocity.
     *   When the position's y is then < the floor and the velocity's y is < 0 (both false for
     *   NaN), sets the position's y to the floor, scales x and z by 1 / e^(0.9 dt) and y by -0.45.
     * - Adds 90 degrees per second times dt (in radians) to the y rotation, and moves the probe
     *   (SetPosition) to the position when it exists. */
    virtual void Update(float dt);

    /* Passes args to fn_8015B004 with the hit callback; true when the callback ran for a
     * character info whose fn_80078B2C (tested by fn_8015B004) and fn_80078B34 both returned
     * true (name inferred). */
    bool IsTouched(ColliDetectArgs &args);
    /* The draw layer's callback: unless bit 2 of m_flags is set, draws the clump at the position,
     * turned by the y rotation, when there is a clump and a sphere of radius 5 there is in the
     * camera's view (name inferred). */
    void OnDraw(RednerDrawArgs &args);

    /* The class name the constructor stores in m_name (name inferred). */
    static const char *s_name;

    /* 0x28 */ boost::shared_ptr<Render> m_layer;
    /* 0x30 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* 0x38 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x40 */ UnkRingParams_80357B10 m_param;
    /* 0x74 */ UnkBitFlagWord<u32> m_flags; /* hides Task::m_flags */
};
CHECK_SIZEOF(EggLastMechFeverRing, 0x78);

/* EggLastMechFeverRing::EggLastMechFeverRingGenerator (class name from RTTI): throws out three
 * waves of m_params.field_0xC rings from one position (behaviour inferred). During a wave each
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
    EggLastMechFeverRingGenerator(Task *parent, const UnkParams_803577D4 &params);
    virtual ~EggLastMechFeverRingGenerator() {}
    /* Waits until m_delay has run out; then plays sound 0xE00C at the position once per wave
     * (fn_801D54F4), throws one ring for each 0.03 seconds that have passed (at least one when
     * m_interval runs out in this update), up to the rings left in the wave. When the wave is
     * empty, starts the next one after 0.3 seconds, or sets Task flag 0x01 after the third. */
    virtual void Update(float dt);

    /* Creates one ring under task layer 11 at the position, thrown in a random direction with a
     * random upward and outward speed (name inferred). */
    void ThrowRing();

    /* 0x28 */ UnkParams_803577D4 m_params;
    /* 0x38 */ int m_ringsLeft;  /* the rings still to throw in this wave */
    /* 0x3C */ float m_interval; /* the time to the next ring */
    /* 0x40 */ int m_wavesLeft;  /* the waves left, this one included */
    /* 0x44 */ float m_delay;    /* the wait before the wave starts */
    /* 0x48 */ bool m_playSound; /* set when the wave's sound is still to play */
};
CHECK_SIZEOF(EggLastMechFeverRingGenerator, 0x50);

} // namespace EggLastMechFeverRing

#endif
