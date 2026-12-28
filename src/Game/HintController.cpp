/* HintController::HintController (class name from RTTI): the HINT CONTROLLER gadget, which
 * requests the messages of the stage's hint file in turn (behaviour in the header). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/HintController.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/AllocateMemory.h"
#include "Game/FileManager.h"
#include "Game/GameState.h"
#include "Game/MissionManager.h"
#include "Game/UnkTable_8040E61C.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/TaskManager.h"
#include <cstdio>

/* The hint file's entries, the table built from it and the loaded file (names inferred). */
static void *s_data;
static UnkTable_8040E61C *s_table;
static const UnkHintEntry_802F2F5C *s_entries;

namespace HintController {

HintController::HintController(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_NONE, CharInfo::CATEGORY_GADGET, s_name);
    ReadOwner(owner);
}

HintController::~HintController() {}

void HintController::UpdateBody(float dt) {
    switch (m_state) {
    case 0:
        if (s_entries[m_index].messageId != -1) {
            m_entry = &s_entries[m_index];
            m_timer = m_entry->delay;
            m_index++;
            m_state = 1;
        } else {
            m_state = 2;
        }
        break;

    case 1:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            if (m_entry->branch >= 0) {
                UnkManager_80109D64::Instance()->EntryMessage(m_entry->messageId, m_entry->branch,
                                                              0, 0);
            } else {
                switch (MissionManager::Instance()->m_selected) {
                case Mission::Type::Normal:
                    UnkManager_80109D64::Instance()->EntryMessage(m_entry->messageId, 1, 0, 0);
                    break;

                case Mission::Type::Hero:
                    UnkManager_80109D64::Instance()->EntryMessage(m_entry->messageId, 2, 0, 0);
                    break;

                case Mission::Type::Dark:
                    UnkManager_80109D64::Instance()->EntryMessage(m_entry->messageId, 0, 0, 0);
                    break;
                }
            }

            m_state = 0;
        }
        break;

    case 2:
        Deactivate();
        Finish();
        break;
    }
}

void HintController::UpdateDebug(float dt) {}

void HintController::ResetFromOwner(SetAdapter *owner) {}

void HintController::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    m_state = 0;
    m_timer = 0.0f;
    m_entry = 0;
    m_index = 0;
}

} // namespace HintController

/* The descriptor's first hook: loads stg<stage>/stg<stage>_hint.bin (the stage number is
 * g_gameState.currentStage.stageNumber) and, when the file is found, builds the table from it and
 * keeps its first array as the entries. Its signature is inferred from the descriptor's hook type
 * (GadgetTypeInfo::initialize). */
void HintController::HintController::Initialize() {
    /* A function-local static: the original has s_format$132 and its guard init$133 in .sbss. */
    static const char *s_format = "stg%04d/stg%04d_hint.bin";
    char path[64];
    u32 size;

    sprintf(path, s_format, g_gameState.currentStage.stageNumber,
            g_gameState.currentStage.stageNumber);
    s_data = 0;
    s_table = 0;
    s_entries = 0;

    s_data = FileManager::Instance()->Load(path, &size);
    if (s_data != 0) {
        s_table = new UnkTable_8040E61C(s_data);
        s_entries = static_cast<const UnkHintEntry_802F2F5C *>(s_table->field_0x14);
    }
}

/* The descriptor's second hook: deletes the table and frees the file when they exist, and clears
 * the entries. Its signature is inferred from the descriptor's hook type
 * (GadgetTypeInfo::finalize). */
void HintController::HintController::Finalize() {
    if (s_table != 0) {
        delete s_table;
        s_table = 0;
    }

    if (s_data != 0) {
        FreeMemory(s_data);
        s_data = 0;
    }

    s_entries = 0;
}

void HintController::HintController::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new HintController(parent, owner);
}

const char *HintController::HintController::s_name = "HintController";

GadgetTypeInfo g_hintControllerGadgetTypeInfo = {
    "HINT CONTROLLER",
    HintController::HintController::Initialize,
    HintController::HintController::Finalize,
    HintController::HintController::Create,
    0,
    SetAdapter::FLAG_ALWAYS_IN_RANGE,
    0x2596,
    1,
    0,
    10,
    0,
};
