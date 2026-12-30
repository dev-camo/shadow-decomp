#include "Game/TestEffBelt.h"
#include "Game/PlayerBase.h"
#include "Game/SharedConstants.h"
#include "Game/Render.h"
#include "Game/Geometry.h"
#include "boost/scoped_array.hpp"
#include "boost/shared_ptr.hpp"
#include "rw/rwcore.h"
#include <cstdint>

/* Only its place at the end of this file's code ties it to the file; the parameter types are
 * those of AddShadow's GroundRecord overload. */
void fn_802DE99C(GroundRecord *object, float value) {
    AddShadow(object, value);
}

namespace Test {

/* One point of a belt (struct name inferred). */
struct EffBeltPoint {
    /* 0x00 */ Vector3 position;
    /* The vector from the position to the first vertex of the point's cross section; its length
     * is the belt's width, or 0 when the section collapses (see AddPoint). */
    /* 0x0C */ Vector3 offset;
    /* The quaternion that turns offset from one vertex of the cross section to the next. */
    /* 0x18 */ Quat rotation;
    /* The vertex alpha, set by UpdateFade to a value from 0 to 255; uninitialized until UpdateFade
     * first writes it (Push leaves it as it was). Draw converts it to a 32-bit integer and stores
     * the low byte. */
    /* 0x28 */ float alpha;
};
CHECK_SIZEOF(EffBeltPoint, 0x2C);

/* A ring buffer of the last capacity - 1 points (class name inferred). */
class EffBeltPoints {
  public:
    /* Allocates capacity slots, one more than the points it keeps. Push and Get index the array
     * without checks, so adding a point needs a positive capacity; the allocation is not tested. */
    EffBeltPoints(int capacity);
    ~EffBeltPoints();

    /* Returns the point added age additions ago (0 is the newest), or null when age is not
     * below the point count (name inferred). A negative age is not checked: it indexes past the
     * newest point and reaches beyond the buffer when -age exceeds capacity - 1 - m_head. */
    EffBeltPoint *Get(int age);
    /* Makes the oldest slot the newest point and stores the three values in it; the point count
     * stops at capacity - 1 (name inferred). */
    void Push(const Vector3 &position, const Vector3 &offset, const Quat &rotation);
    /* Returns the number of points (name inferred). */
    int GetCount() const {
        return m_count;
    }

    /* 0x00 */ boost::scoped_array<EffBeltPoint> m_points;
    /* The index of the newest point. */
    /* 0x04 */ int m_head;
    /* 0x08 */ int m_count;
    /* 0x0C */ int m_capacity;
};
CHECK_SIZEOF(EffBeltPoints, 0x10);

class EffBeltImpl {
  public:
    EffBeltImpl(const boost::weak_ptr<Player::PlayerBase> &player, int pointCount,
                const ColorARGB &color, float width);
    EffBeltImpl(int pointCount, const ColorARGB &color, float width);
    ~EffBeltImpl();

    /* Adds a point at position. Its cross section is perpendicular to the direction from position
     * to the previous point ((0, 0, -1) for the first point), and its offset points along
     * (0, 1, 0) turned into that plane, scaled to m_width (name inferred). The offset is the zero
     * vector and the cross section collapses to the point when that direction is zero (position
     * repeats the previous point) or parallel to (0, 1, 0): the cross products are then zero, and
     * Vector3::Normalized also returns the zero vector for one shorter than 1e-6. */
    void AddPoint(const Vector3 &position);
    /* Updates m_visible from the player, lowers the colour's alpha by 8 per call after Stop, and
     * sets the alpha of each point: 0 for the newest, the colour's alpha for the others, then a
     * ramp over the oldest ones. Returns false once the colour's alpha is 0, before setting that of
     * any point (name inferred). The ramp walks back from the oldest point and stores 0, 32, 64,
     * ... while the value does not exceed the colour's alpha; the first value above it is never
     * stored, so the ramp covers at most 8 points. It can reach the newest point and overwrite its
     * 0: with two points and an alpha of 255 it writes 0 to age 1 and 32 to age 0. With fewer
     * points than it covers, it goes on to negative ages, which Get does not check. */
    bool UpdateFade();
    /* Draws the belt as one triangle strip per pair of neighbouring points, with source-alpha plus
     * one blending, no culling, vertex alpha and no fog, and restores those five render states
     * afterwards (name inferred). It also sets the texture raster to null and does not restore it.
     * When m_visible is set and there are two or more points, it reads the alpha of every point,
     * the newest included. EffBelt::Update calls it even when UpdateFade is skipped because the
     * tasks are paused or UpdateFade returns early, so those alphas must already hold values from 0
     * to 255: a slot added since the last UpdateFade keeps whatever alpha it had. */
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
    /* The colour of the vertices. No point gets a higher alpha (see UpdateFade). */
    /* 0x08 */ ColorARGB m_color;
    /* 0x0C */ float m_width;
    /* 0x10 */ EffBeltPoints m_points;
    /* Set by Stop: the colour fades out. */
    /* 0x20 */ bool m_stopping;
    /* 0x21 */ bool m_visible;
};
CHECK_SIZEOF(EffBeltImpl, 0x24);

EffBeltPoints::EffBeltPoints(int capacity) : m_head(0), m_count(0), m_capacity(capacity) {
    m_points.reset(new EffBeltPoint[capacity]);
}

EffBeltPoints::~EffBeltPoints() {}

void EffBeltPoints::Push(const Vector3 &position, const Vector3 &offset, const Quat &rotation) {
    m_head++;
    if (m_head >= m_capacity) {
        m_head = 0;
    }
    m_count++;
    if (m_count >= m_capacity) {
        m_count = m_capacity - 1;
    }
    EffBeltPoint &point = m_points[m_head];
    point.position = position;
    point.offset = offset;
    point.rotation = rotation;
}

EffBeltPoint *EffBeltPoints::Get(int age) {
    if (age >= m_count) {
        return 0;
    }
    int index = m_head - age;
    if (index < 0) {
        index += m_capacity;
    }
    return &m_points[index];
}

EffBeltImpl::EffBeltImpl(const boost::weak_ptr<Player::PlayerBase> &player, int pointCount,
                         const ColorARGB &color, float width)
    : m_player(player), m_color(color), m_width(width), m_points(pointCount), m_stopping(false),
      m_visible(true) {}

EffBeltImpl::EffBeltImpl(int pointCount, const ColorARGB &color, float width)
    : m_color(color), m_width(width), m_points(pointCount), m_stopping(false), m_visible(true) {}

EffBeltImpl::~EffBeltImpl() {}

void EffBeltImpl::AddPoint(const Vector3 &position) {
    Vector3 direction;
    const EffBeltPoint *previous = m_points.Get(0);
    if (previous != 0) {
        direction = (previous->position - position).Normalized();
    } else {
        direction = Vector3(0.0f, 0.0f, -1.0f);
    }
    Quat rotation(Quat::FromAxisAngle(direction, 36.0f * (g_pi / 180.0f)));

    Vector3 offset(0.0f, 1.0f, 0.0f);
    Vector3 side;
    side = Cross(offset, direction);
    offset = Cross(direction, side);
    offset = offset.Normalized() * m_width;
    m_points.Push(position, offset, rotation);
}

bool EffBeltImpl::UpdateFade() {
    if (!m_player.expired()) {
        boost::shared_ptr<Player::PlayerBase> player = m_player.lock();
        m_visible = !player->IsHidden();
    }
    if (m_stopping) {
        ColorARGB step(8, 0, 0, 0);
        m_color.Subtract(step);
    }
    if (m_color.alpha == 0) {
        return false;
    }
    int count = m_points.GetCount();
    if (count == 0) {
        return true;
    }
    int alpha = m_color.alpha;
    EffBeltPoint *point = m_points.Get(0);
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
        if (rampAlpha > m_color.alpha) {
            break;
        }
    }
    return true;
}

