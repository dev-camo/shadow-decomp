#include "Game/EffLocusMultiVtx.h"
#include "Game/Render.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_array.hpp"
#include "rw/rwcore.h"

/* A ring buffer of the last capacity - 1 samples of pointCount points each (placeholder name).
 * Sample slot s holds point p at m_positions[p * capacity + s]. */
class UnkLocusSamples_802DF3B4 {
  public:
    /* Allocates capacity slots for each point, one more than the samples it keeps, one alpha per
     * slot and two vertices per slot. Push and Get index the arrays without checks, so adding a
     * sample needs a positive capacity; the allocations are not tested. */
    UnkLocusSamples_802DF3B4(int capacity, int pointCount);
    ~UnkLocusSamples_802DF3B4();

    /* Returns point of the sample added age additions ago (0 is the newest), or null when age is
     * not below the sample count (name inferred). point and a negative age are not checked. */
    Fn8040Vector3 *Get(int point, int age);
    /* Makes the oldest slot the newest sample and copies pointCount points from points into it;
     * the sample count stops at capacity - 1 (name inferred). */
    void Push(const Fn8040Vector3 *points);
    /* Returns the alpha of the sample added age additions ago, as UnkLocus_802DF0E0::Update last
     * set it: from 0 to 1 with two or more samples, a NaN with one (name inferred). The index is
     * not checked. */
    float &GetAlpha(int age);
    /* Returns the vertex buffer that UnkLocus_802DF0E0::Draw fills (name inferred). */
    RwIm3DVertex *GetVertices();

    /* 0x00 */ boost::scoped_array<Fn8040Vector3> m_positions;
    /* 0x04 */ boost::scoped_array<float> m_alphas;
    /* 0x08 */ boost::scoped_array<RwIm3DVertex> m_vertices;
    /* The slot of the newest sample. */
    /* 0x0C */ int m_head;
    /* 0x10 */ int m_count;
    /* 0x14 */ int m_capacity;
    /* 0x18 */ int m_pointCount;
};
CHECK_SIZEOF(UnkLocusSamples_802DF3B4, 0x1C);

class UnkLocus_802DF0E0 {
  public:
    UnkLocus_802DF0E0(int capacity, int pointCount, const Fn8040Vector3 *points,
                      const Fn8040Matrix34 *matrix, const UnkDebugColor_802E0E84 &color);
    ~UnkLocus_802DF0E0();

    /* While m_points is set, adds a sample of the points (transformed by m_matrix when it is set)
     * and returns true. Once m_points is cleared, drops the oldest sample instead and returns false
     * when none is left. Then sets the alpha of each sample: 1 for the newest, falling linearly to
     * 0 for the oldest (name inferred). A single sample gets 0.0f / 0.0f, a NaN, which Draw never
     * reads: it needs two samples. Not matching: 4 of the 82 words differ, all in register choice:
     * the original keeps the point count in r29 and the address of the transformed point in r28,
     * the other way round from here. */
    bool Update();
    /* Draws a triangle strip between each pair of neighbouring points through all their samples,
     * with source-alpha plus one blending, no culling, vertex alpha and no fog, and restores those
     * five render states afterwards (name inferred). It also sets the texture raster to null and
     * does not restore it. Nothing is drawn while m_hidden is set or with fewer than two samples.
     * A vertex's alpha is the colour's first byte times the sample's alpha, converted to a 32-bit
     * integer, of which the low byte is stored. Not matching: 13 of the 185 words differ, all in
     * register choice: the original keeps the sample count, the point count, twice the sample
     * count and the vertex pointer in r31, r30, r29 and r28 (here r29, r28, r31 and r30), and has
     * r3 and r4 the other way round for the colour's green and blue bytes (m_color.field_0x2 and
     * field_0x3, object offsets 0x0E and 0x0F). */
    void Draw();
    /* Stops Update from reading m_points and m_matrix (name inferred). Matching workaround: an
     * inline member, because EffLocusMultiVtx::fn_802DE9DC calls scoped_ptr's operator-> out of
     * line (USA (GUPE8P) 0x802DE9EC, copy at 0x802DEA08). This compiler does that only when the
     * arrow's object is an inline call that is the whole statement; m_locus->m_points = 0 inlines
     * it. Revisit if another build shows this function out of line. */
    void DetachPoints() {
        m_points = 0;
    }

    /* The transformed points of the current sample, when there is a matrix. */
    /* 0x00 */ boost::scoped_array<Fn8040Vector3> m_transformed;
    /* 0x04 */ const Fn8040Vector3 *m_points;
    /* 0x08 */ const Fn8040Matrix34 *m_matrix;
    /* The first byte scales the alpha; the other three are the red, green and blue of every
     * vertex. */
    /* 0x0C */ UnkDebugColor_802E0E84 m_color;
    /* 0x10 */ UnkLocusSamples_802DF3B4 m_samples;
    /* 0x2C */ bool m_hidden;
};
CHECK_SIZEOF(UnkLocus_802DF0E0, 0x30);

UnkLocusSamples_802DF3B4::UnkLocusSamples_802DF3B4(int capacity, int pointCount)
    : m_head(0), m_count(0), m_capacity(capacity), m_pointCount(pointCount) {
    m_positions.reset(new Fn8040Vector3[capacity * m_pointCount]);
    m_alphas.reset(new float[capacity]);
    m_vertices.reset(new RwIm3DVertex[capacity * 2]);
}

