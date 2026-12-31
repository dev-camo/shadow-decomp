#include "Game/Effect/EffLocusMultiVtx.h"
#include "Game/System/Render.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_array.hpp"
#include "rw/rwcore.h"
#include <cstdint>

namespace Test {

/* A ring buffer of the last capacity - 1 samples of pointCount points each (class name inferred).
 * Sample slot s holds point p at m_positions[p * capacity + s]. */
class EffLocusSamples {
  public:
    /* Allocates capacity slots for each point, one more than the samples it keeps, one alpha per
     * slot and two vertices per slot. Push and Get index the arrays without checks, so adding a
     * sample needs a positive capacity; the allocations are not tested. */
    EffLocusSamples(int capacity, int pointCount);
    ~EffLocusSamples();

    /* Returns point of the sample added age additions ago (0 is the newest), or null when age is
     * not below the sample count (name inferred). point and a negative age are not checked. */
    Vector3 *Get(int point, int age);
    /* Makes the oldest slot the newest sample and copies pointCount points from points into it;
     * the sample count stops at capacity - 1 (name inferred). */
    void Push(const Vector3 *points);
    /* Returns the alpha of the sample added age additions ago, as EffLocusMultiVtxImpl::Update last
     * set it: from 0 to 1 with two or more samples, a NaN with one (name inferred). The index is
     * not checked. */
    float &GetAlpha(int age);
    /* Returns the vertex buffer that EffLocusMultiVtxImpl::Draw fills (name inferred). */
    RwIm3DVertex *GetVertices();
    /* The number of samples, and of points in each. Matching workaround: two inferred inline
     * members (names inferred), of which no copy is known. The Update and Draw of
     * EffLocusMultiVtxImpl keep both numbers in the registers that a function's result gets, not in
     * those of a member (USA (GUPE8P) 0x802DEF10, 0x802DED2C, 0x802DED34): with the members read
     * there, 4 of Update's 82 words and 9 of Draw's 185 differ. Revisit when a release with copies
     * turns up. */
    int GetCount() const {
        return m_count;
    }
    int GetPointCount() const {
        return m_pointCount;
    }

    /* 0x00 */ boost::scoped_array<Vector3> m_positions;
    /* 0x04 */ boost::scoped_array<float> m_alphas;
    /* 0x08 */ boost::scoped_array<RwIm3DVertex> m_vertices;
    /* The slot of the newest sample. */
    /* 0x0C */ int m_head;
    /* 0x10 */ int m_count;
    /* 0x14 */ int m_capacity;
    /* 0x18 */ int m_pointCount;
};
CHECK_SIZEOF(EffLocusSamples, 0x1C);

class EffLocusMultiVtxImpl {
  public:
    EffLocusMultiVtxImpl(int capacity, int pointCount, const Vector3 *points,
                         const Matrix34 *matrix, const ColorARGB &color);
    ~EffLocusMultiVtxImpl();

    /* While m_points is set, adds a sample of the points (transformed by m_matrix when it is set)
     * and returns true. Once m_points is cleared, drops the oldest sample instead and returns false
     * when none is left. Then sets the alpha of each sample: 1 for the newest, falling linearly to
     * 0 for the oldest (name inferred). A single sample gets 0.0f / 0.0f, a NaN, which Draw never
     * reads: it needs two samples. */
    bool Update();
    /* Draws a triangle strip between each pair of neighbouring points through all their samples,
     * with source-alpha plus one blending, no culling, vertex alpha and no fog, and restores those
     * five render states afterwards (name inferred). It also sets the texture raster to null and
     * does not restore it. Nothing is drawn while m_hidden is set or with fewer than two samples. A
     * vertex's alpha is the colour's alpha times the sample's, converted to a 32-bit integer, of
     * which the low byte is stored. */
    void Draw();
    /* Stops Update from reading m_points and m_matrix (name inferred). Matching workaround: an
     * inline member, because EffLocusMultiVtx::DetachPoints calls scoped_ptr's operator-> out of
     * line (USA (GUPE8P) 0x802DE9EC, copy at 0x802DEA08). This compiler does that only when the
     * arrow's object is an inline call that is the whole statement; m_impl->m_points = 0 inlines
     * it. Revisit if another build shows this function out of line. */
    void DetachPoints() {
        m_points = 0;
    }

