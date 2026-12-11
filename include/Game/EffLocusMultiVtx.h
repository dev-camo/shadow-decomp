#ifndef GAME_EFFLOCUSMULTIVTX_H
#define GAME_EFFLOCUSMULTIVTX_H

#include "Game/DebugDisp.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

/* The 0x30-byte object that Test::EffLocusMultiVtx owns and draws (placeholder name; its
 * constructor is at 0x802DF0E0). Defined in Game/TestEffLocusMultiVtx.cpp. */
class UnkLocus_802DF0E0;

namespace Test {

/* Test::EffLocusMultiVtx (class name from RTTI, with Task as its only base; its task name is
 * "Eff::LocusMultiVtx"): a task that keeps the last positions of a row of points and draws a
 * fading ribbon between each pair of neighbouring points through those positions. The method
 * names are placeholders and the constructor's parameter names are inferred. */
class EffLocusMultiVtx : public Task {
  public:
    /* Creates the task under the task that fn_80046178's manager holds at m_levels[8]. Each update
     * with the flag lbl_805EE1DC clear adds a sample of the pointCount points at points
     * (transformed by matrix when it is not null) and keeps the last capacity - 1 samples; while
     * the flag is set, updates only redraw the samples already kept. The object at 0x28 keeps the
     * points and matrix addresses (0x802DF10C, 0x802DF114) and reads both on each such update
     * while the points pointer is set (0x802DEF00-0x802DEF40, matrix passed to fn_8040B67C), so
     * they must stay valid until
     * fn_802DE9DC clears that pointer; fn_802DE9DC does not clear the matrix pointer. Neither
     * count is checked: adding samples needs a positive capacity and pointCount, and the
     * allocations are not tested. color's first byte scales the alpha; the other three are the
     * vertex red, green and blue. The weapons pass a capacity of 10, their own points (two, or
     * seven for Weapon::BlackSword) and no matrix. points and matrix are pointers (null-checked at
     * 0x802DEF04 and 0x802DEF14); their const qualifiers, and the const and reference spelling of
     * color, are inferred. */
    EffLocusMultiVtx(int capacity, int pointCount, const Fn8040Vector3 *points,
                     const Fn8040Matrix34 *matrix, const UnkDebugColor_802E0E84 &color);
    virtual ~EffLocusMultiVtx();
    virtual void Update(float dt);

    /* Clears the points pointer of the object at 0x28 (0x802DE9F4), so that its update stops
     * reading the points and the matrix. From then on each update with lbl_805EE1DC clear drops
     * the oldest sample, and the task marks itself finished once none is left; while the flag is
     * set, nothing is dropped and the remaining samples are redrawn. */
    void fn_802DE9DC();
    /* Hides the ribbon: the samples are still updated but not drawn. */
    void fn_802DE9CC();
    /* Shows the ribbon again after fn_802DE9CC. */
    void fn_802DE9BC();

    /* 0x28 */ boost::scoped_ptr<UnkLocus_802DF0E0> m_locus;
};
CHECK_SIZEOF(Test::EffLocusMultiVtx, 0x30);

} // namespace Test

#endif
