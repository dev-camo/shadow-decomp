/* The SavePoint gadget (classes described in Game/SavePoint.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The command handler, the collision callback and the two callbacks of the SavePointSelectTask
 * are boost::function objects built with boost::bind(&SavePoint::method, this, _1); their
 * managers, invokers and copy functions come from the boost headers. */
/* Matching workaround: the unit's .data holds the base lists of the type records of TNumEdit's
 * and CharaColliBase's derived classes, which these two headers emit through their stand-in
 * inline functions (see TNumEdit.h). TNumEdit.h comes before CharaColliBaseCharInfo.h, in the
 * order their names appear in the unit's .rodata. Revisit when the original inline functions or
 * their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/SavePoint.h"
#include "Game/BASwitch.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/DebugMissionClearCollision.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/SavePointSelect.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/Player.h"
#include "Game/GameState.h"
#include "Game/GadgetCharCollision.h"
#include "Game/MissionManager.h"
#include "Game/UnkManager_8006F754.h"
#include "Game/UnkManager_80074470.h"
#include "Game/StageStatus.h"
#include "Game/SwitchManager.h"
#include "Game/SaveMessageManager.h"
#include "Game/UnkManager_80117578.h"
#include "Game/TPauseManager.h"
#include "Game/Singleton.h"
#include "Game/AudioManager.h"
#include "Game/WarpHole.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_801A1FA0.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/NpcManage.h"
#include "Game/UnkManager_80074194.h"
#include "Game/SetManager.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The height above the gadget, in its frame, of the position that a save records (name
 * inferred). */
static const float s_saveHeight = MetersToUnits(1.0f);

/* What the hit callback needs to know about the gadget (placeholder name): its character info and
 * its "priority" parameter, and, as output, whether the callback saved. */
struct UnkSaveContext_80118F68 {
    UnkSaveContext_80118F68() : m_priority(0), m_saved(false) {}

    /* 0x00 */ boost::weak_ptr<GadgetCharInfo> m_charInfo;
    /* 0x08 */ const s32 *m_priority;
    /* 0x0C */ bool m_saved;
};
CHECK_SIZEOF(UnkSaveContext_80118F68, 0x10);

namespace SavePoint {

const char *PauseWatch::s_name = "PauseWatch::PauseWatch";

PauseWatch::PauseWatch(Task *parent, UnkBitFlags_80014E04 *flags) : Task(parent) {
    m_name = s_name;
    m_gadgetFlags = flags;
    SetUpdateWhilePaused();
}

PauseWatch::~PauseWatch() {
    m_gadgetFlags = 0;
}

void PauseWatch::Update(float dt) {
    if (m_gadgetFlags != 0 && g_gameState.isPaused) {
        m_gadgetFlags->Reset(0);
        m_gadgetFlags->Reset(1);
    }
}

} // namespace SavePoint

/* The callback that fn_8015AA84 calls for a character info it takes from the hits. Only infos whose
 * fn_80078B4C (vtable offset 0x28, called at 0x8015ABA4) returns true reach it; for the others
 * fn_8015AA84 skips the call (0x8015ABAC). It does nothing when there is no context or the
 * context's m_saved is set. While the gadget's character info is alive, it transforms the point (0,
 * s_saveHeight, 0) by the gadget's position and its y, x and z rotations, passes that point, the
 * gadget's rotation and the "priority" parameter to SavePoints::Save, and passes sound 0xE013 to
 * AudioManager::Play even when SavePoints::Save rejects the index. Whether or not that info is
 * alive, it then calls fn_80074AEC and fn_8016DFF8 for their managers, SetManager::Save, the
 * fn_801A23F4 method of the Unk801A2AF4 instance and SwitchManager::Save, and passes the character
 * to fn_8015F6EC with 6, 1 and 1 when player 0 has 100 rings or more, with 0, 20 and 1 for 50 or
 * more and with 0, 10 and 1 for 0 or more (nothing for a negative count). Last it calls
 * BASwitch::SaveSwitches and sets m_saved (behaviour inferred). */
