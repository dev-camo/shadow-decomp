#ifndef GAME_GADGETCRASH3D_H
#define GAME_GADGETCRASH3D_H

#include "Game/RotateOrder.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace GadgetParticle {
class GadgetParticleCtrl;
}
struct RpAtomic;
struct RpClump;
struct RpHAnimHierarchy;
struct RwFrame;
struct UnkEffectParams_8015F0B8;

/* One entry of the part table that UnkEffectParams_8015F4AC::field_0x30 points to (placeholder
 * name). The only table that the executable passes (0x8055DB78, USA (GUPE8P), at 0x8033E754)
 * points field_0x0 of each entry at a zero word in .sdata2; its type is not known. */
struct UnkEffectPart_8055DB78 {
    /* 0x00 */ const void *field_0x0;
    /* 0x04 */ int count; /* TObjEffCrash3D creates this many children for the part's clump */
};
CHECK_SIZEOF(UnkEffectPart_8055DB78, 0x8);

/* The parameter block of GadgetCrash3D::TObjEffCrash3D, 0x3C bytes (placeholder name; the original
 * class is unknown). The constructor with a kind (0x8015F4AC) first copies the kind's entry of a
 * 32-entry table when the kind is below 0x20, then stores
 * TaskManager::Instance()->GetTaskRoot(11) at 0x00 and zeroes both vectors. The default
 * constructor (0x8015F510) builds the table entries: every member zero. */
struct UnkEffectParams_8015F4AC {
    UnkEffectParams_8015F4AC();
    UnkEffectParams_8015F4AC(int kind);
    /* Defined out of line in GadgetCrash3D.cpp: its only copy (0x8015F414) comes before the
     * constructor with a kind, which calls it, where this compiler places a member defined after
     * that constructor; an implicit copy assignment comes right after its first caller instead
     * (measured). */
    UnkEffectParams_8015F4AC &operator=(const UnkEffectParams_8015F4AC &other);

    /* Probes 1000 units down from field_0x4 (fn_80021FE4 with flags 1) and, when the list has
     * an entry, stores the y of the first entry's hit point in field_0x28 (behaviour from its
     * body; the caller at 0x8033E7B0 calls it right before fn_8015D97C). */
    void fn_8015F358();

    /* 0x00 */ Task *field_0x0; /* the parent of the TObjEffCrash3D */
    /* 0x04 */ Vector3 field_0x4;
    /* 0x10 */ Vector3 field_0x10;
    /* 0x1C */ float field_0x1C;
    /* 0x20 */ int field_0x20;
    /* 0x24 */ float field_0x24;
    /* 0x28 */ float field_0x28;
    /* 0x2C */ RpClump **field_0x2C; /* field_0x34 clumps; null entries are skipped */
    /* 0x30 */ const UnkEffectPart_8055DB78 *field_0x30; /* one entry per clump */
    /* 0x34 */ s16 field_0x34;
    /* 0x36 */ s16 lightNum; /* the entry of the light table (CLIGHT) for the pieces */
    /* 0x38 */ RotateOrder rotateOrder;
};
CHECK_SIZEOF(UnkEffectParams_8015F4AC, 0x3C);

/* GadgetCrash3D (namespace and class names from RTTI): tasks that throw pieces of a model, which
 * fall, come to rest and disappear (behaviour inferred). Each class has Task as its only base.
 * Member names are inferred from the code of GadgetCrash3D.cpp. */
namespace GadgetCrash3D {

/* One piece of a TObjEffCrash3DR: an atomic of the parent's clump with its frame, moved and
 * spun by Update. */
class TObjEffCrash3DRChildObj : public Task {
  public:
    TObjEffCrash3DRChildObj(Task *parent, const Vector3 *origin, const Vector3 *rotation,
                            Vector3 *velocityOffset, const Vector3 *scale, RwFrame *frame,
                            RpAtomic *atomic, float speed, float groundY, u8 bounce, s16 time,
                            RotateOrder rotateOrder);
    virtual ~TObjEffCrash3DRChildObj();
    virtual void Update(float dt);

    /* Places m_frame at m_position, rotates it by m_rotation in m_rotateOrder and scales it by
     * m_scale; does nothing without a frame. */
    void fn_8015DC68();

    static const char *s_name;

