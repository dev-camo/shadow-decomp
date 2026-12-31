/* The warp holes (class names from RTTI; the gadget's descriptor is "WARP_HOLE"): SetWarpHole is
 * the hole and ManagerTask the task that warps a character to the partner hole (behaviour in the
 * class comments). File name inferred from the namespace. Method names marked "(name inferred)"
 * in the header are not original. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first).
 *
 * The character info's command handler is a boost::function object built with
 * boost::bind(&SetWarpHole::OnCommand, this, _1); its manager, invoker and copy functions come from
 * the boost headers. */
#include <cstring>
#include "Game/Gadget/Common/WarpHole.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/Common/DebugMissionClearCollision.h"
#include "Game/Gadget/GadgetCommand.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Peripheral/PadStatusChecker.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Set/SetAdapter.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/System/TBlockManage.h"
#include "Game/Common/TPauseManager.h"
#include "Game/System/Singleton.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Set/SetManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "layout_check.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Fade::FadeManager;

namespace WarpHole {

/* Whether a warp with a given com id is under way (names inferred). An enum: an entry of the table
 * below takes four bytes here and one byte in the PS2 release (SLUS-21261), whose clearing
 * functions at 0x364CC0 and 0x364CD0 clear 0x100 bytes. */
enum WarpState {
    WARP_STATE_IDLE = 0,
    WARP_STATE_BUSY = 1,
};

/* A table of one entry per com id (all names inferred; the class has no RTTI). A ManagerTask
 * created with a com id of 0 or more makes that entry busy, and idle when it is destroyed. The
 * class is defined here and not in WarpHole.h because its instance pointer is in this file's .sbss
 * (0x805EEE28); SavePoint.cpp is linked before this file and includes WarpHole.h, so with the class
 * in the header the pointer would be in SavePoint.cpp's. */
class WarpStateTable : public Sonicteam::System::Singleton<WarpStateTable> {
  public:
    /* Matching workaround: this empty constructor is inferred. CreateStatic's Create (0x80129504)
     * constructs the object with no code, and without a constructor the compiler expands Create in
     * the accessor. Revisit when a source for the original class is found. */
    WarpStateTable() {}
    /* Empty; the static instance registers it for destruction at exit. */
    ~WarpStateTable() {}

    /* Both make every entry idle. The descriptor's hooks of the same names call them. */
    void Finalize();
    void Initialize();

    /* Makes every entry idle. Matching workaround: an inferred inline member (name inferred).
     * Initialize and Finalize are short enough to be expanded, but they stay calls in the
     * descriptor's hooks (0x801295A4 and 0x801294BC), which the compiler does only to a function
     * with a call that could be expanded as well. Revisit if the original class is found. */
    void Clear() {
        memset(m_busy, 0, sizeof(m_busy));
    }

    /* 0x000 */ WarpState m_busy[256];
};
CHECK_SIZEOF(WarpHole::WarpStateTable, 0x400);

/* Walks the owners with the com id of the search's owner and, for the first other owner of kind
 * 0x1F (also the id in this file's descriptor; that both mean the warp hole is inferred), copies
 * that owner's position and the user into the search and sets m_found. Nothing happens when search
 * is null or has no owner (behaviour inferred; the original name is unknown). */
static void FindPartner(boost::shared_ptr<CharInfo> user, PartnerSearch *search) {
    if (search && search->m_owner) {
        s32 comId;

        search->m_owner->GetComId(&comId);

        for (SetAdapter *owner = SetManager::Instance()->GetAdapters(comId); owner;
             owner = owner->m_next) {
            if (owner != search->m_owner && owner->GetKind() == 0x1F) {
                owner->GetPosition(&search->m_position);
                search->m_user = user;
                search->m_found = true;
                return;
            }
        }
    }
}

const char *SetWarpHole::s_name = "SetWarpHole";

SetWarpHole::SetWarpHole(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_WARP_HOLE, CharInfo::CATEGORY_GADGET, "SetWarpHole");
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&SetWarpHole::OnCommand, this, _1));
    ReadOwner(m_owner);
    m_effect = PlayCommonEffect(&m_charInfo->m_position, COMMON_EFFECT_WARP);

    {
        boost::shared_ptr<CharaColliBase> colli =
            CharaColliManagerSingleton::Instance()->CreateSphere(
                m_charInfo, 20.0f, 0, CULLING_GROUP_TRIGGER, 0, g_zeroVector);

        m_charCollision = CreateGadgetCharCollision(colli);
    }

    UpdateEffect();
}

