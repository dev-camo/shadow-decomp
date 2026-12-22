/* The ELEC_FOOTINGROTATE gadget: ElecFootingRotate and its ElecFootingRotateObj footings (class
 * names from RTTI), which turn on a circle around the gadget. File name inferred from the class.
 * Method names marked "(name inferred)" are not original; they follow the RollCircle gadget, whose
 * objects move the same way. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Gadget.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/AngleConversion.h"
#include "Game/MetersToUnits.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <list>
#include "layout_check.h"

class ElecFootingRotate;

/* The gadget's parameters, in the order of its parameter table. */
struct ElecFootingRotateParams {
    /* 0x0 */ u32 objNum;        /* "OBJ_NUM": the number of footings on the circle */
    /* 0x4 */ float radius;      /* "RADIUS m", converted to game units by ReadOwner */
    /* 0x8 */ float circleSpeed; /* "CIRCLE_SPD deg/sec", converted to radians by ReadOwner */
};
CHECK_SIZEOF(ElecFootingRotateParams, 0xC);

/* One footing on the circle (0x20 bytes, the size that CreateObjs allocates). */
class ElecFootingRotateObj {
  public:
    ElecFootingRotateObj(UnkGadgetOwner_800C9CD0 *owner, ElecFootingRotate *holder, u32 index);
    ~ElecFootingRotateObj();

    /* Moves the footing to its place on the holder's circle, gives it the circle angle as its y
     * rotation and stores its movement in the character info's field_0x18 (name inferred). */
    void UpdatePosition();
    /* Places the model at the character info's position, turned by its y rotation (name
     * inferred). */
    void UpdateModelMatrix();
    /* Places the footing again after the holder has re-read its owner (name inferred). */
    void Reset();
    /* Moves the footing, places its model and advances the model by dt (name inferred). */
    void Update(float dt);

    /* 0x00 */ u32 m_index;
    /* The gadget that owns the footing; it must outlive the footing (it holds the list). */
    /* 0x04 */ ElecFootingRotate *m_holder;
    /* 0x08 */ float m_angle; /* m_index times a full turn divided by the number of footings */
    /* The holder's Gadget::m_owner, stored by the constructor; no function in this file reads
     * it. */
    /* 0x0C */ UnkGadgetOwner_800C9CD0 *m_owner;
    /* 0x10 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x18 */ boost::shared_ptr<GadgetModelInfo> m_model;
};
CHECK_SIZEOF(ElecFootingRotateObj, 0x20);

/* The gadget (0x58 bytes, the size that Create allocates): its footings turn around the owner's
 * position at CIRCLE_SPD, starting from the owner's y rotation. */
class ElecFootingRotate : public Gadget {
  public:
    typedef std::list<boost::shared_ptr<ElecFootingRotateObj> > ObjList;

    ElecFootingRotate(Task *parent, UnkGadgetOwner_800C9CD0 *owner);
    virtual ~ElecFootingRotate();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner);

    /* Creates the gadget under task layer 11 (name inferred). */
    static void Create(UnkGadgetOwner_800C9CD0 *owner);

    /* Reads the position, the rotation and the parameters from the owner. Only the rotation's y
     * is kept, as the circle's starting angle; the radius is converted to game units and the speed
     * to radians per second (name inferred). The owner must be live and its record must hold a
     * 0xC-byte parameter block: on a size mismatch fn_800C9DBC only sets flag 0x20000000 and
     * copies nothing, and the conversions then run on uninitialised parameters (construction) or
     * on the already converted ones again (reset), as in the original. */
    void ReadOwner(UnkGadgetOwner_800C9CD0 *owner);
    /* Replaces the footings with OBJ_NUM new ones (name inferred). */
    void CreateObjs();

    static const char *s_name;

    /* 0x30 */ Vector3 m_position;
    /* The circle's current angle in radians, advanced by UpdateBody. */
    /* 0x3C */ float m_angle;
    /* 0x40 */ ElecFootingRotateParams m_params;
    /* 0x4C */ ObjList m_objs;
};
CHECK_SIZEOF(ElecFootingRotate, 0x58);

/* m_holder's m_params.objNum is not zero here: CreateObjs creates footings only for indices
 * below it. The character info and the model that fn_8015CD90 and fn_8015F800 return are used
 * without a null test, here and in Update and Reset; only UpdateModelMatrix tests the model. */
ElecFootingRotateObj::ElecFootingRotateObj(UnkGadgetOwner_800C9CD0 *owner,
                                           ElecFootingRotate *holder, u32 index)
    : m_index(index), m_holder(holder), m_owner(owner) {
    m_angle = index * (DegreesToRadians(360.0f) / m_holder->m_params.objNum);
    m_charInfo = fn_8015CD90(0x20, 4);
    m_charInfo->field_0x30 = 2;
    m_charInfo->m_rotation.x = m_charInfo->m_rotation.z = 0.0f;
    m_model = fn_8015F800(RESOURCE_STAGE_GADGET, "FOOTINGROTATE.BIN");
    m_model->fn_80162A68(0, 0);
    m_model->fn_80161F08("col", boost::weak_ptr<CharInfo>(m_charInfo));
    UpdatePosition();
    UpdateModelMatrix();
}

