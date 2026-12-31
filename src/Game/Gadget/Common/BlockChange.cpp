/* The BlockChange gadget (class described in BlockChange.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Gadget/Common/BlockChange.h"
#include "Game/Common/CharInfo.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Player/Player.h"
#include "Game/System/TBlockManage.h"
#include "Game/Common/TaskManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionResultList.h"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

const char *BlockChange::s_name = "BlockChange";

void BlockChange::Initialize() {}

void BlockChange::Finalize() {}

void BlockChange::Create(SetAdapter *owner) {
    new BlockChange(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

BlockChange::BlockChange(Task *parent, SetAdapter *owner) : Task(parent) {
    m_name = s_name;
    if (owner) {
        m_owner = owner;
        m_owner->AttachTask(this);
    }
    ReadOwner(m_owner);
    m_colli = CharaColliManagerSingleton::Instance()->CreateSphere(
        m_position, m_params.radius, 0xC0100, CULLING_GROUP_TRIGGER, 0x35, g_noOwner, g_zeroVector);
}

BlockChange::~BlockChange() {
    if (m_colli) {
        CharaColliManagerSingleton::Instance()->Release(&m_colli);
    }
    if (m_owner) {
        m_owner->DetachTask();
        m_owner = 0;
    }
}

void BlockChange::ProcessHits(float) {
    CollisionResultList *hits = m_colli->GetHits();
    CollisionResultIterator iterator;

    for (iterator = hits->Begin(); iterator != hits->End(); iterator++) {
        boost::weak_ptr<CharaColliBase> target = (*iterator)->GetTarget();

        if (boost::shared_ptr<CharaColliBase> collider = target.lock()) {
            boost::weak_ptr<CharInfo> ownerRef =
                CharaColliManagerSingleton::Instance()->GetOwner(collider);

            if (boost::shared_ptr<CharInfo> charInfo = ownerRef.lock()) {
                /* The original tests the pointer again here (USA (GUPE8P) 0x800ED67C), after the
                 * lock's own test. */
                CharInfo *info = charInfo.get();

                if (info && info->GetCategory() == CharInfo::CATEGORY_PLAYER) {
                    Player::Player *player = dynamic_cast<Player::Player *>(info);

                    if (player && player->GetUserID() >= 0) {
                        TBlockManage *blockManager = TBlockManage::s_instances[player->GetUserID()];

                        if (blockManager) {
                            for (int i = 0; i < 4; i++) {
                                if (m_params.blocks[i] >= 0) {
                                    if (m_params.onOff != 0) {
                                        blockManager->RequestBlock(m_params.blocks[i],
                                                                   TBlockManage::REQUEST_INSIDE);
                                    } else {
                                        blockManager->RequestBlock(m_params.blocks[i],
                                                                   TBlockManage::REQUEST_OUTSIDE);
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

void BlockChange::Update(float dt) {
    if (m_owner) {
        if (m_owner->IsEditing() && m_owner->IsChanged()) {
            /* The original reads the position twice: here and again in ReadOwner (0x800ED490,
             * 0x800ED4A0). */
            m_owner->GetPosition(&m_position);
            ReadOwner(m_owner);
            m_colli->SetPosition(m_position);
            m_colli->SetSize(m_params.radius, 0.0f, 0.0f, -2);
            m_owner->ClearChanged();
        }

        if (m_owner->MustFinish()) {
            Finish();
            return;
        }
        if (m_owner->IsOutOfRange()) {
            Finish();
            return;
        }
    }
    ProcessHits(dt);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "Type", 0, 0, 0, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "On/Off", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "Radius", 0, 0, 0, 10.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINT32, "BLOCK", -1, -1, 99, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "BLOCK", -1, -1, 99, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "BLOCK", -1, -1, 99, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "BLOCK", -1, -1, 99, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_blockChangeGadgetTypeInfo = {
    "BlockChange",
    BlockChange::Initialize,
    BlockChange::Finalize,
    BlockChange::Create,
    0,
    0,
    0x59,
    1,
    0,
    10,
    s_paramInfo,
};