    /* The transformed points of the current sample, when there is a matrix. */
    /* 0x00 */ boost::scoped_array<Vector3> m_transformed;
    /* 0x04 */ const Vector3 *m_points;
    /* 0x08 */ const Matrix34 *m_matrix;
    /* The colour of the vertices; its alpha scales theirs. Const (inferred): nothing changes it,
     * and Draw has its green and blue in the registers that a const colour gives them and a plain
     * one does not (0x802DEDB8, 0x802DEDC0). The colour of Test::EffBelt, which fades out, is not
     * const, and its Draw shows that. */
    /* 0x0C */ const ColorARGB m_color;
    /* 0x10 */ EffLocusSamples m_samples;
    /* 0x2C */ bool m_hidden;
};
CHECK_SIZEOF(EffLocusMultiVtxImpl, 0x30);

EffLocusSamples::EffLocusSamples(int capacity, int pointCount)
    : m_head(0), m_count(0), m_capacity(capacity), m_pointCount(pointCount) {
    m_positions.reset(new Vector3[capacity * m_pointCount]);
    m_alphas.reset(new float[capacity]);
    m_vertices.reset(new RwIm3DVertex[capacity * 2]);
}

EffLocusSamples::~EffLocusSamples() {}

void EffLocusSamples::Push(const Vector3 *points) {
    m_head++;
    if (m_head >= m_capacity) {
        m_head = 0;
    }
    m_count++;
    if (m_count >= m_capacity) {
        m_count = m_capacity - 1;
    }
    for (int point = 0; point < m_pointCount; point++) {
        m_positions[point * m_capacity + m_head] = points[point];
    }
}

Vector3 *EffLocusSamples::Get(int point, int age) {
    if (age >= m_count) {
        return 0;
    }
    int slot = m_head - age;
    if (slot < 0) {
        slot += m_capacity;
    }
    return &m_positions[point * m_capacity + slot];
}

EffLocusMultiVtxImpl::EffLocusMultiVtxImpl(int capacity, int pointCount, const Vector3 *points,
                                           const Matrix34 *matrix, const ColorARGB &color)
    : m_points(points), m_matrix(matrix), m_color(color), m_samples(capacity, pointCount) {
    m_transformed.reset(new Vector3[pointCount]);
    m_hidden = false;
}

EffLocusMultiVtxImpl::~EffLocusMultiVtxImpl() {}

bool EffLocusMultiVtxImpl::Update() {
    if (m_points) {
        int pointCount = m_samples.GetPointCount();
        if (m_matrix) {
            for (int i = 0; i < pointCount; i++) {
                m_transformed[i] = m_matrix->TransformPoint(m_points[i]);
            }
            m_samples.Push(m_transformed.get());
        } else {
            m_samples.Push(m_points);
        }
    } else {
        if (m_samples.m_count != 0) {
            m_samples.m_count--;
        }
        if (m_samples.GetCount() == 0) {
            return false;
        }
    }
    int age;
    int count = m_samples.GetCount();
    for (age = 0; age < count; age++) {
        float &alpha = m_samples.GetAlpha(age);
        alpha = (float)(count - age - 1) / (count - 1);
    }
    return true;
}

RwIm3DVertex *EffLocusSamples::GetVertices() {
    return &m_vertices[0];
}

float &EffLocusSamples::GetAlpha(int age) {
    return m_alphas[age];
}

void EffLocusMultiVtxImpl::Draw() {
    if (!m_hidden && m_samples.GetCount() >= 2) {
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

        /* The samples of two neighbouring points, interleaved for the strip: each point writes every
         * other vertex, alternating between the even and the odd ones. */
        RwIm3DVertex *vertices = m_samples.GetVertices();
        int count = m_samples.GetCount();
        int pointCount = m_samples.GetPointCount();
        int side = 0;
        for (int point = 0; point < pointCount; point++) {
            for (int age = 0; age < count; age++) {
                const Vector3 *position = m_samples.Get(point, age);
                const float &alpha = m_samples.GetAlpha(age);
                RwIm3DVertexSetPos(&vertices[side + age * 2], position->x, position->y,
                                   position->z);
                RwIm3DVertexSetRGBA(&vertices[side + age * 2], m_color.red, m_color.green,
                                    m_color.blue, m_color.alpha * alpha);
            }
            if (point > 0) {
                if (RwIm3DTransform(vertices, count * 2, NULL,
                                    rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA)) {
                    RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
                }
            }
            side = side ? 0 : 1;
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

EffLocusMultiVtx::EffLocusMultiVtx(int capacity, int pointCount, const Vector3 *points,
                                   const Matrix34 *matrix, const ColorARGB &color)
    : Task(RenderLevelManager::Instance()->GetLevel(RenderLevel_Add)),
      m_impl(new EffLocusMultiVtxImpl(capacity, pointCount, points, matrix, color)) {
    m_name = "Eff::LocusMultiVtx";
    SetUpdateWhilePaused();
}

EffLocusMultiVtx::~EffLocusMultiVtx() {}

void EffLocusMultiVtx::Update(float) {
    if (!g_tasksPaused) {
        if (!m_impl->Update()) {
            Finish();
        }
    }
    m_impl->Draw();
}

void EffLocusMultiVtx::DetachPoints() {
    m_impl->DetachPoints();
}

void EffLocusMultiVtx::Hide() {
    m_impl->m_hidden = true;
}

void EffLocusMultiVtx::Show() {
    m_impl->m_hidden = false;
}

} // namespace Test
