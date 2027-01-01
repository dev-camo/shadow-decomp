#ifndef GAME_GADGET_RUINS_ROLLCIRCLE_H
#define GAME_GADGET_RUINS_ROLLCIRCLE_H

#include "Game/Gadget/Gadget.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include <list>
#include <vector>
#include "layout_check.h"

class RollCircle;

/* The gadget parameters in the order of the descriptor's table; the field names follow the
 * table's labels. ReadOwner converts the radius from metres to the game's units and the speeds from
 * degrees to radians per second. */
struct RollCircleParams {
    /* 0x00 */ u32 model;         /* "MODEL 0:Big 1:Sml 2:Head" */
    /* 0x04 */ u32 objNum;        /* "OBJ_NUM": the number of objects on the circle */
    /* 0x08 */ float radius;      /* "RADIUS m" */
    /* 0x0C */ float circleSpeed; /* "CIRCLE_SPD deg/sec" */
    /* 0x10 */ float objAngSpdX;  /* "OBJ_ANGSPD_X deg/sec" */
    /* 0x14 */ float objAngSpdY;  /* "OBJ_ANGSPD_Y deg/sec" */
    /* 0x18 */ float objAngSpdZ;  /* "OBJ_ANGSPD_Z deg/sec" */
};
CHECK_SIZEOF(RollCircleParams, 0x1C);

/* RollCircleObj (named after the boost::checked_deleter<RollCircleObj> RTTI string and the
 * RollCircleObj bound callbacks): one of the objects that a RollCircle moves around its circle. It
 * shows a model of the ROLLCIRCLE.BIN file, carries an attack object and loses the attack's
 * damage from its health in the owner's RollCircleSetState; below 0.0001 its holder breaks it
 * (behaviour inferred). Method and member names are inferred unless they are placeholders. */
class RollCircleObj {
  public:
    RollCircleObj(SetAdapter *owner, RollCircle *holder, u32 index);
    ~RollCircleObj();

    /* Moves the object to its place on the holder's circle and gives its character info the
     * holder's object rotation (name inferred). */
    void UpdatePosition();
    /* Places the model at the character info's position and rotation and the target at the
     * position (name inferred). */
    void UpdateModelMatrix();
    /* Places the object again after the holder has re-read its owner (name inferred). */
    void Reset();
    void Update(float dt);
    /* Shows the break effect of the model's file and plays SE_Z3048_ROCKCRASH (name inferred). */
    void Break();
    /* The damage callback (behaviour inferred): the attack's damage comes off the object's health.
     * Once the health is below 0.0001, an object not yet queued passes the attacker's character
     * info (if any) to AddScore with SCORE_CANYON_TORNADO_OBJ and is queued for breaking, and the
     * attack gets ATTACK_RESULT_DESTROYED; otherwise it gets ATTACK_RESULT_DAMAGED. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* The two callbacks the object gives its attack object with SetAttack. OnHitBefore passes the
     * character info's velocity, divided by g_gameState.frameTime.play.time, to the attacked object
     * as m_direction and m_speed, with a damage of 1. The direction is normalised with
     * Vector3::Normalize, which gives the zero vector for a vector shorter than 1e-6, so a
     * stationary character passes a zero direction. OnHitAfter queues the object for breaking when
     * the result has ATTACK_RESULT_FLAG_HIT (behaviour inferred). */
    void OnHitBefore(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void OnHitAfter(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);

    /* 0x00 */ u32 m_index; /* the object's place in the circle and in the health array */
    /* 0x04 */ RollCircle *m_holder;
    /* 0x08 */ float m_angle; /* m_index times a full turn divided by the number of objects */
    /* 0x0C */ SetAdapter *m_owner;
    /* 0x10 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x18 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x20 */ boost::shared_ptr<Target> m_target;
};
CHECK_SIZEOF(RollCircleObj, 0x28);

/* RollCircle (class name from RTTI; the descriptor's name is ROLL_CIRCLE): a gadget that moves
 * OBJ_NUM RollCircleObj objects around a circle of RADIUS about its position, turning the circle at
 * CIRCLE_SPD and the objects about their own axes at OBJ_ANGSPD_X/Y/Z. The objects' healths are
 * kept in a RollCircleSetState that the owner remembers. The objects are created only on
 * construction and when ResetFromOwner rebuilds them (a changed model or object count also replaces
 * the state first); with the saved state reused, an object whose saved health is below 0.0001 is
 * not created. OnHitAfter can queue an object for breaking without changing its health, so such an
 * object can return when the objects are created again. When the last object breaks, the gadget
 * calls SetAdapter::Deactivate on its owner and finishes (behaviour inferred). Method and member
 * names are inferred unless they are placeholders. */
class RollCircle : public Gadget {
  public:
    typedef std::list<boost::shared_ptr<RollCircleObj> > ObjList;

    RollCircle(Task *parent, SetAdapter *owner);
    virtual ~RollCircle();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests ROLLCIRCLE.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, the rotation and the parameters from the owner, converts the parameters,
     * reserves room for OBJ_NUM queued indices, sets the offset of the first object from the centre
     * and zeroes the object rotation (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Gives the owner a new RollCircleSetState with every object's health set to the model's
     * starting value (name inferred). */
    void CreateState();
    /* Creates the objects whose health in the owner's state is at least 0.0001 (name inferred). */
    void CreateObjs();
    /* True when the object with the index is queued for breaking (name inferred). */
    bool IsQueued(u32 index);
    /* Queues the object with the index for breaking (name inferred). */
    void Queue(u32 index);
    /* Breaks the queued objects; when none is left, calls SetAdapter::Deactivate on the owner and
     * finishes the gadget (name inferred). */
    void BreakQueued();
    /* Breaks the object with the index and removes it from the list (name inferred). */
    void BreakObj(u32 index);

    static const char *s_name;

    /* 0x30 */ Vector3 m_position;
    /* 0x3C */ Angle3 m_rotation;
    /* The offset of the object with angle 0 from the position; the update turns it about the y axis
     * at the circle speed. */
    /* 0x48 */ Vector3 m_offset;
    /* The rotation that every object's character info takes; the update turns it at the objects'
     * angular speeds. */
    /* 0x54 */ Angle3 m_objRotation;
    /* 0x60 */ RollCircleParams m_params;
    /* 0x7C */ ObjList m_objs;
    /* The indices of the objects queued for breaking. */
    /* 0x88 */ std::vector<u32> m_queued;
};
/* This layout uses 4 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(RollCircle, 0x98);
CHECK_SIZEOF_PS2(RollCircle, 0xA0);
CHECK_SIZEOF(RollCircle::ObjList, 0xC);
CHECK_SIZEOF(std::vector<u32>, 0xC);

#endif
