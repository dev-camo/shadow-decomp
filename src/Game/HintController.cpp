/* HintController::HintController (class name from RTTI): the HINT CONTROLLER gadget, which
 * requests the messages of the stage's hint file in turn (behaviour in the header). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/HintController.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkTable_8040E61C.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include <cstdio>

/* The hint file's entries, the table built from it and the loaded file (names inferred). */
static void *s_data;
static UnkTable_8040E61C *s_table;
static const UnkHintEntry_802F2F5C *s_entries;

namespace HintController {

HintController::HintController(Task *parent, UnkGadgetOwner_800C9CD0 *owner)
    : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = fn_8015CB88(0, 4, s_name);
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
                fn_801FAF00(UnkManager_80109D64::Instance(), m_entry->messageId, m_entry->branch, 0,
                            0);
            } else {
                switch (UnkManager_8006D6A8::Instance()->m_selected) {
                case MISSION_NORMAL:
                    fn_801FAF00(UnkManager_80109D64::Instance(), m_entry->messageId, 1, 0, 0);
                    break;

                case MISSION_HERO:
                    fn_801FAF00(UnkManager_80109D64::Instance(), m_entry->messageId, 2, 0, 0);
                    break;

                case MISSION_DARK:
                    fn_801FAF00(UnkManager_80109D64::Instance(), m_entry->messageId, 0, 0, 0);
                    break;
                }
            }

            m_state = 0;
        }
        break;

    case 2:
        fn_8015A794(this);
        Finish();
        break;
    }
}

void HintController::fn_800CBC1C(float dt) {}

void HintController::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {}

void HintController::ReadOwner(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9F14(owner, &m_charInfo->m_position);
    fn_800C9ED4(owner, &m_charInfo->m_rotation);
    m_state = 0;
    m_timer = 0.0f;
    m_entry = 0;
    m_index = 0;
}

} // namespace HintController

/* The descriptor's first hook: loads stg<stage>/stg<stage>_hint.bin (the stage number is the word
 * at 0xA8 of lbl_8057D6A0) and, when the file is found, builds the table from it and keeps its
 * first array as the entries. Its signature is inferred from the descriptor's hook type
 * (GadgetTypeInfo::hookA). */
extern "C" void fn_802F2E44(void) {
    /* A function-local static: the original has s_format$132 and its guard init$133 in .sbss. */
    static const char *s_format = "stg%04d/stg%04d_hint.bin";
    char path[64];
    u32 size;

    sprintf(path, s_format, lbl_8057D6A0.field_0xA8.field_0x0, lbl_8057D6A0.field_0xA8.field_0x0);
    s_data = 0;
    s_table = 0;
    s_entries = 0;

    s_data = UnkFileManager_800371D8::Instance()->Load(path, &size);
    if (s_data != 0) {
        s_table = new UnkTable_8040E61C(s_data);
        s_entries = static_cast<const UnkHintEntry_802F2F5C *>(s_table->field_0x14);
    }
}

/* The descriptor's second hook: deletes the table and frees the file when they exist, and clears
 * the entries. Its signature is inferred from the descriptor's hook type
 * (GadgetTypeInfo::hookB). */
extern "C" void fn_802F2DEC(void) {
    if (s_table != 0) {
        delete s_table;
        s_table = 0;
    }

    if (s_data != 0) {
        fn_80049B34(s_data);
        s_data = 0;
    }

    s_entries = 0;
}

void HintController::HintController::Create(UnkGadgetOwner_800C9CD0 *owner) {
    Task *parent = UnkTaskManager_8001C4F8::Instance()->GetLayer(11);

    new HintController(parent, owner);
}

const char *HintController::HintController::s_name = "HintController";

GadgetTypeInfo lbl_80559FC0 = {
    "HINT CONTROLLER",
    fn_802F2E44,
    fn_802F2DEC,
    HintController::HintController::Create,
    0,
    0x800,
    0x2596,
    1,
    0,
    10,
    0,
};
