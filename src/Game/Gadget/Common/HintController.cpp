/* HintController::HintController (class name from RTTI): the HINT CONTROLLER gadget, which
 * requests the messages of the stage's hint file in turn (behaviour in the header). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Gadget/Common/HintController.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/System/AllocateMemory.h"
#include "Game/System/FileManager.h"
#include "Game/GameState/GameState.h"
#include "Game/Mission/MissionManager.h"
#include "Game/System/RelocatableFile.h"
#include "Game/Common/MessageManager.h"
#include "Game/Common/TaskManager.h"
#include <cstdio>

/* The loaded hint file, the object that converts it and its entries (names inferred). */
static void *s_data;
static RelocatableFile *s_file;
static const HintEntry *s_entries;

namespace HintController {

HintController::HintController(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_NONE, CharInfo::CATEGORY_GADGET, s_name);
    ReadOwner(owner);
}

HintController::~HintController() {}

void HintController::UpdateBody(float dt) {
    switch (m_state) {
    case STATE_NEXT:
        if (s_entries[m_index].messageId != -1) {
            m_entry = &s_entries[m_index];
            m_timer = m_entry->delay;
            m_index++;
            m_state = STATE_WAIT;
        } else {
            m_state = STATE_FINISH;
        }
        break;

    case STATE_WAIT:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            if (m_entry->branch >= 0) {
                MessageManager::Instance()->EntryMessage(m_entry->messageId, m_entry->branch, 0, 0);
            } else {
                switch (MissionManager::Instance()->GetSelected()) {
                case Mission::Type::Normal:
                    MessageManager::Instance()->EntryMessage(m_entry->messageId, 1, 0, 0);
                    break;

                case Mission::Type::Hero:
                    MessageManager::Instance()->EntryMessage(m_entry->messageId, 2, 0, 0);
                    break;

                case Mission::Type::Dark:
                    MessageManager::Instance()->EntryMessage(m_entry->messageId, 0, 0, 0);
                    break;
                }
            }

            m_state = STATE_NEXT;
        }
        break;

    case STATE_FINISH:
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
    m_state = STATE_NEXT;
    m_timer = 0.0f;
    m_entry = 0;
    m_index = 0;
}

} // namespace HintController

/* The descriptor's first hook: loads stg<stage>/stg<stage>_hint.bin (the stage number is
 * g_gameState.currentStage.stageNumber) and, when the file is found, makes a RelocatableFile of it
 * and keeps its data as the entries. Its signature is inferred from the descriptor's hook type
 * (GadgetTypeInfo::initialize). */
void HintController::HintController::Initialize() {
    /* A function-local static: the original has s_format$132 and its guard init$133 in .sbss. */
    static const char *s_format = "stg%04d/stg%04d_hint.bin";
    char path[64];
    u32 size;

    sprintf(path, s_format, g_gameState.currentStage.stageNumber,
            g_gameState.currentStage.stageNumber);
    s_data = 0;
    s_file = 0;
    s_entries = 0;

    s_data = FileManager::Instance()->Load(path, &size);
    if (s_data) {
        s_file = new RelocatableFile(s_data);
        s_entries = static_cast<const HintEntry *>(s_file->m_data);
    }
}

/* The descriptor's second hook: deletes the RelocatableFile and frees the file when they exist, and
 * clears the entries. Its signature is inferred from the descriptor's hook type
 * (GadgetTypeInfo::finalize). */
void HintController::HintController::Finalize() {
    if (s_file) {
        delete s_file;
        s_file = 0;
    }

    if (s_data) {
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