    /* 0x28 */ Vector3 m_position;
    /* 0x34 */ Vector3 m_velocity;
    /* 0x40 */ Vector3 m_rotation;
    /* 0x4C */ Vector3 m_scale;
    /* 0x58 */ Vector3 m_angularVelocity;
    /* 0x64 */ float field_0x64; /* 1 from the constructor; Update ends the piece when <= 0 */
    /* 0x68 */ float m_groundY;
    /* 0x6C */ RwFrame *m_frame;
    /* 0x70 */ RpAtomic *m_atomic;
    /* 0x74 */ u8 field_0x74;
    /* 0x75 */ u8 m_bounce; /* nonzero: the piece bounces on m_groundY */
    /* 0x78 */ int m_state; /* 1 moving, 2 blinking, 3 finished */
    /* 0x7C */ s16 m_time;
    /* 0x7E */ s16 m_blinkTime;
    /* fn_8015DC68 calls the rotations of the frame in the order of the letters, and each comes in
     * front of the earlier ones (rwCOMBINEPRECONCAT). That turns a vector in the opposite order to
     * the constructor's matrix, so a piece of an object that is turned about more than one axis
     * starts with a different orientation from the object's. */
    /* 0x80 */ RotateOrder m_rotateOrder;
};
CHECK_SIZEOF(TObjEffCrash3DRChildObj, 0x88);

/* Clones the clump of an UnkEffectParams_8015F0B8 and creates a TObjEffCrash3DRChildObj for frames
 * of the clone's animation hierarchy (see the constructor); finishes once all of them have. */
class TObjEffCrash3DR : public Task {
  public:
    TObjEffCrash3DR(UnkEffectParams_8015F0B8 *params);
    virtual ~TObjEffCrash3DR();
    virtual void Update(float dt);

    /* The frame of the hierarchy's node with this index; null without one or without a hierarchy
     * (name inferred). */
    RwFrame *GetNodeFrame(int index);

    static const char *s_name;

    /* 0x28 */ Vector3 m_position;
    /* 0x34 */ Vector3 m_rotation;
    /* 0x40 */ RpHAnimHierarchy *m_hierarchy;
    /* 0x44 */ RpClump *m_clump;
    /* 0x48 */ u32 field_0x48;
    /* 0x4C */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
};
CHECK_SIZEOF(TObjEffCrash3DR, 0x58);

/* One piece of a TObjEffCrash3D: a clone of one of its clumps, thrown from the origin or, for
 * the kinds 0 and 1, from a random point around it. */
class TObjEffCrash3DChildObj : public Task {
  public:
    TObjEffCrash3DChildObj(Task *parent, const Vector3 *origin, const Vector3 *rotation,
                           RpClump *clump, float speed, int kind, float height, float groundY,
                           s16 lightNum, RotateOrder rotateOrder);
    virtual ~TObjEffCrash3DChildObj();
    virtual void Update(float dt);

    /* Places the clump's frame at m_position and rotates it by m_rotation in m_rotateOrder; does
     * nothing without a clump. */
    void fn_8015E734();

    static const char *s_name;

    /* 0x28 */ Vector3 m_position;
    /* 0x34 */ Vector3 m_velocity;
    /* 0x40 */ Vector3 m_rotation;
    /* 0x4C */ Vector3 m_angularVelocity;
    /* 0x58 */ float field_0x58; /* 1 from the constructor; Update ends the piece when <= 0 */
    /* 0x5C */ float m_groundY;
    /* 0x60 */ RpClump *m_clump;
    /* 0x64 */ int m_state; /* 1 moving, 2 stopped, 3 finished */
    /* 0x68 */ s16 m_time;
    /* 0x6C */ RotateOrder m_rotateOrder; /* as TObjEffCrash3DRChildObj's in fn_8015E734 */
};
CHECK_SIZEOF(TObjEffCrash3DChildObj, 0x70);

/* Creates the TObjEffCrash3DChildObj pieces of an UnkEffectParams_8015F4AC; finishes once all of
 * them have. */
class TObjEffCrash3D : public Task {
  public:
    TObjEffCrash3D(UnkEffectParams_8015F4AC *params);
    virtual ~TObjEffCrash3D();
    virtual void Update(float dt);

    static const char *s_name;

    /* 0x28 */ Vector3 m_position;
    /* 0x34 */ Vector3 m_rotation;
};
CHECK_SIZEOF(TObjEffCrash3D, 0x40);

} // namespace GadgetCrash3D

extern "C" {
/* Allocates a GadgetCrash3D::TObjEffCrash3D and constructs it from params; does nothing more when
 * the allocation fails. */
void fn_8015D97C(UnkEffectParams_8015F4AC *params);
/* Deletes the objects that fn_8015F018 creates and the two objects at 0x805EF1F0 and 0x805EF1F4
 * (USA (GUPE8P)), and clears their pointers. fn_8015D820, the second callback of the
 * GadgetCommonDataEnd set-object entry, calls it. */
void fn_8015EF54(void);
/* Creates this file's random number generator and the two 32-entry parameter tables and sets
 * the piece timing values. fn_8015D8B4, the first callback of the GadgetCommonDataStart
 * set-object entry, calls it. */
void fn_8015F018(void);
}

#endif
