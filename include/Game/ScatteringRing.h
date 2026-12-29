#ifndef GAME_SCATTERINGRING_H
#define GAME_SCATTERINGRING_H

#include "Game/CharaColliBase.h"
#include "Game/GadgetCharInfo.h"
#include "Game/Target.h"
#include "Game/Task.h"
#include "Game/BitSet.h"
#include "Game/Render.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "rw/rpworld.h"
#include "layout_check.h"

class CharCommand;
class ColliDetectArgs;

/* The five constants at the start of ScatteringRing.cpp's .sdata2 (placeholder names). Code
 * elsewhere reads them by address, for example: the constructor at 0x80357B24 stores lbl_805F3CA8
 * (10) in place of a record count that is not positive; 0x80357BF4 stores lbl_805F3CB0 (5) to its
 * stack frame before the same draw calls as ScatteringRing::OnDraw, where OnDraw stores its sphere
 * radius; 0x80357D04 sets its FLAG_BLINKING when its float at 0x68 is <= lbl_805F3CB8 (1.5), and
 * adds lbl_805F3CAC (1.5) times lbl_805F3CB4 (60) times its float argument, converted from degrees
 * to radians, to its float at 0x5C. This file uses lbl_805F3CA8, lbl_805F3CB0 and lbl_805F3CB8 in
 * the same positions (Create's count, OnDraw's radius, Update's test for FLAG_BLINKING). */
extern const s32 lbl_805F3CA8;
extern const float lbl_805F3CAC;
extern const float lbl_805F3CB0;
extern const float lbl_805F3CB4;
extern const float lbl_805F3CB8;

namespace ScatteringRing {

/* What ScatteringRing::Create scatters the rings from (placeholder name; the record has an empty
 * out-of-line constructor at 0x800B7E40, which the callers at 0x800B7E1C and 0x8033E8F0 call
 * before they store the position and the count). Only the members Create reads are declared; the
 * full size of the record is not known. */
struct UnkScatterRecord_800B7E40 {
    /* 0x00 */ Vector3 position;
    /* 0x0C */ s32 num; /* the number of rings; 10 when it is not positive */
};
/* The size of the mapped view only; the full record may be larger. */
CHECK_SIZEOF(UnkScatterRecord_800B7E40, 0x10);

/* The state of one scattered ring, which Create fills in and the constructor copies (placeholder
 * name; the copies of its implicit constructor and assignment are at 0x8011B170 and 0x8011B0F0,
 * USA (GUPE8P)). */
struct UnkRingParams_8011B170 {
    /* 0x00 */ Vector3 position;
    /* Added to the position in each update that gets past the hit and time checks (see Update). */
    /* 0x0C */ Vector3 velocity;
    /* y is the angle the ring is drawn at (Update adds to it); Create zeroes all three components
     * and OnCommand passes a copy of all three to CreateVacuumRing. */
    /* 0x18 */ Angle3 rotation;
    /* 0x24 */ float field_0x24; /* Create stores 0; not read here */
    /* Once FLAG_COLLECTABLE is set, counted down by dt in each update that gets past the hit check;
     * the ring finishes when it is <= 0 (Create stores 5). */
    /* 0x28 */ float time;
    /* 5 plus GetGroundHeight's result under the ring, so 5 when the downward test finds no
     * qualifying hit and GetGroundHeight returns 0 (Create stores 6). */
    /* 0x2C */ float floor;
    /* 0x30 */ RpClump *clump; /* the clump of RING.DFF, drawn at the ring's position */
    /* Passed to CreateVacuumRing as its last argument by OnCommand, and GiveRing passes the
     * character info to AddScore only when it is true. */
    /* 0x34 */ bool field_0x34;
};
CHECK_SIZEOF(UnkRingParams_8011B170, 0x38);

/* ScatteringRing::ScatteringRing (class name from RTTI): a ring that Create throws out with others
 * in a circle, which falls, bounces on the ground under it, can be collected and finishes after a
 * while (behaviour inferred). Method names marked "(name inferred)" are not original.
 *
 * FLAG_COLLECTABLE is set when the ring first bounces; from then on Update tests the probe's hits
 * and counts m_param.time down (OnCommand does not test it). Update tests m_param.time against 1.5
 * before it subtracts dt. After the hit check, an update that finds FLAG_BLINKING clear sets it
 * when m_param.time <= 1.5 (a NaN time never is); one that finds FLAG_BLINKING already set toggles
 * FLAG_HIDDEN instead. OnDraw draws nothing while FLAG_HIDDEN is set. The constructor clears all
 * bits. */
class ScatteringRing : public Task {
  public:
    /* m_flags bits (names inferred; EggLastMechFeverRing has the same three). */
    enum Flag {
        /* Set at the first bounce: Update tests the probe's hits and counts m_param.time down. */
        FLAG_COLLECTABLE = 0,
        /* Set once m_param.time <= 1.5; later updates toggle FLAG_HIDDEN. */
        FLAG_BLINKING = 1,
        /* Toggled each update while FLAG_BLINKING is set; OnDraw skips drawing while set. */
        FLAG_HIDDEN = 2
    };