/* Matching workaround: auto_inline around this destructor, as for RollCircleObj's. The original
 * keeps checked_delete<T> out of line and emits this destructor at its definition; with the stock
 * GC/2.7 compiler and -inline noauto that needs auto_inline here. A tooling constraint, not a
 * claim about the original source; revisit with RollCircleObj's. */
#pragma auto_inline on
ElecFootingRotateObj::~ElecFootingRotateObj() {}
#pragma auto_inline reset

void ElecFootingRotateObj::Update(float dt) {
    UpdatePosition();
    UpdateModelMatrix();
    m_model->fn_80162FB0(dt);
}

void ElecFootingRotateObj::Reset() {
    UpdatePosition();
    UpdateModelMatrix();
    m_model->fn_80162EF4();
    m_model->fn_8016108C();
}

void ElecFootingRotateObj::UpdatePosition() {
    float angle = m_holder->m_angle + m_angle;
    /* The offset from the centre: the radius along -z, turned about y by the footing's angle. */
    Vector3 offset = RotateY(Vector3(0.0f, 0.0f, -m_holder->m_params.radius), angle);
    Vector3 previous = m_charInfo->m_position;
    m_charInfo->m_position = m_holder->m_position + offset;
    m_charInfo->m_rotation.y = angle;
    m_charInfo->field_0x18 = m_charInfo->m_position - previous;
}

void ElecFootingRotateObj::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix(Matrix34::Translation(m_charInfo->m_position));
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->fn_801633DC(&matrix);
    }
}

const char *ElecFootingRotate::s_name = "ElecFootingRotate";

extern "C" void fn_802DD28C(void) {
    fn_8006B474("FOOTINGROTATE.BIN", 1);
}

extern "C" void fn_802DD288(void) {}

void ElecFootingRotate::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new ElecFootingRotate(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), owner);
}

ElecFootingRotate::ElecFootingRotate(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : Gadget(parent, owner) {
    m_name = s_name;
    m_objs.clear();
    ReadOwner(owner);
    CreateObjs();
}

ElecFootingRotate::~ElecFootingRotate() {}

void ElecFootingRotate::UpdateBody(float dt) {
    m_angle += m_params.circleSpeed * dt;

    for (ObjList::iterator it = m_objs.begin(); it != m_objs.end(); it++) {
        (*it)->Update(dt);
    }
}

/* ReadOwner restarts the circle angle from the owner's y rotation, also when the footings are
 * kept. */
void ElecFootingRotate::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    ObjList::iterator it;
    u32 objNum = m_params.objNum;

    ReadOwner(owner);

    if (objNum != m_params.objNum) {
        CreateObjs();
    }

    for (it = m_objs.begin(); it != m_objs.end(); it++) {
        (*it)->Reset();
    }
}

void ElecFootingRotate::ReadOwner(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9F14(owner, &m_position);
    UnkRotation3 rotation(0.0f, 0.0f, 0.0f);
    fn_800C9ED4(owner, &rotation);
    m_angle = rotation.y;
    fn_800C9DBC(owner, &m_params, sizeof(m_params));
    m_params.radius = MetersToUnits(m_params.radius);
    m_params.circleSpeed = DegreesToRadians(m_params.circleSpeed);
}

/* Each footing allocation must succeed: the result is pushed into m_objs without a test, and
 * UpdateBody and ResetFromOwner dereference every entry. */
void ElecFootingRotate::CreateObjs() {
    m_objs.clear();

    for (u32 i = 0; i < m_params.objNum; i++) {
        m_objs.push_back(
            boost::shared_ptr<ElecFootingRotateObj>(new ElecFootingRotateObj(m_owner, this, i)));
    }
}

static GadgetParamInfo s_paramInfo[] = {
    {2, "OBJ_NUM", 4, 1, 0x20, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {4, "RADIUS m", 0, 0, 0, 20.0f, 1.0f, 65536.0f, fn_800CBC20, 0},
    {4, "CIRCLE_SPD deg/sec", 0, 0, 0, 0.0f, -1080.0f, 1080.0f, fn_800CBC20, 0},
    {0},
};

GadgetTypeInfo lbl_80558E60 = {
    "ELEC_FOOTINGROTATE",
    fn_802DD28C,
    fn_802DD288,
    ElecFootingRotate::Create,
    0,
    0,
    0x7EB,
    1,
    0,
    20,
    s_paramInfo,
};