SetWarpHole::~SetWarpHole() {
    StopEffect();
}

void SetWarpHole::UpdateBody(float dt) {
    m_charCollision->Update(dt);

    switch (m_state) {
    case STATE_START:
        m_state = STATE_ACTIVE;
        break;
    /* OnCommand acts in this state; an update has nothing to do. */
    case STATE_ACTIVE:
        break;
    case STATE_WAITING: {
        /* Matching workaround: the original loads the com id before it has the table (USA
         * 0x8012A24C, PS2 0x365038). With m_comId as the subscript it is loaded after the call of
         * Instance, as for the two stores in ManagerTask, and 13 of the 40 instructions differ.
         * Revisit if the original form of the test is found. */
        s32 comId = m_comId;
        if (WarpStateTable::Instance()->m_busy[comId] == WARP_STATE_IDLE) {
            m_state = STATE_ACTIVE;
        }
        break;
    }
    case STATE_FINISHED:
        Deactivate();
        Finish();
        break;
    }
}

void SetWarpHole::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateEffect();
}

void SetWarpHole::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
    m_state = STATE_START;
    field_0x4C.Clear();
}

void SetWarpHole::UpdateEffect() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        effect->SetBasePosition(m_charInfo->m_position);
    }
}

void SetWarpHole::StopEffect() {
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect(m_effect.lock());

        effect->Deactivate();
    }
}

void SetWarpHole::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_USE:
        if (m_state == STATE_ACTIVE) {
            if (boost::shared_ptr<CharInfo> user =
                    static_cast<UseCommand &>(command).m_user.lock()) {
                PartnerSearch search;

                search.m_self = m_charInfo;
                search.m_owner = m_owner;
                FindPartner(user, &search);

                if (search.m_found) {
                    boost::shared_ptr<Player::Player> player =
                        boost::dynamic_pointer_cast<Player::Player>(user);

                    if (player) {
                        ManagerTask::Create(search.m_position, player, m_comId);
                    }
                }
            }
        }
        break;
    }
}

void WarpStateTable::Initialize() {
    Clear();
}

void WarpStateTable::Finalize() {
    Clear();
}

const char *ManagerTask::s_name = "ManagerTask";

ManagerTask::ManagerTask(Task *parent, const Vector3 &position,
                         const boost::shared_ptr<Player::Player> &user, int comId)
    : Task(parent) {
    m_name = s_name;
    m_position = position;
    m_user = user;
    m_comId = comId;
    m_state = STATE_START;

    if (m_comId >= 0) {
        WarpStateTable::Instance()->m_busy[m_comId] = WARP_STATE_BUSY;
        m_warpFlags.Set(FLAG_HAS_COM_ID);
    }

    user->ReceiveCommand(new ClrVelocityCommand(4));
    user->ReceiveCommand(new Player::StartExternalControlCommand(0, 4));

    g_gameState.currentStage.SetStopped(true);

    TPauseManager::Instance()->Disable();
    m_warpFlags.Reset(FLAG_ARRIVED);
}

