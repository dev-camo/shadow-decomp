#ifndef GAME_COLLISIONDETAIL_H
#define GAME_COLLISIONDETAIL_H

#include "Game/RangeBase.h"
#include "Game/Geometry.h"
#include "Game/Singleton.h"
#include "Game/UnkPool_8001FD6C.h"
#include "layout_check.h"

/* Include Game/UnkProbeHitPool.h to allocate hits. */

/* What a collision test hit (type and value names inferred from what the tests store). An
 * enumeration: the PS2 release (SLUS-21261) keeps it in one byte, the size of a small enumeration
 * there (stored at 0x29DEA0 by RangeCylinder::fn_80033960 and at 0x2BF1F4 by fn_80024AC8, for
 * example). */
enum UnkProbeHitKind_8001E9E8 {
    PROBE_HIT_FACE = 0,
    PROBE_HIT_EDGE = 1,
    PROBE_HIT_CORNER = 2,
    /* The start of the segment or the centre of the sphere lies inside the shape. */
    PROBE_HIT_INSIDE = 3,
    /* The centre of the sphere lies on the shape's own centre or axis, or on the triangle itself,
     * so no direction leads from one to the other. */
    PROBE_HIT_COINCIDENT = 4
};

/* The record that a collision test fills for one hit (placeholder name; the original type name is
 * unknown, and the member names are inferred from what the tests store). The callers of the
 * collision objects' tests construct it (0x8001FF00) and pass its address; a hit copies one into
 * its 0xC (0x800267F8 copies the 0x38 bytes member by member). */
struct UnkProbeHitPart_8001E9E8 {
    UnkProbeHitPart_8001E9E8();
    /* 0x8001FF1C. */
    UnkProbeHitPart_8001E9E8(const Vector3 &point, const Vector3 &normal,
                             UnkProbeHitKind_8001E9E8 kind, int index, int arg4,
                             const Vector3 &faceNormal, float distance, float separation);

    /* The original keeps out-of-line copies of the three vector setters, of GetDistance (USA
     * (GUPE8P) 0x8002B24C-0x8002B2BC, in RangeBox's object) and of GetSeparation (0x8001E9E8). It
     * calls GetDistance only in the statements that set the separation. This compiler does so for
     * a getter in the argument of an inline call, not for one in a plain assignment, so
     * SetSeparation is inferred. The remaining getters are those that UnkProbeHit_8001E9BC's
     * accessors forward to. The members without a setter are stored directly. */
    const Vector3 &GetPoint() const {
        return m_point;
    }
    void SetPoint(const Vector3 &point) {
        m_point = point;
    }
    float GetDistance() const {
        return m_distance;
    }
    float GetSeparation() const {
        return m_separation;
    }
    void SetSeparation(float separation) {
        m_separation = separation;
    }
    void SetNormal(const Vector3 &normal) {
        m_normal = normal;
    }
    /* The normal of the face that was hit, or of one that meets at the edge or corner. */
    const Vector3 &GetFaceNormal() const {
        if (m_kind == PROBE_HIT_EDGE || m_kind == PROBE_HIT_CORNER) {
            return m_faceNormal;
        }
        return m_normal;
    }
    void SetFaceNormal(const Vector3 &normal) {
        m_faceNormal = normal;
    }
    UnkProbeHitKind_8001E9E8 GetKind() const {
        return m_kind;
    }
    int GetIndex() const {
        return m_index;
    }
    int GetField0x34() const {
        return field_0x34;
    }

    /* 0x00 */ Vector3 m_point;
    /* From the start of the segment, or from the centre of the sphere, to the point. */
    /* 0x0C */ float m_distance;
    /* The distance between the surfaces: m_distance less the sphere's radius, so it is negative
     * when they overlap. For a segment it equals m_distance. */
    /* 0x10 */ float m_separation;
    /* From the point towards the start of the segment or the centre of the sphere. */
    /* 0x14 */ Vector3 m_normal;
    /* Set for edges and corners only; see GetFaceNormal. */
    /* 0x20 */ Vector3 m_faceNormal;
    /* 0x2C */ UnkProbeHitKind_8001E9E8 m_kind;
    /* The number of the edge or corner (for some faces, of the face), or -1. */
    /* 0x30 */ int m_index;
    /* 0 when the sphere only touches the shape (its separation is 0), else 1. */
    /* 0x34 */ int field_0x34;
};
CHECK_OFFSETOF(UnkProbeHitPart_8001E9E8, m_separation, 0x10);
CHECK_OFFSETOF(UnkProbeHitPart_8001E9E8, m_kind, 0x2C);
CHECK_SIZEOF(UnkProbeHitPart_8001E9E8, 0x38);

/* The unit vector along y (USA (GUPE8P) 0x80570C00), defined in Game/CollisionManager.cpp. The
 * range tests store it as the hit's vector at 0x14 when the two centres coincide. */
extern Vector3 g_defaultHitNormal;

/* What a node's pointer at 0x14 refers to: one hit of a collision test (placeholder name; the
 * class is not identified). CharaColliBody's UnkSlot30 creates hits of 0x48 bytes. */
