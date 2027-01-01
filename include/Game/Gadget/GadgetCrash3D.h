#ifndef GAME_GADGET_GADGETCRASH3D_H
#define GAME_GADGET_GADGETCRASH3D_H

/* Nothing in this header uses EffectUtility.h. The include is inferred: the two files that call
 * SetEffectCrash3D_R and keep their whole .rodata, FleetHolder.cpp and DefenseSystem.cpp, have the
 * zero template of EffectUtility.h (USA (GUPE8P) 0x804B67E8 and 0x804F0F70), and so have the nine
 * such files of the E3 2005 prototype (G9SJ8P). */
#include "Game/Effect/EffectUtility.h"
#include "Game/Math/RotateOrder.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include <rw/rwcore.h>
#include "layout_check.h"

class CharInfo;
namespace GadgetParticle {
class GadgetParticleCtrl;
}
struct RpAtomic;
struct RpClump;
struct RpHAnimHierarchy;

/* The crash effects of the gadgets: tasks that throw the pieces of a model, which fall, come to
 * rest and disappear. The namespace GadgetCrash3D and its four classes have their names from RTTI.
 * An unstripped PS2 binary of Sonic Heroes has an older version of these tasks, in which the values
 * of the two parameter records are arguments of the functions. The names SetEffectCrash3D,
 * SetEffectCrash3D_R, Crash3DObjs, ENUM_EFF_CRASH3D_TYPE, SetPosition, SearchNodeFrameFromNodeID
 * and SearchAtomicFromFrame are from there. The other names are inferred. */

/* How many pieces a TObjEffCrash3D makes of a clump. */
struct Crash3DObjs {
    /* 0x00 */ const char *fileName; /* the clump's file in Sonic Heroes; here always empty */
    /* 0x04 */ int count;
};
CHECK_SIZEOF(Crash3DObjs, 0x8);

/* How the pieces of a TObjEffCrash3D start (see the constructor of TObjEffCrash3DChildObj). The
 * names of the values are unknown, so they are numbered. */
enum ENUM_EFF_CRASH3D_TYPE { EFF_CRASH3D_TYPE_0 = 0, EFF_CRASH3D_TYPE_1 = 1 };

/* What a TObjEffCrash3D is made from. */
struct EffectCrash3DParams {
    /* An entry of the table that the next constructor reads: every member zero. */
    EffectCrash3DParams();
    /* Copies the entry kind of a table with 32 entries; a kind from 32 up copies nothing, and a
     * negative one is not caught. Then it takes the Gadget root as the parent and sets the position
     * and the rotation to zero. */
    EffectCrash3DParams(int kind);
    /* Defined out of line in GadgetCrash3D.cpp: its only copy (USA (GUPE8P) 0x8015F414) comes
     * before the constructor with a kind, which calls it, where this compiler places a member
     * defined after that constructor; an implicit copy assignment comes right after its first
     * caller instead (measured). */
    EffectCrash3DParams &operator=(const EffectCrash3DParams &other);

    /* Looks for the ground up to 1000 units below position (FindHits with COLLISION_QUERY_LAND) and
     * stores its height in groundY. Without a hit groundY stays as it is. */
    void FindGround();

    /* 0x00 */ Task *parent;
    /* 0x04 */ Vector3 position;
    /* 0x10 */ Vector3 rotation;
    /* 0x1C */ float speed; /* the speed with which the pieces start, away from position */
    /* 0x20 */ ENUM_EFF_CRASH3D_TYPE type;
    /* 0x24 */ float radius;     /* the distance from position at which the pieces start */
    /* 0x28 */ float groundY;    /* the height at which the pieces bounce */
    /* 0x2C */ RpClump **clumps; /* one for each entry of objs; null ones are skipped */
    /* 0x30 */ Crash3DObjs *objs;
    /* 0x34 */ s16 objCount;
    /* 0x36 */ s16 lightNum; /* the entry of the light table (CLIGHT) for the pieces */
    /* 0x38 */ RotateOrder rotateOrder;
};
CHECK_SIZEOF_GC(EffectCrash3DParams, 0x3C);
CHECK_SIZEOF_PS2(EffectCrash3DParams, 0x50);

/* What a TObjEffCrash3DR is made from. The members are the ones that the implicit copy assignment
 * (USA (GUPE8P) 0x8015F140) copies: it skips the bytes at 0x4B and 0x55-0x57, which are padding.
 * The North American Xbox release passes the character info by value to both constructors that take
 * one (0x179330 and 0x179240). */