ManagerTask::~ManagerTask() {
    if (m_warpFlags.Test(FLAG_HAS_COM_ID)) {
        WarpStateTable::Instance()->m_busy[m_comId] = WARP_STATE_IDLE;
    }

    if (StageActionManager::Instance()->m_actionId != StageAction::Goal) {
        /* USA asks the save messages here (SaveMessageManager), Japan and PAL those of the pads. */
#if defined(VERSION_GUPE8P)
        if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()
                ->IsHidden()) {
#else
        if (PjsError::PadStatusChecker::GetState() != 1) {
#endif
            g_gameState.currentStage.SetStopped(false);
        }
    }

    TPauseManager::Instance()->Enable();
}

void ManagerTask::Update(float dt) {
    if (!Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->IsHidden()) {
        TPauseManager::Instance()->Enable();
    }

    switch (m_state) {
    case STATE_START:
        FadeManagerSingleton::Instance()->FadeOut(TRUE, TRUE, 1.0f);
        m_state = STATE_FADING_OUT;
        AudioManager::Instance()->Play(SE_SY20_WARPIN, 0, 0);
        break;
    case STATE_FADING_OUT:
        if (FadeManagerSingleton::Instance()->GetState() == FadeManager::STATE_COVERED) {
            boost::shared_ptr<Player::Player> user = m_user.lock();

            if (user) {
                WarpCharacter(m_user, m_position, user->m_rotation);

                if (TBlockManage::s_instances[0]) {
                    TBlockManage::s_instances[0]->m_waitFrames = 2;
                }
            }

            m_state = STATE_WARPED;
            m_counter = 0;
        }
        break;
    case STATE_WARPED:
        if (m_counter == 1) {
            TBlockManage *blockManager = TBlockManage::s_instances[0];

            if (blockManager) {
                blockManager->ForceUpdate();
                blockManager->m_waitFrames = 2;
            }

            m_state = STATE_LOADING;
        }
        m_counter++;
        break;
    case STATE_LOADING: {
        boost::shared_ptr<Player::Player> user = m_user.lock();
        TBlockManage *blockManager = TBlockManage::s_instances[0];

        if (blockManager && !(blockManager->m_loading | (blockManager->m_waitFrames != 0))) {
            if (user) {
                user->ReceiveCommand(new Player::EndExternalControlCommand(4));
            }

            FadeManagerSingleton::Instance()->FadeIn(TRUE, 0.0f);
            AudioManager::Instance()->Play(SE_SY21_WARPOUT, 0, 0);
            m_state = STATE_ARRIVED;
            m_warpFlags.Set(FLAG_ARRIVED);
        } else if (user) {
            WarpCharacter(m_user, m_position, user->m_rotation);
        }
        break;
    }
    case STATE_ARRIVED:
        if (!m_warpFlags.Test(FLAG_HAS_COM_ID)) {
            Finish();
        }
        break;
    }

    if (m_warpFlags.Test(FLAG_ARRIVED) && m_warpFlags.Test(FLAG_HAS_COM_ID) && !m_user.expired()) {
        if (IsPlayerOnGround(m_user.lock())) {
            Finish();
        }
    }
}

void ManagerTask::Create(const Vector3 &position, const boost::shared_ptr<Player::Player> &user,
                         int comId) {
    new ManagerTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), position, user, comId);
}

void ManagerTask::Create(const Vector3 &position, const boost::shared_ptr<Player::Player> &user) {
    Create(position, user, -1);
}

} // namespace WarpHole

void WarpHole::SetWarpHole::Initialize() {
    WarpHole::WarpStateTable::Instance()->Initialize();
}

void WarpHole::SetWarpHole::Finalize() {
    WarpHole::WarpStateTable::Instance()->Finalize();
}

void WarpHole::SetWarpHole::Create(SetAdapter *owner) {
    new SetWarpHole(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_warpHoleGadgetTypeInfo = {
    "WARP_HOLE",
    WarpHole::SetWarpHole::Initialize,
    WarpHole::SetWarpHole::Finalize,
    WarpHole::SetWarpHole::Create,
    0,
    0,
    0x1F,
    1,
    0,
    10,
    0,
};
