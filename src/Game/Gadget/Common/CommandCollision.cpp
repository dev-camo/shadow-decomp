#include "Game/Gadget/Common/CommandCollision.h"

#include "Game/Collision/CharaColliBase.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/SwitchManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Math/Geometry.h"
#include "boost/bind.hpp"

namespace {

static const Vector3 s_defaultBoxSize(30.0f, 15.0f, 20.0f);

} // namespace

namespace CommandCollision {

const char *CommandCollision::s_name = "CommandCollision";

CommandCollision::CommandCollision(Task *parent, SetAdapter *owner, int group)
    : Gadget(parent, owner) {
    m_name = s_name;
    owner->GetParams(&m_params, sizeof(m_params));
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_COMMAND_COLLISION, CharInfo::CATEGORY_GADGET, s_name);

    {
        Vector3 size = s_defaultBoxSize;
        boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> colli =
            CharaColliManagerSingleton::Instance()->CreateBox(m_charInfo, size, 0x40000, group, 0,
                                                              g_zeroVector, g_zeroRotation,
                                                              ROTATE_ORDER_XYZ);
        m_charCollision = CreateGadgetCharCollision(colli);
        m_charCollision->m_collisionCallback =
            GadgetColliDetectCallback(boost::bind(&CommandCollision::OnColliDetect, this, _1));
        m_charCollision->m_colli->SetSize(m_params.m_x, m_params.m_y, m_params.m_z, -2);
    }

    ReadOwner(owner);
}

CommandCollision::~CommandCollision() {}

void CommandCollision::UpdateBody(float dt) {
    if (m_charCollision) {
        m_charCollision->Update(dt);
    }

    switch (m_state) {
    case STATE_START:
        m_state = STATE_ACTIVE;
        break;
    case STATE_ACTIVE:
        if (m_comId > 0 && SwitchManager::Instance()->GetState(m_comId) == 1) {
            m_flags.Set(FLAG_TRIGGERED);
        }
        if (m_flags.Test(FLAG_TRIGGERED)) {
            m_state = STATE_FINISHED;
        }
        break;
    case STATE_FINISHED:
        Deactivate();
        Finish();
        break;
    }
}

void CommandCollision::UpdateDebug(float dt) {
    (void)dt;
    if (m_charCollision) {
        m_charCollision->DrawDebug();
    }
}

void CommandCollision::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    if (m_charCollision) {
        m_charCollision->m_colli->SetSize(m_params.m_x, m_params.m_y, m_params.m_z, -2);
        m_charCollision->DrawDebug();
    }
}

void CommandCollision::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_state = STATE_START;
    m_flags.Clear();
}

void CommandCollision::OnColliDetect(ColliDetectArgs &args) {
    if (!m_callback.IsEmpty() && !m_flags.Test(FLAG_TRIGGERED)) {
        Args callbackArgs;
        callbackArgs.m_detectArgs = &args;
        callbackArgs.m_params = &m_params;
        callbackArgs.m_flags = &m_flags;
        m_callback(callbackArgs);
    }
}

} // namespace CommandCollision
