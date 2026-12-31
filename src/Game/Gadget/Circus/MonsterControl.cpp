/* The MonsterControl gadget (class and behaviour described in MonsterControl.h). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Gadget/Circus/MonsterControl.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CharInfoTable.h"
#include "Game/Gadget/GadgetCollision.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Gadget/Circus/MonsterCharInfo.h"
#include "Game/Common/TaskManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;

const char *MonsterControl::s_name = "MonsterControl";

MonsterControl::MonsterControl(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    ReadOwner(owner);

    /* The scaled lengths go unhalved into the argument where RainEffect passes half of its sizes,
     * so whether X_LENGTH, Y_LENGTH and Z_LENGTH are full or half lengths is not known. */
    Vector3 lengths(m_params.xLength, m_params.yLength, m_params.zLength);

    boost::shared_ptr<CharaColliBase> colli = CharaColliManagerSingleton::Instance()->CreateBox(
        m_position, lengths, m_rotation, ROTATE_ORDER_XYZ, 0x100, CULLING_GROUP_TRIGGER, 0,
        g_noOwner, g_zeroVector, g_zeroRotation, ROTATE_ORDER_XYZ);
    m_charCollision = CreateGadgetCharCollision(colli);

    m_charCollision->m_collisionCallback =
        GadgetColliDetectCallback(boost::bind(&MonsterControl::OnCollision, this, _1));
    m_charCollision->EnableCollisionCallbacks();
}

MonsterControl::~MonsterControl() {}

void MonsterControl::Initialize() {}

void MonsterControl::Finalize() {}

void MonsterControl::Create(SetAdapter *owner) {
    new MonsterControl(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void MonsterControl::UpdateBody(float dt) {
    if (m_charCollision) {
        m_charCollision->Update(dt);
    }
}

void MonsterControl::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateColli();

    if (m_charCollision) {
        m_charCollision->DrawDebug();
    }
}

void MonsterControl::ReadOwner(SetAdapter *owner) {
    owner->GetParams(&m_params, sizeof(m_params));
    m_params.xLength = MetersToUnits(m_params.xLength);
    m_params.yLength = MetersToUnits(m_params.yLength);
    m_params.zLength = MetersToUnits(m_params.zLength);
    owner->GetPosition(&m_position);
    owner->GetRotation(&m_rotation);
}

void MonsterControl::UpdateColli() {
    if (m_charCollision) {
        m_charCollision->m_colli->SetPosition(m_position);
        m_charCollision->m_colli->SetRotation(m_rotation);
        m_charCollision->m_colli->SetSize(m_params.xLength, m_params.yLength, m_params.zLength, -2);
    }
}

void MonsterControl::OnCollision(ColliDetectArgs &args) {
    if (IsTouchedByPlayerCharacter(args.m_hits)) {
        CharInfoNode *node = CharInfoTableSingleton::Instance()->Find(CharInfo::ID_MONSTER);

        if (node) {
            boost::shared_ptr<MonsterCharInfo> monster =
                boost::static_pointer_cast<MonsterCharInfo>(node->charInfo.lock());

            if (monster) {
                monster->OnControl(m_params.kind, this);
            }
        }
    }
}

void MonsterControl::DisableCollision() {
    if (m_charCollision) {
        m_charCollision->DisableCollisionCallbacks();
    }
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "0:START 1:MISS 2:END", MonsterControlParams::KIND_START,
     MonsterControlParams::KIND_START, MonsterControlParams::KIND_END, 0.0f, 0.0f, 0.0f,
     GetParamName, 0},
    {PARAM_SINGLE, "X_LENGTH m", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Y_LENGTH m", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Z_LENGTH m", 0, 0, 0, 10.0f, 0.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_monsterControlGadgetTypeInfo = {
    "MonsterControl",
    MonsterControl::Initialize,
    MonsterControl::Finalize,
    MonsterControl::Create,
    0,
    0,
    0xBC8,
    1,
    0,
    10,
    s_paramInfo,
};
