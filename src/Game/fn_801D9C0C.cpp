/* Game/fn_801D9C0C.cpp (placeholder file name): the members of CharCommand that are not inline,
 * the command manager (UnkCharCommandManager_8009978C) with its task CharCommandManagerTask, and
 * CharCommandUnit's constructor and destructor. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first); each template function follows the
 * first function that uses it. */
#include "Game/CharCommand.h"
#include "Game/CharCommandManagerTask.h"
#include "Game/CharCommandUnit.h"
#include "Game/Gadget.h"
#include "Game/Singleton.h"
#include "Game/UnkCharCommandManager_8009978C.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGadgetOwner_800C9CD0.h"
#include "Game/UnkString_8004F888.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

typedef Singleton<UnkCharCommandManager_8009978C, CreateStatic<UnkCharCommandManager_8009978C> >
    ManagerSingleton;

CharCommandUnit::CharCommandUnit() {}

CharCommandUnit::~CharCommandUnit() {}

UnkCharCommandManager_8009978C::UnkCharCommandManager_8009978C() {
    for (int set = 0; set < 2; set++) {
        for (int index = 0; index < 7; index++) {
            field_0xC[set][index].reserve(0x40);
        }
    }
}

UnkCharCommandManager_8009978C::~UnkCharCommandManager_8009978C() {}

/* Goes through the seven queues of the current set in order, with field_0x8 set to the index. A
 * null entry is skipped. A command with bit 0 of its m_flags set is only deleted. Otherwise, with
 * bit 2 set, the command is passed to the handler of its unit when the unit still exists; with
 * bit 2 clear, the owners with the command's field_0x6 as their id are walked and nothing is done
 * with them. Each command is then deleted, and the queue is emptied. Finally field_0x8 is set to
 * 7, the other set becomes the current one and field_0x0 is cleared. */
void UnkCharCommandManager_8009978C::fn_801DA204(float) {
    field_0x0 = 1;
    for (int index = 0; index < 7; index++) {
        field_0x8 = index;
        for (std::vector<CharCommand *>::iterator it = field_0xC[field_0x4][index].begin();
             it != field_0xC[field_0x4][index].end();) {
            CharCommand *command = *it;
            ++it;
            if (command != 0) {
                if (!(command->m_flags & 1)) {
                    if (command->m_flags & 4) {
                        if (boost::shared_ptr<CharCommandUnit> unit = command->m_unit.lock()) {
                            fn_8019FEF8(unit->m_handler.field_0x0, command);
                        }
                    } else {
                        /* Original behaviour: the loop has no effect in this build. */
                        for (UnkGadgetOwner_800C9CD0 *owner =
                                 fn_800CB560(fn_800C9B84(), command->field_0x6);
                             owner != 0; owner = owner->m_next) {
                        }
                    }
                }
                delete command;
            }
        }
        /* Original behaviour: the size is read and not used. */
        field_0xC[field_0x4][index].size();
        field_0xC[field_0x4][index].clear();
    }
    field_0x8 = 7;
    field_0x4 = field_0x4 == 0 ? 1 : 0;
    field_0x0 = 0;
}

void UnkCharCommandManager_8009978C::fn_801DA0DC(int index) {
    for (std::vector<CharCommand *>::iterator it = field_0xC[field_0x4][index].begin();
         it != field_0xC[field_0x4][index].end(); ++it) {
        delete *it;
    }
    field_0xC[field_0x4][index].clear();
}

/* When bit 0 of field_0xB4 is clear (no CharCommandManagerTask has set it, or the task's destructor
 * or fn_801D9E4C has cleared it), deletes command and returns false; the delete expression skips a
 * null command. Otherwise command must be live and not null: the address of its weak pointer m_unit
 * is formed without a null check (USA (GUPE8P) 0x801D9FA4) and unit is assigned to it. setBits are
 * then set in its m_flags and only keepBits kept, the command is appended to the queue of its
 * field_0x8, the manager owns it from then on, and true is returned. That index is not checked:
 * valid indices are 0 to 6. While fn_801DA204 runs (field_0x0 set) the command goes to the other
 * set. */
bool UnkCharCommandManager_8009978C::fn_801D9F3C(CharCommand *command,
                                                 boost::shared_ptr<CharCommandUnit> unit,
                                                 u8 setBits, u8 keepBits) {
    if (!field_0xB4.Test(0)) {
        delete command;
        return false;
    }
    CharCommand &queued = *command;
    queued.m_unit = unit;
    queued.m_flags |= setBits;
    queued.m_flags &= keepBits;
    if (field_0x0) {
        if (field_0x4 == 0) {
            field_0xC[1][command->field_0x8].push_back(command);
        } else {
            field_0xC[0][command->field_0x8].push_back(command);
        }
    } else {
        field_0xC[field_0x4][command->field_0x8].push_back(command);
    }
    return true;
}

void UnkCharCommandManager_8009978C::fn_801D9F00(int index) {
    if (field_0x8 == 7) {
        fn_801DA0DC(index);
    } else if (index > field_0x8) {
        fn_801DA0DC(index);
    }
}

void UnkCharCommandManager_8009978C::fn_801D9E4C() {
    field_0x8 = 7;
    for (int set = 0; set < 2; set++) {
        for (int index = 0; index < 7; index++) {
            field_0xC[set][index].clear();
        }
    }
    field_0x0 = 0;
    field_0x4 = 0;
    field_0xB4.Reset(0);
}

void UnkCharCommandManager_8009978C::fn_801D9E00() {
    for (int index = 0; index < 7; index++) {
        fn_801DA0DC(index);
    }
    fn_801D9E4C();
}

const char *CharCommandManagerTask::s_name = "CharCommandManagerTask";

CharCommandManagerTask::CharCommandManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
    m_flags |= 0x100;
    ManagerSingleton::Instance()->field_0xB4.Set(0);
}

CharCommandManagerTask::~CharCommandManagerTask() {
    ManagerSingleton::Instance()->field_0xB4.Reset(0);
}

void CharCommandManagerTask::Update(float dt) {
    ManagerSingleton::Instance()->fn_801DA204(dt);
}

void CharCommand::fn_801D9CFC(boost::weak_ptr<CharInfo>) {}

UnkString_8004F888 CharCommand::fn_801D9CB0() const {
    return UnkString_8004F888(fn_801D9CA8());
}

const char *CharCommand::fn_801D9CA8() const {
    return "Unknown";
}

void *CharCommand::operator new(size_t size) {
    return fn_80049B90(size, 2);
}

void CharCommand::operator delete(void *command, size_t) {
    fn_80049B34(command);
}

extern "C" void fn_801D9C0C(boost::shared_ptr<CharCommandUnit> unit, CharCommand *command) {
    ManagerSingleton::Instance()->fn_801D9F3C(command, unit, 4, 0xFE);
}