    /* Builds the Task under parent, sets the task name to s_name, copies param, builds the
     * character info (CreateGadgetCharInfo with ID_RING) and gives it a new command unit whose
     * handler is OnCommand (when that allocation fails, the handler is stored through the null
     * pointer), creates the draw layer "ScatteringRing" with OnDraw as its callback, a probe sphere
     * of radius 5 at the ring's position (CreateSphere with 0x40000, CULLING_GROUP_TRIGGER, 0, an
     * empty owner and g_zeroVector) and a Target for the character info (Target::Create with
     * 0x180), clears the flags and sets m_time to 10. The reference spelling of param is
     * inferred. */
    ScatteringRing(Task *parent, const UnkRingParams_8011B170 &param);
    /* Releases the Target (Target::Release) and, when there is one, the probe
     * (CharaColliManager::Release). */
    virtual ~ScatteringRing();
    /* In order, within one update:
     * - Once FLAG_COLLECTABLE is set: when the probe exists and has hits (a list whose count at 0x4
     *   is > 0) and IsTouched returns true, tries to play SE_SY11_GETRING (AudioManager::PlayRing),
     *   plays the common effect 0x8A at the position (PlayCommonEffect; the returned weak pointer
     *   is discarded), finishes the task and returns.
     * - Toggles FLAG_HIDDEN when FLAG_BLINKING is set; otherwise sets FLAG_BLINKING when
     *   m_param.time, before this update's subtraction, is <= 1.5 (a NaN time is not).
     * - Once FLAG_COLLECTABLE is set, subtracts dt from m_param.time; when it is then <= 0 (a NaN
     *   time is not), finishes the task and returns.
     * - Subtracts dt from m_time; when it is then <= 0 (a NaN time is not), finishes the task and
     *   returns.
     * - Sets m_param.floor to 5 plus GetGroundHeight of the position (0 without a qualifying hit),
     *   damps the velocity, pulls its y down and adds it to the position (Vector3::Add). When the
     *   position's y is then < the floor and the velocity's y is < 0 (both false for NaN), sets the
     *   position's y to the floor, slows x and z, reverses y (bouncing back slightly faster) and
     *   sets FLAG_COLLECTABLE.
     * - Adds 1.5 degrees (in radians, not scaled by dt) to the y rotation, and moves the probe
     *   (SetPosition) and the Target (Target::SetPosition) to the position when they exist. */
    virtual void Update(float dt);

    /* Creates record.num rings (10 when it is not positive) under the Gadget root, at the record's
     * position. They share the clump of RING.DFF; ring i moves off with the velocity
     * (0, 5.109375, 1.15625) turned about the y axis by a random angle plus (i + 1) times 360
     * degrees divided by the count. Each gets time 5, floor 6, field_0x24 0 and arg1 as field_0x34;
     * a ring is constructed only when its allocation succeeds. Then requests SE_SY12_LOSTRINGS
     * (AudioManager::Play with 0 and 0), whose result is not used (behaviour inferred). The name,
     * the reference spelling of record, the bool type of arg1 (stored as a byte) and the void
     * return (neither caller uses r3) are inferred: the callers pass the address of a local record
     * and 0 or 1, and non-const record keeps the load of record.num after the stores that
     * initialize the local speed vector (USA (GUPE8P) 0x8011B26C-0x8011B284; a const reference
     * hoists record.num ahead of those stores). */
    static void Create(UnkScatterRecord_800B7E40 &record, bool arg1);

    /* Tests a segment from the position 10000 units straight down against the land (FindHits with
     * COLLISION_QUERY_LAND) and returns the y of the hit point of the first result in the returned
     * list that has a range and a detail; 0 when there is no list or no such result. Deletes the
     * list either way (name inferred; the function does not use the object it is called on; the
     * reference spelling is inferred). */
    float GetGroundHeight(const Vector3 &position);
    /* Gives the ring to the first player or NPC of args that takes items (GiveRing) and returns
     * whether there was one (name inferred). */
    bool IsTouched(ColliDetectArgs &args);
    /* The character info's command handler: for a VacuumCommand it passes the command, the
     * position, a copy of the rotation and field_0x34 to CreateVacuumRing, finishes the task and
     * marks the command as received; other commands are ignored (name inferred). */
    void OnCommand(CharCommand &command);
    /* The draw layer's callback: unless FLAG_HIDDEN is set, draws the clump at the position, turned
     * by the y rotation, when there is a clump and a sphere of radius 5 there is in the camera's
     * view (name inferred). */
    void OnDraw(RednerDrawArgs &args);

    /* The class name the constructor stores in m_name (name inferred). */
    static const char *s_name;

    /* 0x28 */ boost::shared_ptr<Render> m_layer;
    /* 0x30 */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_probe;
    /* 0x38 */ boost::shared_ptr<Target> m_target;
    /* 0x40 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x48 */ UnkRingParams_8011B170 m_param;
    /* 0x80 */ float m_time;     /* the time left before the ring finishes in any case */
    /* 0x84 */ BitSet32 m_flags; /* Flag bits (hides Task::m_flags) */
};
CHECK_SIZEOF(ScatteringRing, 0x88);

} // namespace ScatteringRing

#endif
