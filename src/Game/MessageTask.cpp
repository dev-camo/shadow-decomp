/* MessageTask (class name from RTTI) and the message functions of UnkManager_80109D64, whose
 * constructor and queue code share this file's range. File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/MessageTask.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/Render.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/TMessageDisp.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_8040_random.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* The rows MessageTask::Update chooses from: arg5 and arg6 of fn_80049BC0, then the value for
 * TMessageDisp::field_0x64 when the language is not Japanese and when it is (meanings unknown).
 * They are three objects: Update reaches them from one pooled base register at offsets 0x0, 0x10
 * and 0x20, which a single 3x4 array does not give. */
static float lbl_80542690[4] = {0.56f, 0.18f, 0.038f, 0.04f};
static float lbl_805426A0[4] = {0.55f, 0.22f, 0.038f, 0.04f};
static float lbl_805426B0[4] = {0.61f, 0.18f, 0.04f, 0.04f};

MessageTask::MessageTask(Task *parent)
    : Task(parent), field_0x28(0.0f), field_0x2C(0), field_0x30(0) {
    m_name = "MessageTask";
    UnkManager_80109D64::Instance()->fn_801FABE4();
    UnkManager_80109D64 *manager = UnkManager_80109D64::Instance();
    manager->field_0x2C = 1;
    SetUpdateWhilePaused();
}

MessageTask::~MessageTask() {
    UnkManager_80109D64::Instance()->fn_801FABE4();
}

/* Returns at once while fn_802039E8 is true for lbl_8057D6A0.field_0xA8. Otherwise it takes
 * lbl_805426B0 while the manager's field_0x2D is set, else lbl_805426A0 while
 * lbl_8057D6A0.field_0xA8.field_0x9 is set, else lbl_80542690, copies the row's first two floats to
 * field_0x34 and field_0x38 and its fourth (language word 0) or third float to field_0x3C, and
 * stops there when the manager's weak pointer gives no message data.
 *
 * When the queue is empty and no record is shown (field_0x14 negative), it sets the manager's
 * field_0x28 to -1 and returns. Otherwise it looks up the first queued record with fn_80049E1C.
 * The record replaces the shown one when the lookup found an entry and no record is shown, this
 * task has no entry, the new entry's field_0x8 is greater than the shown entry's, or the first
 * words differ and the field_0x8 values are equal: the manager takes the record's three words,
 * field_0x2C records whether the first word changed and the elapsed time restarts at 0. The record
 * leaves the queue when it replaced the shown one, when the lookup found no entry, or when its
 * field_0x8 is less than the shown entry's; a record with the shown first word and an equal
 * field_0x8 stays queued. When no record is shown after that, the manager's field_0x28 becomes -1
 * and it returns.
 *
 * Otherwise it stores field_0x3C in the message data's field_0x64 and passes the shown record to
 * fn_80049BC0 while the manager's field_0x2C is set (which stores the entry's id in id when it
 * returns an entry), or looks it up with fn_80049E1C and reads the entry's field_0x10 as id without
 * checking the entry for null: with the manager's field_0x2C clear and a record shown, that record
 * must resolve to an entry. Without an entry the shown record ends (field_0x14 = -1). With one,
 * the manager's field_0x28 takes the entry's field_0x8, dt is added to the elapsed time and the
 * record ends once the elapsed time reaches the entry's field_0xC (180 when 0) divided by 60. When
 * the record replaced the shown one in this update and id is not negative, the manager's previous
 * id (field_0x20) goes to fn_801D517C and id becomes field_0x20 and goes to fn_801D51A0. */