UnkLocusSamples_802DF3B4::~UnkLocusSamples_802DF3B4() {}

void UnkLocusSamples_802DF3B4::Push(const Fn8040Vector3 *points) {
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

Fn8040Vector3 *UnkLocusSamples_802DF3B4::Get(int point, int age) {
    if (age >= m_count) {
        return 0;
    }
    int slot = m_head - age;
    if (slot < 0) {
        slot += m_capacity;
    }
    return &m_positions[point * m_capacity + slot];
}

UnkLocus_802DF0E0::UnkLocus_802DF0E0(int capacity, int pointCount, const Fn8040Vector3 *points,
                                     const Fn8040Matrix34 *matrix,
                                     const UnkDebugColor_802E0E84 &color)
    : m_points(points), m_matrix(matrix), m_color(color), m_samples(capacity, pointCount) {
    m_transformed.reset(new Fn8040Vector3[pointCount]);
    m_hidden = false;
}

/* Matching workaround: auto_inline around this destructor. The original keeps checked_delete<T>
 * out of line (USA (GUPE8P) 0x802DEB1C, called by scoped_ptr's destructor at 0x802DEAF0) and
 * emits this destructor at its definition; with the stock GC/2.7 compiler and -inline noauto
 * that needs auto_inline here. A tooling constraint, not a claim about the original source;
 * revisit if another compiler build reproduces this without the pragma. */
#pragma auto_inline on
UnkLocus_802DF0E0::~UnkLocus_802DF0E0() {}
#pragma auto_inline reset

bool UnkLocus_802DF0E0::Update() {
    if (m_points != 0) {
        int pointCount = m_samples.m_pointCount;
        if (m_matrix != 0) {
            for (int i = 0; i < pointCount; i++) {
                m_transformed[i] = fn_8040B67C(*m_matrix, m_points[i]);
            }
            m_samples.Push(m_transformed.get());
        } else {
            m_samples.Push(m_points);
        }
    } else {
        if (m_samples.m_count != 0) {
            m_samples.m_count--;
        }
        if (m_samples.m_count == 0) {
            return false;
        }
    }
    int age;
    int count = m_samples.m_count;
    for (age = 0; age < count; age++) {
        float &alpha = m_samples.GetAlpha(age);
        alpha = (float)(count - age - 1) / (count - 1);
    }
    return true;
}

RwIm3DVertex *UnkLocusSamples_802DF3B4::GetVertices() {
    return m_vertices.get();
}

float &UnkLocusSamples_802DF3B4::GetAlpha(int age) {
    return m_alphas[age];
}

void UnkLocus_802DF0E0::Draw() {
    if (!m_hidden && m_samples.m_count >= 2) {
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

        /* The samples of two neighbouring points, interleaved for the strip: each point writes every
         * other vertex, alternating between the even and the odd ones. */
        RwIm3DVertex *vertices = m_samples.GetVertices();
        int count = m_samples.m_count;
        int pointCount = m_samples.m_pointCount;
        int side = 0;
        for (int point = 0; point < pointCount; point++) {
            for (int age = 0; age < count; age++) {
                const Fn8040Vector3 *position = m_samples.Get(point, age);
                const float &alpha = m_samples.GetAlpha(age);
                RwIm3DVertexSetPos(&vertices[side + age * 2], position->x, position->y,
                                   position->z);
                RwIm3DVertexSetRGBA(&vertices[side + age * 2], m_color.field_0x1, m_color.field_0x2,
                                    m_color.field_0x3, m_color.field_0x0 * alpha);
            }
            if (point > 0) {
                if (fn_8049A82C(vertices, count * 2, NULL, rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA) !=
                    NULL) {
                    fn_8049AAF8(rwPRIMTYPETRISTRIP);
                }
            }
            side = side ? 0 : 1;
        }
        fn_8049A90C();

        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)fogEnable);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)vertexAlphaEnable);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)cullMode);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)srcBlend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)destBlend);
    }
}

namespace Test {

EffLocusMultiVtx::EffLocusMultiVtx(int capacity, int pointCount, const Fn8040Vector3 *points,
                                   const Fn8040Matrix34 *matrix,
                                   const UnkDebugColor_802E0E84 &color)
    : Task(UnkLayerManager_80046178::Instance()->GetLevel(8)),
      m_locus(new UnkLocus_802DF0E0(capacity, pointCount, points, matrix, color)) {
    m_name = "Eff::LocusMultiVtx";
    m_flags |= 0x100;
}

EffLocusMultiVtx::~EffLocusMultiVtx() {}

void EffLocusMultiVtx::Update(float) {
    if (!lbl_805EE1DC) {
        if (!m_locus->Update()) {
            m_flags |= 1;
        }
    }
    m_locus->Draw();
}

void EffLocusMultiVtx::fn_802DE9DC() {
    m_locus->DetachPoints();
}

void EffLocusMultiVtx::fn_802DE9CC() {
    m_locus->m_hidden = true;
}

void EffLocusMultiVtx::fn_802DE9BC() {
    m_locus->m_hidden = false;
}

} // namespace Test