struct UnkProbeHit_8001E9BC {
    /* Takes a block from UnkProbeHitPool's pool, or, when Take() returns 0, from AllocateMemory (an
     * unchecked null from it is then written through); sets m_poolHeap to whether the block came
     * from the heap, clears the links and returns it (behaviour from its body, 0x8001FC88). */
    static inline void *operator new(size_t size);
    /* The pool's blocks (0x8001FEB8). */
    UnkProbeHit_8001E9BC() : m_poolPrev(0), m_poolNext(0), field_0x44(0.0f) {}
    /* Copies info into 0xC and info's float at 0xC into 0x44 (0x8002686C); range is not used (its
     * type comes from CharaColliBody's calls). */
    UnkProbeHit_8001E9BC(SonicteamUSA::System::Range::RangeBase *range,
                         const UnkProbeHitPart_8001E9E8 &info);
    /* Copies info into 0xC and stores value at 0x44 (0x800267B0); range is not used.
     * SweepSphereInWorld passes the squared length of the sphere's motion as value. */
    UnkProbeHit_8001E9BC(SonicteamUSA::System::Range::RangeBase *range,
                         const UnkProbeHitPart_8001E9E8 &info, float value);
    /* The probe node's destructor destroys its hit with this destructor's deleting form
     * (0x800266DC, which does nothing else). */
    ~UnkProbeHit_8001E9BC();
    /* Unlinks the block through its words at 0x0 and 0x4, then returns it to the free list of
     * fn_8001FD38's object when its byte at 0x8 is 0 and passes it to FreeMemory otherwise
     * (behaviour inferred from its body, 0x80026718). */
    static void operator delete(void *block);

    /* Accessors of the record (names inferred). The original calls all of them out of line, also
     * where a plain getter would be expanded; the reason is that each calls one of the record's
     * getters. Their copies follow the first function in link order that uses them (USA (GUPE8P)
     * 0x8001E9BC, 0x8001E9C4, 0x8001E9F0 and 0x8001EDF4 in Game/CollisionManager.cpp; 0x80097D0C
     * and 0x80099080 in Game/PlayerCharaColli.cpp). GetNormal is defined in
     * Game/UnkProbeHit_8001E9BC.cpp (0x800266D4). */
    const Vector3 &GetPoint() const {
        return m_info.GetPoint();
    }
    const Vector3 &GetNormal() const;
    const Vector3 &GetFaceNormal() const {
        return m_info.GetFaceNormal();
    }
    float GetDistance() const {
        return m_info.GetDistance();
    }
    UnkProbeHitKind_8001E9E8 GetKind() const {
        return m_info.GetKind();
    }
    int GetIndex() const {
        return m_info.GetIndex();
    }
    int fn_80099080() const {
        return m_info.GetField0x34();
    }

    /* The pool's free-list links and whether the block came from the heap (names inferred from
     * UnkPool_8001FD6C and the operators). Only the default constructor clears the links; the
     * other two constructors leave all three to operator new. */
    /* 0x00 */ UnkProbeHit_8001E9BC *m_poolPrev;
    /* 0x04 */ UnkProbeHit_8001E9BC *m_poolNext;
    /* 0x08 */ bool m_poolHeap;
    /* 0x0C */ UnkProbeHitPart_8001E9E8 m_info;
    /* 0x44 */ float field_0x44;

  private:
    /* Reconstruction safeguard: a memberwise copy would duplicate the allocator's links at 0x0
     * and 0x4 and its byte at 0x8; the native copy and assignment are not recovered. */
    UnkProbeHit_8001E9BC(const UnkProbeHit_8001E9BC &);
    UnkProbeHit_8001E9BC &operator=(const UnkProbeHit_8001E9BC &);
};
CHECK_OFFSETOF(UnkProbeHit_8001E9BC, m_info, 0xC);
CHECK_OFFSETOF(UnkProbeHit_8001E9BC, field_0x44, 0x44);
CHECK_SIZEOF(UnkProbeHit_8001E9BC, 0x48);

/* Instance() and Create() are kept in Game/CollisionManager.cpp's object (USA (GUPE8P) 0x8001FD38
 * and 0x8001FD6C, the pool at 0x80570CBC). */
typedef Sonicteam::System::Singleton<
    UnkPool_8001FD6C<UnkProbeHit_8001E9BC>,
    Sonicteam::System::CreateStatic<UnkPool_8001FD6C<UnkProbeHit_8001E9BC> > >
    UnkProbeHitPool;

inline UnkProbeHitPart_8001E9E8::UnkProbeHitPart_8001E9E8(const Vector3 &point,
                                                          const Vector3 &normal,
                                                          UnkProbeHitKind_8001E9E8 kind, int index,
                                                          int arg4, const Vector3 &faceNormal,
                                                          float distance, float separation)
    : m_point(point), m_distance(distance), m_separation(separation), m_normal(normal),
      m_faceNormal(faceNormal), m_kind(kind), m_index(index), field_0x34(arg4) {}

inline UnkProbeHitPart_8001E9E8::UnkProbeHitPart_8001E9E8()
    : m_kind(PROBE_HIT_FACE), m_index(-1), field_0x34(1) {}

#endif