struct EffectCrash3DRParams {
    /* An entry of the table that the next constructor reads: a scale of 1 in each axis, a time of
     * 300 and zero elsewhere. */
    EffectCrash3DRParams();
    /* Copies the entry kind of a table with 32 entries; a kind from 32 up copies nothing, and a
     * negative one is not caught. Then it takes the Gadget root as the parent, and the position,
     * the rotation and the rotate order of the character info. */
    EffectCrash3DRParams(boost::shared_ptr<CharInfo> charInfo, int kind);
    /* The same without the table: the other members get the values that all its entries have,
     * except groundY, which is the height of the character info. */
    EffectCrash3DRParams(boost::shared_ptr<CharInfo> charInfo);

    /* 0x00 */ Task *parent;
    /* 0x04 */ Vector3 position;
    /* 0x10 */ Vector3 rotation;
    /* 0x1C */ Vector3 velocity; /* added to the velocity with which each piece starts */
    /* 0x28 */ Vector3 scale;
    /* 0x34 */ float speed; /* the speed with which the pieces start, away from position */
    /* An assignment copies the next two with the rest, but TObjEffCrash3DR does not use them. They
     * stand where EffectCrash3DParams has its type and radius, and the PS2 release (SLUS-21261)
     * stores the first in a single byte in both structures (0x2E1008 and 0x2E129C), as it does with
     * enumerations. */
    /* 0x38 */ ENUM_EFF_CRASH3D_TYPE type;
    /* 0x3C */ float radius;
    /* 0x40 */ float groundY; /* the height at which the pieces bounce, if they do */
    /* 0x44 */ RpClump *clump;
    /* 0x48 */ s16 lightNum; /* the entry of the light table (CLIGHT) for the clump */
    /* 0x4A */ u8 bounce;    /* 0: the pieces keep falling */
    /* The time in updates with which each piece starts, passed on as s16. 0: a random one for
     * each. */
    /* 0x4C */ u32 time;
    /* 0x50 */ RwBlendFunction blendFunction; /* see TObjEffCrash3DR */
    /* 0x54 */ u8 playsEffects;               /* the particle effects of the clump play */
    /* 0x58 */ RotateOrder rotateOrder;
};
CHECK_SIZEOF_GC(EffectCrash3DRParams, 0x5C);
CHECK_SIZEOF_PS2(EffectCrash3DRParams, 0x80);

namespace GadgetCrash3D {

/* One piece of a TObjEffCrash3DR: an atomic of the parent's clump with its frame, moved and
 * spun by Update. */
class TObjEffCrash3DRChildObj : public Task {
  public:
    /* The values of m_state (names inferred from Update). */
    enum State { STATE_MOVING = 1, STATE_BLINKING = 2, STATE_FINISHED = 3 };

    TObjEffCrash3DRChildObj(Task *parent, const Vector3 *origin, const Vector3 *rotation,
                            Vector3 *velocityOffset, const Vector3 *scale, float speed,
                            RwFrame *frame, RpAtomic *atomic, float groundY, u8 bounce, s16 time,
                            RotateOrder rotateOrder);
    virtual ~TObjEffCrash3DRChildObj();
    virtual void Update(float dt);

    /* Places m_frame at m_position, rotates it by m_rotation in m_rotateOrder and scales it by
     * m_scale; does nothing without a frame. */
    void SetPosition();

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
    /* 0x78 */ State m_state;
    /* 0x7C */ s16 m_time;
    /* 0x7E */ s16 m_blinkTime;
    /* SetPosition calls the rotations of the frame in the order of the letters, and each comes in
     * front of the earlier ones (rwCOMBINEPRECONCAT). That turns a vector in the opposite order to
     * the constructor's matrix, so a piece of an object that is turned about more than one axis
     * starts with a different orientation from the object's. */
    /* 0x80 */ RotateOrder m_rotateOrder;
};
CHECK_SIZEOF_GC(TObjEffCrash3DRChildObj, 0x88);
CHECK_SIZEOF_PS2(TObjEffCrash3DRChildObj, 0xA0);

/* Clones the clump of an EffectCrash3DRParams and creates a TObjEffCrash3DRChildObj for frames of
 * the clone's animation hierarchy (see the constructor); finishes once all of them have. */
class TObjEffCrash3DR : public Task {
  public:
    TObjEffCrash3DR(EffectCrash3DRParams *params);
    virtual ~TObjEffCrash3DR();
    virtual void Update(float dt);

