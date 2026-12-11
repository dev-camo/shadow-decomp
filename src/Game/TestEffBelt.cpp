#include "Game/TestEffBelt.h"
#include "Game/PlayerBase.h"
#include "Game/SharedConstants.h"
#include "Game/UnkLayer_8004DFB0.h"
#include "Game/fn_8007A34C.h"
#include "Game/fn_8040C874.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_array.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"

/* Passes object and value on to fn_803563D0 (behaviour from its body). Nothing in the game calls
 * it; only its place at the end of this file's code ties it to the file, and the parameter types
 * are those of fn_803563D0's declaration. */
extern "C" void fn_802DE99C(UnkPlayerRecord_800A2FC8 *object, float value) {
    fn_803563D0(object, value);
}

namespace Test {

/* One point of a belt (placeholder name). */
struct UnkEffBeltPoint_802DE998 {
    /* 0x00 */ Fn8040Vector3 position;
    /* The vector from the position to the first vertex of the point's cross section; its length
     * is the belt's width, or 0 when the section collapses (see AddPoint). */
    /* 0x0C */ Fn8040Vector3 offset;
    /* The quaternion that turns offset from one vertex of the cross section to the next. */
    /* 0x18 */ Fn8040Vector4 rotation;
    /* The vertex alpha, set by UpdateFade to a value from 0 to 255; uninitialized until UpdateFade
     * first writes it (Push leaves it as it was). Draw converts it to a 32-bit integer and stores
     * the low byte. */
    /* 0x28 */ float alpha;
};
CHECK_SIZEOF(UnkEffBeltPoint_802DE998, 0x2C);

/* A ring buffer of the last capacity - 1 points (placeholder name). */
class UnkEffBeltPoints_802DE8EC {
  public:
    /* Allocates capacity slots, one more than the points it keeps. Push and Get index the array
     * without checks, so adding a point needs a positive capacity; the allocation is not tested. */
    UnkEffBeltPoints_802DE8EC(int capacity);
    ~UnkEffBeltPoints_802DE8EC();

    /* Returns the point added age additions ago (0 is the newest), or null when age is not
     * below the point count (name inferred). A negative age is not checked: it indexes past the
     * newest point and reaches beyond the buffer when -age exceeds capacity - 1 - m_head. */
    UnkEffBeltPoint_802DE998 *Get(int age);
    /* Makes the oldest slot the newest point and stores the three values in it; the point count
     * stops at capacity - 1 (name inferred). */
    void Push(const Fn8040Vector3 &position, const Fn8040Vector3 &offset,
              const Fn8040Vector4 &rotation);
    /* Returns the number of points (name inferred). */
    int GetCount() const {
        return m_count;
    }

    /* 0x00 */ boost::scoped_array<UnkEffBeltPoint_802DE998> m_points;
    /* The index of the newest point. */
    /* 0x04 */ int m_head;
    /* 0x08 */ int m_count;
    /* 0x0C */ int m_capacity;
};
CHECK_SIZEOF(UnkEffBeltPoints_802DE8EC, 0x10);

class UnkEffBeltObject_802DE6E8 {
  public:
    UnkEffBeltObject_802DE6E8(const boost::weak_ptr<Player::PlayerBase> &player, int pointCount,
                              const UnkDebugColor_802E0E84 &color, float width);
    UnkEffBeltObject_802DE6E8(int pointCount, const UnkDebugColor_802E0E84 &color, float width);
    ~UnkEffBeltObject_802DE6E8();

    /* Adds a point at position. Its cross section is perpendicular to the direction from position
     * to the previous point ((0, 0, -1) for the first point), and its offset points along
     * (0, 1, 0) turned into that plane, scaled to m_width (name inferred). The offset is the zero
     * vector and the cross section collapses to the point when that direction is zero (position
     * repeats the previous point) or parallel to (0, 1, 0): the cross products are then zero, and
     * fn_8040CEE8 also returns the zero vector for one shorter than 1e-6. */
    void AddPoint(const Fn8040Vector3 &position);
    /* Updates m_visible from the player, lowers the colour's first byte by 8 per call after Stop,
     * and sets the alpha of each point: 0 for the newest, the first byte for the others, then a
     * ramp over the oldest ones. Returns false once the first byte is 0, before setting any alpha
     * (name inferred). The ramp walks back from the oldest point and stores 0, 32, 64, ... while
     * the value does not exceed the first byte; the first value above it is never stored, so the
     * ramp covers at most 8 points. It can reach the newest point and overwrite its 0: with two
     * points and a first byte of 255 it writes 0 to age 1 and 32 to age 0. With fewer points than
     * it covers, it goes on to negative ages, which Get does not check. */
    bool UpdateFade();
    /* Draws the belt as one triangle strip per pair of neighbouring points, with source-alpha
     * plus one blending, no culling, vertex alpha and no fog, and restores those five render states
     * afterwards (name inferred). It also sets the texture raster to null and does not restore it.
     * When m_visible is set and there are two or more points, it reads the alpha of every point,
     * the newest included. EffBelt::Update calls it even when lbl_805EE1DC skips UpdateFade or
     * UpdateFade returns early, so those alphas must already hold values from 0 to 255: a slot
     * added since the last UpdateFade keeps whatever alpha it had. */
    void Draw();
    /* Starts the fade-out (name inferred). Matching workaround: an inline member, because
     * EffBelt::Stop calls scoped_ptr's operator-> out of line (USA (GUPE8P) 0x802DDCA4, copy at
     * 0x802DDCC0). This compiler does that only when the arrow's object is an inline call that is
     * the whole statement; m_impl->m_stopping = true inlines it. Revisit if another build shows
     * this class's Stop out of line. */
    void Stop() {
        m_stopping = true;
    }

