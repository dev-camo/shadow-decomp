/* UnkManager_80170D8C, the loader and player of an event's script (placeholder name; the original
 * class and file are unknown): USA (GUPE8P) 0x80173C70-0x80174234. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). Function names are
 * placeholders unless stated.
 *
 * Why it is a file of its own: the North American Xbox release repeats the constant 0.0001f once
 * per source file, in front of the data that the file's code uses, and one copy (0x46E040) stands
 * between the event manager's data and the two texts that this file uses there. On the GameCube the
 * linker keeps the whole .rodata of the file before it, whose Update addresses its strings from the
 * start of the section, and that section has no type name of boost::detail::sp_counted_base
 * (0x804C3C90-0x804C3DB0). The compiler writes the name into every file that uses
 * UnkManager_80109D64::Instance, as fn_80173C70 does, because the accessor's static object has a
 * weak_ptr to destroy. */
#include "Game/UnkManager_80170D8C.h"
#include "Game/TFogSet.h"
#include "Game/TPjsEventActionFade.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/UnkSingleton_8000DCC0.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_80043C58.h"
#include <cstdio>

UnkManager_80170D8C::UnkManager_80170D8C() {
    field_0x8 = 0;
}

UnkManager_80170D8C::~UnkManager_80170D8C() {
    fn_8017409C();
}

bool UnkManager_80170D8C::fn_8017411C() {
    sprintf(field_0x10, "event/event%04d.scr", TPjsEventActionData::s_eventId);
    UnkFileRequest_80045044 request;
    request.path = field_0x10;
    request.data = 0;
    request.field_0x8 = 0;
    request.userData = this;
    request.callback = fn_80173FA8;
    UnkFogData_8016A4C8::Instance()->field_0x8 = true;
    field_0xC = UnkSingleton_8000DCC0::Instance()->field_0x0->farPlane;
    UnkSingleton_8000DCC0::Instance()->SetFarPlane(30000.0f);
    if (UnkFileManager_800371D8::Instance()->LoadAsync(&request, 1)) {
        m_state = STATE_LOADING;
        return true;
    }
    m_state = STATE_NONE;
    return false;
}

bool UnkManager_80170D8C::fn_8017409C() {
    m_state = STATE_NONE;
    UnkFogData_8016A4C8::Instance()->field_0x8 = false;
    UnkSingleton_8000DCC0::Instance()->SetFarPlane(field_0xC);
    if (field_0x8 != 0) {
        fn_80049B34(field_0x8);
        field_0x8 = 0;
        return true;
    }
    return false;
}

extern "C" void fn_80173FA8(UnkFileRequest_80045044 *request) {
    UnkManager_80170D8C *loader = static_cast<UnkManager_80170D8C *>(request->userData);
    loader->m_state = UnkManager_80170D8C::STATE_LOADED;
    loader->field_0x8 = static_cast<UnkPoints_80170D8C *>(request->data);
    fn_80173ED0(loader->field_0x8);
}

extern "C" void fn_80173ED0(UnkPoints_80170D8C *script) {
    if (script == 0) {
        return;
    }
    fn_80043D0C(&script->field_0x0, 4);
    fn_80043D0C(&script->field_0x4, 4);
    fn_80043D0C(script->field_0x8, sizeof(script->field_0x8));
    int i;
    UnkScriptEntry_80173ED0 *entry = script->field_0x188;
    for (i = 0; i < script->field_0x4; i++) {
        fn_80043D0C(&entry->field_0x0, 4);
        fn_80043D0C(&entry->field_0x4, 4);
        fn_80043D0C(&entry->field_0x8, 4);
        fn_80043D0C(&entry->field_0xC, 4);
        fn_80043D0C(&entry->field_0x10, 4);
        fn_80043D0C(&entry->field_0x34, 4);
        fn_80043D0C(&entry->field_0x38, 4);
        fn_80043D0C(&entry->field_0x3C, 4);
        fn_80043D0C(&entry->field_0x40, 4);
        //! @bug The far plane at 0x44 is not swapped: the 15000 of event 8004 is read as a negative
        //! number and ignored, and the 50000 of event 8001 as 1354956800.
        entry++;
    }
}

bool UnkManager_80170D8C::fn_80173CD4(int sceneNumber, float current, float previous) const {
    if (m_state != STATE_LOADED) {
        return false;
    }
    UnkScriptEntry_80173ED0 *entries = field_0x8->field_0x188;
    for (int i = 0; i < field_0x8->field_0x4; i++) {
        if (entries[i].field_0x4 > previous && entries[i].field_0x4 <= current) {
            if (entries[i].field_0x8 >= 0) {
                fn_80173C70(entries[i].field_0x8);
            }
            if (entries[i].field_0xC >= 0) {
                fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), entries[i].field_0xC, -1,
                            -1);
            }
            if (entries[i].field_0x10 >= 0) {
                fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), entries[i].field_0x10, 0,
                            0);
            }
            if (entries[i].field_0x14[0] != 0) {
                fn_801D5138(UnkSoundManagerSingleton_80053164::Instance(), entries[i].field_0x14);
            }
            if (entries[i].field_0x34 > 0) {
                if (UnkObject_801723E0::Instance()->GetManager() != 0) {
                    TPjsEventActionScene *scene =
                        UnkObject_801723E0::Instance()->GetManager()->GetScene();
                    if (scene != 0) {
                        scene->fn_80170C58(entries[i].field_0x34, entries[i].field_0x38 != 0,
                                           entries[i].field_0x3C);
                    }
                }
            }
            if (entries[i].field_0x40 > 0) {
                fn_80328DDC(entries[i].field_0x40);
            }
            if (entries[i].field_0x44 > 1) {
                UnkSingleton_8000DCC0::Instance()->SetFarPlane(entries[i].field_0x44);
            }
            return true;
        }
    }
    return true;
}

bool UnkManager_80170D8C::fn_80173C70(int id) const {
    if (UnkManager_80109D64::Instance()->field_0x24 != 0) {
        UnkManager_80109D64::Instance()->fn_801FAAA4();
        UnkManager_80109D64::Instance()->EntryMessage(id, 0, 1, 0);
        UnkManager_80109D64::Instance()->fn_801FAAB4();
    }
    return false;
}