    /* The frame of the hierarchy's node with this index; null without one or without a
     * hierarchy. */
    RwFrame *SearchNodeFrameFromNodeID(int index);
    /* The first atomic of the clump that has this frame, or null. */
    RpAtomic *SearchAtomicFromFrame(RwFrame *frame);

    static const char *s_name;

    /* 0x28 */ Vector3 m_position;
    /* 0x34 */ Vector3 m_rotation;
    /* 0x40 */ RpHAnimHierarchy *m_hierarchy;
    /* 0x44 */ RpClump *m_clump;
    /* Nothing reads it here. In Sonic Heroes the class draws the clump itself, and with rwBLENDONE
     * it adds the clump's colours to the picture. */
    /* 0x48 */ RwBlendFunction m_blendFunction;
    /* 0x4C */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
};
CHECK_SIZEOF_GC(TObjEffCrash3DR, 0x58);
CHECK_SIZEOF_PS2(TObjEffCrash3DR, 0x70);

/* One piece of a TObjEffCrash3D: a clone of one of its clumps, thrown from a random point around
 * the origin, or from the origin itself when the type is neither of the two. */
class TObjEffCrash3DChildObj : public Task {
  public:
    /* The values of m_state (names inferred from Update). */
    enum State { STATE_MOVING = 1, STATE_STOPPED = 2, STATE_FINISHED = 3 };

    TObjEffCrash3DChildObj(Task *parent, const Vector3 *origin, const Vector3 *rotation,
                           float speed, RpClump *clump, ENUM_EFF_CRASH3D_TYPE type, float radius,
                           float groundY, s16 lightNum, RotateOrder rotateOrder);
    virtual ~TObjEffCrash3DChildObj();
    virtual void Update(float dt);

    /* Places the clump's frame at m_position and rotates it by m_rotation in m_rotateOrder; does
     * nothing without a clump. */
    void SetPosition();

    static const char *s_name;

    /* 0x28 */ Vector3 m_position;
    /* 0x34 */ Vector3 m_velocity;
    /* 0x40 */ Vector3 m_rotation;
    /* 0x4C */ Vector3 m_angularVelocity;
    /* 0x58 */ float field_0x58; /* 1 from the constructor; Update ends the piece when <= 0 */
    /* 0x5C */ float m_groundY;
    /* 0x60 */ RpClump *m_clump;
    /* 0x64 */ State m_state;
    /* 0x68 */ s16 m_time;
    /* 0x6C */ RotateOrder m_rotateOrder; /* as TObjEffCrash3DRChildObj's in SetPosition */
};
CHECK_SIZEOF_GC(TObjEffCrash3DChildObj, 0x70);
CHECK_SIZEOF_PS2(TObjEffCrash3DChildObj, 0x90);

/* Creates the TObjEffCrash3DChildObj pieces of an EffectCrash3DParams; finishes once all of them
 * have. */
class TObjEffCrash3D : public Task {
  public:
    TObjEffCrash3D(EffectCrash3DParams *params);
    virtual ~TObjEffCrash3D();
    virtual void Update(float dt);

    static const char *s_name;

    /* 0x28 */ Vector3 m_position;
    /* 0x34 */ Vector3 m_rotation;
};
CHECK_SIZEOF_GC(TObjEffCrash3D, 0x40);
CHECK_SIZEOF_PS2(TObjEffCrash3D, 0x50);

/* Creates the random number generator and the two tables of parameters that the crash effects use,
 * and sets the times of the pieces. The first callback of the GadgetCommonDataStart set-object
 * entry calls it. */
void Initialize();
/* Deletes what Initialize creates and the two objects at 0x805EF1F0 and 0x805EF1F4 (USA (GUPE8P)).
 * The second callback of the GadgetCommonDataEnd set-object entry calls it. */
void Finalize();

} // namespace GadgetCrash3D

/* Throws clones of the clumps of params (GadgetCrash3D::TObjEffCrash3D). */
void SetEffectCrash3D(EffectCrash3DParams *params);
/* Breaks a clone of the clump of params into its atomics and throws them
 * (GadgetCrash3D::TObjEffCrash3DR). */
void SetEffectCrash3D_R(EffectCrash3DRParams *params);

#endif