    /* 0x00 */ boost::weak_ptr<Player::PlayerBase> m_player;
    /* The vertex colour. The first byte limits the alpha (see UpdateFade); the other three are
     * the red, green and blue of every vertex. */
    /* 0x08 */ UnkDebugColor_802E0E84 m_color;
    /* 0x0C */ float m_width;
    /* 0x10 */ UnkEffBeltPoints_802DE8EC m_points;
    /* Set by Stop: the colour fades out. */
    /* 0x20 */ bool m_stopping;
    /* 0x21 */ bool m_visible;
};
CHECK_SIZEOF(UnkEffBeltObject_802DE6E8, 0x24);

UnkEffBeltPoints_802DE8EC::UnkEffBeltPoints_802DE8EC(int capacity)
    : m_head(0), m_count(0), m_capacity(capacity) {
    m_points.reset(new UnkEffBeltPoint_802DE998[capacity]);
}

UnkEffBeltPoints_802DE8EC::~UnkEffBeltPoints_802DE8EC() {}

void UnkEffBeltPoints_802DE8EC::Push(const Fn8040Vector3 &position, const Fn8040Vector3 &offset,
                                     const Fn8040Vector4 &rotation) {
    m_head++;
    if (m_head >= m_capacity) {
        m_head = 0;
    }
    m_count++;
    if (m_count >= m_capacity) {
        m_count = m_capacity - 1;
    }
    UnkEffBeltPoint_802DE998 &point = m_points[m_head];
    point.position = position;
    point.offset = offset;
    fn_8007A34C(&point.rotation, rotation);
}

UnkEffBeltPoint_802DE998 *UnkEffBeltPoints_802DE8EC::Get(int age) {
    if (age >= m_count) {
        return 0;
    }
    int index = m_head - age;
    if (index < 0) {
        index += m_capacity;
    }
    return &m_points[index];
}

UnkEffBeltObject_802DE6E8::UnkEffBeltObject_802DE6E8(
    const boost::weak_ptr<Player::PlayerBase> &player, int pointCount,
    const UnkDebugColor_802E0E84 &color, float width)
    : m_player(player), m_color(color), m_width(width), m_points(pointCount), m_stopping(false),
      m_visible(true) {}

UnkEffBeltObject_802DE6E8::UnkEffBeltObject_802DE6E8(int pointCount,
                                                     const UnkDebugColor_802E0E84 &color,
                                                     float width)
    : m_color(color), m_width(width), m_points(pointCount), m_stopping(false), m_visible(true) {}

/* Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T>
 * out of line (USA (GUPE8P) 0x802DDDF8, called by scoped_ptr's destructor at 0x802DDDCC) and
 * emits this destructor at its definition; with the stock GC/2.7 compiler and -inline noauto
 * that needs auto_inline here. A tooling constraint, not a claim about the original source;
 * revisit if another compiler build reproduces this without the pragma. The destructor is
 * defined out of line, as a global symbol: an inline definition would be emitted at its first
 * use, after checked_delete, away from the original's position. */
#pragma auto_inline on
UnkEffBeltObject_802DE6E8::~UnkEffBeltObject_802DE6E8() {}
#pragma auto_inline reset

void UnkEffBeltObject_802DE6E8::AddPoint(const Fn8040Vector3 &position) {
    Fn8040Vector3 direction;
    const UnkEffBeltPoint_802DE998 *previous = m_points.Get(0);
    if (previous != 0) {
        direction = fn_8040CEE8(previous->position - position);
    } else {
        direction = Fn8040Vector3(0.0f, 0.0f, -1.0f);
    }
    Fn8040Vector4 rotation;
    fn_801B1DD4(&rotation, fn_8040C874(&direction, 36.0f * (lbl_805FAD38 / 180.0f)));

    Fn8040Vector3 offset(0.0f, 1.0f, 0.0f);
    Fn8040Vector3 side;
    side = fn_8040CFB8(offset, direction);
    offset = fn_8040CFB8(direction, side);
    offset = fn_8040CEE8(offset) * m_width;
    m_points.Push(position, offset, rotation);
}

bool UnkEffBeltObject_802DE6E8::UpdateFade() {
    if (!m_player.expired()) {
        boost::shared_ptr<Player::PlayerBase> player = m_player.lock();
        m_visible = !player->fn_80073A20();
    }
    if (m_stopping) {
        UnkDebugColor_802E0E84 step(8, 0, 0, 0);
        fn_8040D254(&m_color, step);
    }
    if (m_color.field_0x0 == 0) {
        return false;
    }
    int count = m_points.GetCount();
    if (count == 0) {
        return true;
    }
    int alpha = m_color.field_0x0;
    UnkEffBeltPoint_802DE998 *point = m_points.Get(0);
    point->alpha = 0.0f;
    int age;
    for (age = 1; age < count; age++) {
        point = m_points.Get(age);
        point->alpha = alpha;
    }
    int rampAlpha = 0;
    for (age = count - 1; age >= count - 9; age--) {
        point = m_points.Get(age);
        point->alpha = rampAlpha;
        rampAlpha += 32;
        if (rampAlpha > m_color.field_0x0) {
            break;
        }
    }
    return true;
}

void UnkEffBeltObject_802DE6E8::Draw() {
    const UnkEffBeltPoint_802DE998 *point = m_points.Get(0);
    const UnkEffBeltPoint_802DE998 *next;
    int age = 1;
    next = m_points.Get(age);
    if (m_visible && next != 0) {
        int srcBlend;
        int destBlend;
        int cullMode;
        int vertexAlphaEnable;
        int fogEnable;
        RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
        RwRenderStateGet(rwRENDERSTATEDESTBLEND, &destBlend);
        RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
        RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &vertexAlphaEnable);
        RwRenderStateGet(rwRENDERSTATEFOGENABLE, &fogEnable);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDONE);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);

        /* Two cross sections of 11 vertices each, interleaved for the strip; ten 36 degree turns
         * bring the last vertex of a section back to the first, up to rounding. */
        RwIm3DVertex vertices[22];
        {
            /* The newest point's section uses the turn and the offset of the point before it. */
            Fn8040Matrix34 turn(fn_8040B228(&next->rotation));
            Fn8040Vector3 offset(next->offset);
            for (int i = 0; i <= 10; i++) {
                RwIm3DVertexSetRGBA(&vertices[i * 2], m_color.field_0x1, m_color.field_0x2,
                                    m_color.field_0x3, point->alpha);
                RwIm3DVertexSetPos(&vertices[i * 2], point->position.x + offset.x,
                                   point->position.y + offset.y, point->position.z + offset.z);
                offset = turn * offset;
            }
        }
        int side = 0;
        while (next != 0) {
            Fn8040Matrix34 turn(fn_8040B228(&next->rotation));
            Fn8040Vector3 offset(next->offset);
            side ^= 1;
            for (int i = 0; i <= 10; i++) {
                RwIm3DVertexSetRGBA(&vertices[side + i * 2], m_color.field_0x1, m_color.field_0x2,
                                    m_color.field_0x3, next->alpha);
                RwIm3DVertexSetPos(&vertices[side + i * 2], next->position.x + offset.x,
                                   next->position.y + offset.y, next->position.z + offset.z);
                offset = turn * offset;
            }
            if (fn_8049A82C(vertices, 22, NULL, rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA) != NULL) {
                fn_8049AAF8(rwPRIMTYPETRISTRIP);
            }
            age++;
            next = m_points.Get(age);
        }
        fn_8049A90C();

        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)fogEnable);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)vertexAlphaEnable);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)cullMode);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)srcBlend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)destBlend);
    }
}

EffBelt::EffBelt(const boost::weak_ptr<Player::PlayerBase> &player, int pointCount,
                 const UnkDebugColor_802E0E84 &color, float width)
    : Task(fn_80046178()->m_levels[8]),
      m_impl(new UnkEffBeltObject_802DE6E8(player, pointCount, color, width)) {
    m_name = "Eff::Belt";
    m_flags |= 0x100;
}

EffBelt::EffBelt(int pointCount, const UnkDebugColor_802E0E84 &color, float width)
    : Task(fn_80046178()->m_levels[8]),
      m_impl(new UnkEffBeltObject_802DE6E8(pointCount, color, width)) {
    m_name = "Eff::Belt";
    m_flags |= 0x100;
}

EffBelt::~EffBelt() {}

void EffBelt::Update(float) {
    if (!lbl_805EE1DC) {
        if (!m_impl->UpdateFade()) {
            m_flags |= 1;
        }
    }
    m_impl->Draw();
}

void EffBelt::AddPoint(const Fn8040Vector3 &position) {
    m_impl->AddPoint(position);
}

void EffBelt::Stop() {
    m_impl->Stop();
}

} // namespace Test