static void fn_80118F68(boost::shared_ptr<CharInfo> hit, void *arg) {
    UnkSaveContext_80118F68 *context = static_cast<UnkSaveContext_80118F68 *>(arg);

    if (context != 0 && !context->m_saved) {
        if (boost::shared_ptr<GadgetCharInfo> info = context->m_charInfo.lock()) {
            Vector3 position(0.0f, s_saveHeight, 0.0f);
            Matrix34 matrix;

            matrix.SetIdentity();
            matrix.Translate(info->m_position);
            matrix.RotateY(info->m_rotation.y);
            matrix.RotateX(info->m_rotation.x);
            matrix.RotateZ(info->m_rotation.z);
            position = matrix * position;
            StageStatus::Instance()->m_savePoints.Save(position, info->m_rotation,
                                                       *context->m_priority);
            AudioManager::Instance()->Play(0xE013, 0, 0);
        }

        fn_80074AEC(UnkManager_8006F754::Instance());
        MissionManager::Instance()->fn_8016DFF8();
        SetManager::Instance()->Save();
        Singleton<Unk801A2AF4, CreateStatic<Unk801A2AF4> >::Instance()->fn_801A23F4();
        SwitchManager::Instance()->Save();

        int value = StageStatus::Instance()->GetPlayer(0)->m_rings.Get();

        if (value >= 100) {
            fn_8015F6EC(hit, 6, 1, 1);
        } else if (value >= 50) {
            fn_8015F6EC(hit, 0, 20, 1);
        } else if (value >= 0) {
            fn_8015F6EC(hit, 0, 10, 1);
        }

        BASwitch::SaveSwitches();
        context->m_saved = true;
    }
}

namespace SavePoint {

const char *SavePoint::s_name = "SavePoint";

SavePoint::SavePoint(Task *parent, SetAdapter *owner) : Gadget(parent, owner), m_priority(0) {
    m_name = s_name;
    m_charInfo = fn_8015CD90(12, 4);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&SavePoint::OnCommand, this, _1));

    ReadOwner(owner);

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, 0xDC);
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&SavePoint::OnCollision, this, _1));

    UpdateModelMatrix();
    new PauseWatch(this, &m_flags);
}

SavePoint::~SavePoint() {}

void SavePoint::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }

    if (m_secondModel.get() != 0) {
        m_secondModel->Update(dt);
    }

    switch (m_state) {
    case 0: {
        u32 ownerFlags;

        m_owner->GetFlags(&ownerFlags);

        if (ownerFlags & SetAdapter::FLAG_TYPE_SPECIFIC) {
            if (m_secondModel.get() == 0) {
                m_secondModel = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, 0xDC);
                m_secondModel->CreateModel(1, 0);
                UpdateModelMatrix();
            }

            m_state = 2;
        } else {
            m_state = 1;
        }
        break;
    }

    case 2:
        if (m_flags.Test(1)) {
            if (CanSave()) {
                if (SavePointSelect::HasCheckpointFile() &&
                    StageStatus::Instance()->m_savePoints.CountSaved() > 0) {
                    Task *parent = TaskManager::Instance()->GetTaskRoot(11);
                    SavePointSelect::SavePointSelectTask *task =
                        new SavePointSelect::SavePointSelectTask(parent, m_priority);

                    task->m_onSelect = SavePointSelect::SelectCallback(
                        boost::bind(&SavePoint::OnSelect, this, _1));
                    task->m_onCancel = SavePointSelect::SelectCallback(
                        boost::bind(&SavePoint::OnCancel, this, _1));
                    m_state = 3;
                    g_gameState.currentStage.SetStopped(true);
                    m_flags.Reset(1);

                    TPauseManager::Instance()->Disable();
                }
            } else {
                m_flags.Reset(1);
            }
        }
        break;

    /* Matching workaround: the switch also lists states 1 and 3, which this function stores (USA
     * 0x80117E40 for 1, 0x80117FE0 for 3) and in which an update does nothing more. Listing them
     * gives the original's comparison order; without them the function is 2 words longer. Revisit
     * if another form gives the same order. */
    case 1:
    case 3:
        break;
    }

    if (m_flags.Test(0)) {
        m_flags.Reset(0);
        m_flags.Set(1);
    }
}

