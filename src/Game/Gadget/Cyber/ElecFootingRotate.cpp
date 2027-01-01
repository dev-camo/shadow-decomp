/* The ELEC_FOOTINGROTATE gadget: ElecFootingRotate and its ElecFootingRotateObj footings (class
 * names from RTTI), which turn on a circle around the gadget. File name inferred from the class.
 * Method names marked "(name inferred)" are not original; they follow the RollCircle gadget, whose
 * objects move the same way. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Gadget/Gadget.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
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
    ElecFootingRotateObj(SetAdapter *owner, ElecFootingRotate *holder, u32 index);
    ~ElecFootingRotateObj();

    /* Moves the footing to its place on the holder's circle, gives it the circle angle as its y
     * rotation and stores its movement in the character info's m_velocity (name inferred). */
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
    /* 0x0C */ SetAdapter *m_owner;
    /* 0x10 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x18 */ boost::shared_ptr<GadgetModelInfo> m_model;
};
CHECK_SIZEOF(ElecFootingRotateObj, 0x20);

/* The gadget (0x58 bytes, the size that Create allocates): its footings turn around the owner's
 * position at CIRCLE_SPD, starting from the owner's y rotation. */
class ElecFootingRotate : public Gadget {
  public:
    typedef std::list<boost::shared_ptr<ElecFootingRotateObj> > ObjList;

    ElecFootingRotate(Task *parent, SetAdapter *owner);
    virtual ~ElecFootingRotate();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Descriptor hooks (names inferred): Initialize loads "FOOTINGROTATE.BIN"; Finalize does
     * nothing. */
    static void Initialize();
    static void Finalize();
    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);

    /* Reads the position, the rotation and the parameters from the owner. Only the rotation's y is
     * kept, as the circle's starting angle; the radius is converted to game units and the speed to
     * radians per second (name inferred). The owner must be live and its record must hold a
     * 0xC-byte parameter block: on a size mismatch SetAdapter::GetParams only sets FLAG_ERROR and
     * copies nothing, and the conversions then run on uninitialised parameters (construction)
     * or on the already converted ones again (reset), as in the original. */
    void ReadOwner(SetAdapter *owner);
    /* Replaces the footings with OBJ_NUM new ones (name inferred). */
    void CreateObjs();

    static const char *s_name;

    /* 0x30 */ Vector3 m_position;
    /* The circle's current angle in radians, advanced by UpdateBody. */
    /* 0x3C */ float m_angle;
    /* 0x40 */ ElecFootingRotateParams m_params;
    /* 0x4C */ ObjList m_objs;
};
CHECK_SIZEOF_GC(ElecFootingRotate, 0x58);
CHECK_SIZEOF_PS2(ElecFootingRotate, 0x60);

/* m_holder's m_params.objNum is not zero here: CreateObjs creates footings only for indices below
 * it. The character info and the model that CreateGadgetCharInfo and CreateGadgetModelInfo return
 * are used without a null test, here and in Update and Reset; only UpdateModelMatrix tests the
 * model. */
ElecFootingRotateObj::ElecFootingRotateObj(SetAdapter *owner, ElecFootingRotate *holder, u32 index)
    : m_index(index), m_holder(holder), m_owner(owner) {
    m_angle = index * (DegreesToRadians(360.0f) / m_holder->m_params.objNum);
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_FOOTING_MOVABLE, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_rotateOrder = ROTATE_ORDER_ZXY;
    m_charInfo->m_rotation.x = m_charInfo->m_rotation.z = 0.0f;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "FOOTINGROTATE.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    UpdatePosition();
    UpdateModelMatrix();
}

ElecFootingRotateObj::~ElecFootingRotateObj() {}

void ElecFootingRotateObj::Update(float dt) {
    UpdatePosition();
    UpdateModelMatrix();
    m_model->Update(dt);
}

void ElecFootingRotateObj::Reset() {
    UpdatePosition();
    UpdateModelMatrix();
    m_model->UpdateMotion();
    m_model->DrawDebug();
}

void ElecFootingRotateObj::UpdatePosition() {
    float angle = m_holder->m_angle + m_angle;
    /* The offset from the centre: the radius along -z, turned about y by the footing's angle. */
    Vector3 offset = RotateY(Vector3(0.0f, 0.0f, -m_holder->m_params.radius), angle);
    Vector3 previous = m_charInfo->m_position;
    m_charInfo->m_position = m_holder->m_position + offset;
    m_charInfo->m_rotation.y = angle;
    m_charInfo->m_velocity = m_charInfo->m_position - previous;
}

void ElecFootingRotateObj::UpdateModelMatrix() {
    if (m_model) {
        Matrix34 matrix(Matrix34::Translation(m_charInfo->m_position));
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
}

const char *ElecFootingRotate::s_name = "ElecFootingRotate";

void ElecFootingRotate::Initialize() {
    RequestResource("FOOTINGROTATE.BIN", REQUEST_BIN);
}

void ElecFootingRotate::Finalize() {}

void ElecFootingRotate::Create(SetAdapter *owner) {
    new ElecFootingRotate(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

ElecFootingRotate::ElecFootingRotate(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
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
void ElecFootingRotate::ResetFromOwner(SetAdapter *owner) {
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

void ElecFootingRotate::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_position);
    Angle3 rotation;
    owner->GetRotation(&rotation);
    m_angle = rotation.y;
    owner->GetParams(&m_params, sizeof(m_params));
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
    {PARAM_UINT32, "OBJ_NUM", 4, 1, 32, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "RADIUS m", 0, 0, 0, 20.0f, 1.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "CIRCLE_SPD deg/sec", 0, 0, 0, 0.0f, -1080.0f, 1080.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_elecFootingRotateGadgetTypeInfo = {
    "ELEC_FOOTINGROTATE",
    ElecFootingRotate::Initialize,
    ElecFootingRotate::Finalize,
    ElecFootingRotate::Create,
    0,
    0,
    0x7EB,
    1,
    0,
    20,
    s_paramInfo,
};
