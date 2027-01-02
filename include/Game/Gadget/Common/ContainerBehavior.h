#ifndef GAME_GADGET_COMMON_CONTAINERBEHAVIOR_H
#define GAME_GADGET_COMMON_CONTAINERBEHAVIOR_H

#include "Game/System/BlockManage.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class GadgetModelInfo;
class GadgetCharCollision;

/* ContainerBehavior (class name from RTTI, with no base class): lets a container sink to the ground
 * below it, and closes the gap between the two with a collision box (see Update). The BOMB gadget
 * and the CONTAINER, HRD_CONTAINER, UNBRK_CONTAINER, WEAPON_CONTAINER and SECRET CONTAINER gadgets
 * each keep one in a shared pointer; copies of that shared pointer's functions and its control
 * block's constructor are in the BOMB gadget's file (the first at USA (GUPE8P) 0x800EED84), and the
 * five container gadgets' files each have their own local copies of the two constructors that take
 * the raw pointer (the first at 0x800F7BE0, 0x800FAC64, 0x800FC148, 0x800FDEC4 and 0x80278F04). Its
 * out-of-line functions (0x800F8D2C-0x800F95C0), vtable (0x80525560) and RTTI follow the CONTAINER
 * gadget's file in a file of their own (ContainerBehavior.cpp).
 *
 * The layout comes from the constructor (0x800F9354) and the virtual destructor (0x800F9290). The
 * names of the methods and members are inferred from what the bodies do, and so are the parameters'
 * pointer and const spellings. */
class ContainerBehavior {
  public:
    /* The place of the container and what its fall needs (name inferred). The constructor of
     * ContainerBehavior calls an out-of-line function (USA (GUPE8P) 0x800F9570) that clears all
     * eight words, so they belong together; that they are one type and that the function is its
     * default constructor is inferred. At the game's inline depth of 1 it stays out of line because
     * it calls the constructors of m_position and m_rotation: eight plain floats, or these members
     * declared in ContainerBehavior itself, are cleared in place. */
    struct FallState {
        FallState()
            : m_position(0.0f, 0.0f, 0.0f), m_rotation(0.0f, 0.0f, 0.0f), m_fallSpeed(0.0f),
              m_groundY(0.0f) {}

        /* 0x00 */ Vector3 m_position;
        /* 0x0C */ Angle3 m_rotation;
        /* Added to m_position.y by each update. ContainerBehavior sets it to -1.2. */
        /* 0x18 */ float m_fallSpeed;
        /* The height of what ProbeGround has found below the container, 0 until then. */
        /* 0x1C */ float m_groundY;
    };

    /* The bits of m_flags (name inferred). */
    enum Flag {
        /* The container has reached the ground: the next touch makes no sound. */
        FLAG_LANDED = 0x1
    };

    /* What ProbeGround finds below the container (names inferred). */
    enum Ground {
        GROUND_NONE = 0,
        GROUND_OBJECT = 1, /* a collision object that is not the land */
        GROUND_LAND = 2
    };

    /* Copies *position to the state's position, keeps model in m_model, builds m_blockCheck for the
     * position and wraps a new collision box at the state's position and rotation in
     * m_charCollision (0x800F9354; the parameter types are inferred: the BOMB gadget and the five
     * container gadgets pass their character info's position and a copy of their model pointer that
     * they destroy after the call). */
    ContainerBehavior(const Vector3 *position, boost::shared_ptr<GadgetModelInfo> model);
    /* 0x800F9290. */
    virtual ~ContainerBehavior();

    /* Copies *position to the state's position and *rotation to its rotation (0x800F8FC4 calls
     * it; the original's out-of-line copy is at 0x800EF474). */
    void SetTransform(const Vector3 *position, const Angle3 *rotation) {
        m_state.m_position = *position;
        m_state.m_rotation = *rotation;
    }
    /* Copies the state's position to *position. The original calls its out-of-line copy
     * (0x800EF448) from all six callers (0x800EF1E8, 0x800F79E0, 0x800FAA64, 0x800FC0FC,
     * 0x800FDCF8 and 0x80278CF0). */
    void GetPosition(Vector3 *position) {
        *position = m_state.m_position;
    }
    /* Moves the container to position and rotation and lets it fall from there: sets
     * m_isSearchingGround and clears m_flags (0x800F8FC4). */
    void Reset(const Vector3 *position, const Angle3 *rotation);
    /* Does nothing when m_blockCheck is set and TBlockManage::IsCheckLoading is true for it.
     * Otherwise adds m_fallSpeed to the y of the position and does not let it sink below the ground
     * (0x800F9000; it takes no dt):
     * - While m_isSearchingGround is set, calls ProbeGround for the segment from 5 above to 100
     *   below the new position. When that finds something, raises the position to the hit's height
     *   if it is below it. The land (GROUND_LAND) also ends the search, and sets FLAG_LANDED when
     *   the position, before it is raised, is less than 5 above it.
     * - Later, when the position is below m_groundY, raises it to that height and, while
     *   FLAG_LANDED is clear, sets the flag and requests SE_CN03_CONTAINER at the position.
     * Then, when m_charCollision is set, moves its collision object to the position and rotation
     * and makes it reach down to the ground: SetSize gets half the height above m_groundY as the y
     * size when that is greater than 0, and SetRangeCenter gets (0, -half that height, 0). Each of
     * these comparisons is false for a NaN. */
    void Update();
    /* Asks FindNearestHit (with COLLISION_QUERY_ALL and CULLING_GROUP_8) for the hit along the
     * segment from start to end, skipping the collision object that the model's GetCollision(0)
     * returns (the parameter spellings are inferred). Returns GROUND_NONE when the model has
     * expired, when nothing is hit, or when the result has no detail (that result is not deleted).
     * Otherwise it stores the hit point's y in *groundY, deletes the result and returns GROUND_LAND
     * when the land was hit (IsLandHit), else GROUND_OBJECT. */
    Ground ProbeGround(const Vector3 &start, const Vector3 &end, float *groundY);

    /* 0x04 */ boost::weak_ptr<GadgetModelInfo> m_model;
    /* Built for the position by the constructor (CreateBlockCheck may leave it empty); Update does
     * nothing while it is set and IsCheckLoading is true for it. */
    /* 0x0C */ boost::shared_ptr<TBlockManage::forBlockCheck> m_blockCheck;
    /* 0x14 */ boost::shared_ptr<GadgetCharCollision> m_charCollision;
    /* 0x1C */ FallState m_state;
    /* 0x3C */ u32 m_flags; /* Flag bits; the constructor and Reset clear them */
    /* The constructor and Reset set it; Update clears it when ProbeGround has found the land. */
    /* 0x40 */ bool m_isSearchingGround;
};
CHECK_SIZEOF_GC(ContainerBehavior::FallState, 0x20);
CHECK_SIZEOF_GC(ContainerBehavior, 0x44);
CHECK_SIZEOF_PS2(ContainerBehavior, 0x60);

#endif
