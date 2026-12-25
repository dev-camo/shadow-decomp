#ifndef GAME_EFFLOCUSMULTIVTX_H
#define GAME_EFFLOCUSMULTIVTX_H

#include "Game/DebugDisp.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace Test {

/* The 0x30-byte implementation object that Test::EffLocusMultiVtx owns and draws (class name
 * inferred; constructor at USA (GUPE8P) 0x802DF0E0). Defined in Game/TestEffLocusMultiVtx.cpp. */
class EffLocusMultiVtxImpl;

/* Test::EffLocusMultiVtx (class name from RTTI, with Task as its only base; its task name is
 * "Eff::LocusMultiVtx"): a task that keeps the last positions of a row of points and draws a
 * fading ribbon between each pair of neighbouring points through those positions. The method
 * names and constructor parameter names are inferred. */
class EffLocusMultiVtx : public Task {
  public:
    /* Creates the task under the task that UnkLayerManager_80046178 holds at m_levels[8]. Each
     * update with the flag lbl_805EE1DC clear adds a sample of the pointCount points at points
     * (transformed by matrix when it is not null) and keeps the last capacity - 1 samples; while
     * the flag is set, updates only redraw the samples already kept. The implementation object
     * keeps the points and matrix addresses (0x802DF10C, 0x802DF114) and reads both on each such
     * update while the points pointer is set (0x802DEF00-0x802DEF40, matrix passed to
     * Matrix34::TransformPoint), so they must stay valid until DetachPoints clears that pointer;
     * DetachPoints does not clear the matrix pointer. Neither count is checked: adding samples
     * needs a positive capacity and pointCount, and the allocations are not tested. color's first
     * byte scales the alpha; the other three are the vertex red, green and blue. The weapons pass
     * a capacity of 10, their own points (two, or seven for Weapon::BlackSword) and no matrix.
     * points and matrix are pointers (null-checked at 0x802DEF04 and 0x802DEF14); their const
     * qualifiers, and the const and reference spelling of color, are inferred. */
    EffLocusMultiVtx(int capacity, int pointCount, const Vector3 *points, const Matrix34 *matrix,
                     const UnkDebugColor_802E0E84 &color);
    virtual ~EffLocusMultiVtx();
    virtual void Update(float dt);

    /* Clears the points pointer of the implementation object (0x802DE9F4), so that its update
     * stops reading the points and the matrix. From then on each update with lbl_805EE1DC clear
     * drops the oldest sample, and the task marks itself finished once none is left; while the
     * flag is set, nothing is dropped and the remaining samples are redrawn. */
    void DetachPoints();
    /* Hides the ribbon: the samples are still updated but not drawn. */
    void Hide();
    /* Shows the ribbon again after Hide. */
    void Show();

    /* 0x28 */ boost::scoped_ptr<EffLocusMultiVtxImpl> m_impl;
};
CHECK_SIZEOF(Test::EffLocusMultiVtx, 0x30);

} // namespace Test

#endif