void MessageTask::Update(float dt) {
    float *row;

    if (fn_802039E8(&lbl_8057D6A0.field_0xA8)) {
        return;
    }

    if (UnkManager_80109D64::Instance()->field_0x2D) {
        row = lbl_805426B0;
    } else if (lbl_8057D6A0.field_0xA8.field_0x9) {
        row = lbl_805426A0;
    } else {
        row = lbl_80542690;
    }

    field_0x34 = row[0];
    field_0x38 = row[1];

    if (lbl_8057D6A0.field_0x58.language == LANGUAGE_JAPANESE) {
        field_0x3C = row[3];
    } else {
        field_0x3C = row[2];
    }

    UnkManager_80109D64 *manager = UnkManager_80109D64::Instance();
    boost::shared_ptr<TMessageDisp> data = manager->field_0xC.lock();

    if (data.get() != 0) {
        bool started = false;
        s32 id;

        if (manager->field_0x0.empty() && manager->field_0x14 < 0) {
            UnkManager_80109D64::Instance()->field_0x28 = -1;
            return;
        }

        std::vector<UnkMessageRequest_801FAF00>::iterator request = manager->field_0x0.begin();

        if (request != manager->field_0x0.end()) {
            UnkMessageEntry_80049BC0 *entry =
                fn_80049E1C(data.get(), request->id, request->branch, request->index);

            if (entry != 0) {
                if (manager->field_0x14 == -1 || field_0x30 == 0 ||
                    entry->field_0x8 > field_0x30->field_0x8 ||
                    (manager->field_0x14 != request->id &&
                     entry->field_0x8 == field_0x30->field_0x8)) {
                    if (manager->field_0x14 != request->id) {
                        field_0x2C = 1;
                    } else {
                        field_0x2C = 0;
                    }

                    manager->field_0x14 = request->id;
                    started = true;
                    manager->field_0x18 = request->branch;
                    manager->field_0x1C = request->index;
                    field_0x28 = 0.0f;
                    manager->field_0x0.erase(request);
                } else if (entry->field_0x8 < field_0x30->field_0x8) {
                    manager->field_0x0.erase(request);
                }
            } else {
                manager->field_0x0.erase(request);
            }
        }

        if (manager->field_0x14 < 0) {
            UnkManager_80109D64::Instance()->field_0x28 = -1;
            return;
        }

        data->field_0x64 = field_0x3C;

        if (manager->field_0x2C) {
            field_0x30 = fn_80049BC0(data.get(), manager->field_0x14, manager->field_0x18,
                                     manager->field_0x1C, &id, field_0x34, field_0x38, field_0x2C);
        } else {
            field_0x30 = fn_80049E1C(data.get(), manager->field_0x14, manager->field_0x18,
                                     manager->field_0x1C);
            id = field_0x30->field_0x10;
        }

        if (field_0x30 != 0) {
            s32 duration = field_0x30->field_0xC;

            if (duration == 0) {
                duration = 180;
            }

            UnkManager_80109D64::Instance()->field_0x28 = field_0x30->field_0x8;
            field_0x28 += dt;

            if (field_0x28 >= duration / 60.0f) {
                manager->field_0x14 = -1;
            }

            if (started && id >= 0) {
                fn_801D517C(UnkSoundManagerSingleton_80053164::Instance(), manager->field_0x20);
                manager->field_0x20 = id;
                fn_801D51A0(UnkSoundManagerSingleton_80053164::Instance(), id, -1, -1);
            }
        } else {
            manager->field_0x14 = -1;
        }
    }
}

/* Constructs the vector and the weak pointer and reserves room for 64 records. */
UnkManager_80109D64::UnkManager_80109D64() {
    field_0x0.reserve(64);
}

void UnkManager_80109D64::fn_801FB0BC(const boost::weak_ptr<TMessageDisp> &data) {
    fn_801FAFFC();
    field_0xC = data;
    field_0x30 = new MessageTask(UnkLayerManager_80046178::Instance()->GetLevel(21));
    field_0x14 = -1;
    field_0x20 = -1;
    field_0x24 = 0;
    field_0x2D = 0;
    field_0x28 = -1;
}

void UnkManager_80109D64::fn_801FAFFC() {
    if (field_0x30 != 0) {
        field_0x30->Finish();
        field_0x30 = 0;
    }

    field_0xC.reset();
}

int UnkManager_80109D64::EntryMessage(int id, int branch, int arg3, int index) {
    if (field_0x24 != 0) {
        return -1;
    }

    boost::shared_ptr<TMessageDisp> data = field_0xC.lock();

    if (data.get() != 0) {
        UnkMessageEntry_80049BC0 *entry = fn_80049E1C(data.get(), id, branch, 0);

        if (entry == 0 || entry->field_0x8 < field_0x28) {
            return -1;
        }
    }

    fn_801FABE4();

    for (; index < 36; index++) {
        UnkMessageRequest_801FAF00 request;

        request.id = id;
        request.branch = branch;
        request.index = index;
        field_0x0.push_back(request);
    }

    return id * 1000 + branch * 100;
}

int UnkManager_80109D64::EntryMessageRandom(int id, int arg2) {
    if (field_0x24 != 0) {
        return -1;
    }

    boost::shared_ptr<TMessageDisp> data = field_0xC.lock();
    int index;

    if (data.get() != 0) {
        for (index = 0; index < 36; index++) {
            if (fn_80049E1C(data.get(), id, 0, index) == 0) {
                break;
            }
        }
    } else {
        return -1;
    }

    if (index == 36) {
        return -1;
    }

    if (data.get() != 0) {
        UnkMessageEntry_80049BC0 *entry = fn_80049E1C(data.get(), id, 0, 0);

        if (entry == 0 || entry->field_0x8 < field_0x28) {
            return -1;
        }
    }

    UnkMessageRequest_801FAF00 request;

    request.index = fn_8040EA90(index);
    request.id = id;
    request.branch = 0;

    field_0x0.push_back(request);
    return id * 1000;
}

void UnkManager_80109D64::fn_801FABE4() {
    field_0x0.clear();
    fn_801D517C(UnkSoundManagerSingleton_80053164::Instance(), field_0x20);
    field_0x14 = -1;
}

bool UnkManager_80109D64::fn_801FAAC8(int id) {
    if (id < 0) {
        return !field_0x0.empty();
    }

    if (id == field_0x14 * 1000 + field_0x18 * 100) {
        return false;
    }

    for (std::vector<UnkMessageRequest_801FAF00>::iterator request = field_0x0.begin();
         request != field_0x0.end(); request++) {
        if (id == request->id * 1000 + request->branch * 100) {
            return false;
        }
    }

    return true;
}

extern "C" {

int fn_801FAAC4(int arg0) {
    return arg0;
}
}

void UnkManager_80109D64::fn_801FAAB4() {
    field_0x24++;
}

void UnkManager_80109D64::fn_801FAAA4() {
    field_0x24--;
}