void SavePoint::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrix();

    if (m_model.get() != 0) {
        m_model->DrawDebug();
    }
}

void SavePoint::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_priority, sizeof(m_priority));
    m_state = 0;
    owner->SetFlags(SetAdapter::FLAG_SAVED);
}

void SavePoint::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = lbl_805E0720;

    if (m_model.get() != 0) {
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);
    }

    if (m_secondModel.get() != 0) {
        m_secondModel->SetMatrix(&matrix);
    }
}

void SavePoint::OnCollision(ColliDetectArgs &args) {
    if (m_state == 1) {
        UnkSaveContext_80118F68 context;

        context.m_charInfo = m_charInfo;
        context.m_priority = &m_priority;
        fn_8015AA84(&args, fn_80118F68, &context);

        if (context.m_saved) {
            if (m_secondModel.get() == 0) {
                m_secondModel = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, 0xDC);
                m_secondModel->CreateModel(1, 0);
                UpdateModelMatrix();
            }

            m_owner->SetFlags(SetAdapter::FLAG_TYPE_SPECIFIC);
            m_state = 2;
        }
    }
}

void SavePoint::OnSelect(SavePointSelect::Args &args) {
    if (args.field_0x0 != -1) {
        Vector3 position = StageStatus::Instance()->m_savePoints.GetPosition(args.field_0x0, 0);
        boost::weak_ptr<CharInfo> player =
            fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588);

        if (boost::shared_ptr<CharInfo> info = player.lock()) {
            boost::shared_ptr<Player::Player> target =
                boost::dynamic_pointer_cast<Player::Player>(info);

            WarpHole::ManagerTask::Create(position, target);
        }
    }

    m_state = 2;
    m_model->DisableCollisionCallbacks(10.0f);
}

void SavePoint::OnCancel(SavePointSelect::Args &args) {
    m_state = 2;

    if (UnkManager_80074470::Instance()->field_0x8 != StageAction::Goal) {
        g_gameState.currentStage.SetStopped(false);
    }

    TPauseManager::Instance()->Enable();
}

void SavePoint::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case 0xD:
        if (m_state == 2) {
            m_flags.Set(0);
        }
        break;
    }
}

bool SavePoint::CanSave() {
    if (g_gameState.isPaused) {
        return false;
    }

    if (!fn_8020261C(
            Singleton<UnkManager_80117578, CreateStatic<UnkManager_80117578> >::Instance())) {
        return false;
    }

    if (UnkManager_80074470::Instance()->field_0x8 == StageAction::Goal) {
        return false;
    }

    if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->IsHidden()) {
        return true;
    }

    return false;
}

} // namespace SavePoint

extern "C" void fn_80117468(void) {
    RequestResourceByIndex(0xDC, REQUEST_BIN);
    SavePointSelect::Initialize();
}

extern "C" void fn_80117448(void) {
    SavePointSelect::Finalize();
}

void SavePoint::SavePoint::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(11);

    new SavePoint(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {1, "priority", 1, 1, 0x1F, 0.0f, 0.0f, 0.0f, fn_800CBC20, 0},
    {0},
};

GadgetTypeInfo lbl_80526EA0 = {
    "SAVEPOINT", fn_80117468, fn_80117448, SavePoint::SavePoint::Create, 0, 0x200, 5, 1,
    0,           10,          s_paramInfo,
};