void EffBeltImpl::Draw() {
    const EffBeltPoint *point = m_points.Get(0);
    const EffBeltPoint *next;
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
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));

        /* Two cross sections of 11 vertices each, interleaved for the strip; ten 36 degree turns
         * bring the last vertex of a section back to the first, up to rounding. */
        RwIm3DVertex vertices[22];
        {
            /* The newest point's section uses the turn and the offset of the point before it. */
            Matrix34 turn(Matrix34::Rotation(next->rotation));
            Vector3 offset(next->offset);
            for (int i = 0; i <= 10; i++) {
                RwIm3DVertexSetRGBA(&vertices[i * 2], m_color.red, m_color.green, m_color.blue,
                                    point->alpha);
                RwIm3DVertexSetPos(&vertices[i * 2], point->position.x + offset.x,
                                   point->position.y + offset.y, point->position.z + offset.z);
                offset = turn * offset;
            }
        }
        int side = 0;
        while (next != 0) {
            Matrix34 turn(Matrix34::Rotation(next->rotation));
            Vector3 offset(next->offset);
            side ^= 1;
            for (int i = 0; i <= 10; i++) {
                RwIm3DVertexSetRGBA(&vertices[side + i * 2], m_color.red, m_color.green,
                                    m_color.blue, next->alpha);
                RwIm3DVertexSetPos(&vertices[side + i * 2], next->position.x + offset.x,
                                   next->position.y + offset.y, next->position.z + offset.z);
                offset = turn * offset;
            }
            if (RwIm3DTransform(vertices, 22, NULL, rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA) != NULL) {
                RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
            }
            age++;
            next = m_points.Get(age);
        }
        RwIm3DEnd();

        RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(fogEnable)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(vertexAlphaEnable)));
        RwRenderStateSet(rwRENDERSTATECULLMODE, reinterpret_cast<void *>(std::uintptr_t(cullMode)));
        RwRenderStateSet(rwRENDERSTATESRCBLEND, reinterpret_cast<void *>(std::uintptr_t(srcBlend)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(destBlend)));
    }
}

EffBelt::EffBelt(const boost::weak_ptr<Player::PlayerBase> &player, int pointCount, float width,
                 const ColorARGB &color)
    : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_Add)),
      m_impl(new EffBeltImpl(player, pointCount, color, width)) {
    m_name = "Eff::Belt";
    SetUpdateWhilePaused();
}

EffBelt::EffBelt(int pointCount, float width, const ColorARGB &color)
    : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_Add)),
      m_impl(new EffBeltImpl(pointCount, color, width)) {
    m_name = "Eff::Belt";
    SetUpdateWhilePaused();
}

EffBelt::~EffBelt() {}

void EffBelt::Update(float) {
    if (!g_tasksPaused) {
        if (!m_impl->UpdateFade()) {
            Finish();
        }
    }
    m_impl->Draw();
}

void EffBelt::AddPoint(const Vector3 &position) {
    m_impl->AddPoint(position);
}

void EffBelt::Stop() {
    m_impl->Stop();
}

} // namespace Test
