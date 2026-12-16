/* The functions that read and change a gadget owner (UnkGadgetOwner_800C9CD0) and its record,
 * the flags that fn_800C9A64 tests, and the getter of the owner manager. Original filename
 * unknown. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/AngleConversion.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/SetAdapterState.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/UnkGadgetOwner_800C9CD0.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/fn_80169BE4.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cstring>

/* Added to 100 times the record's byte at 0x23 to give the distance that fn_800C996C tests
 * (name inferred).
 * Matching workaround: UnkStartupFloat_800E2570 stands in for the original type of this variable.
 * The original sets it with a start-up function in .ctors (a constant float initialiser would be
 * emitted as initialised .sdata data instead), and the shared stand-in reproduces that function.
 * Revisit when the original wrapper type is found. */
static UnkStartupFloat_800E2570 s_rangeMargin(50.0f);
/* The flags described with fn_800C96A4 in Game/Gadget.h (placeholder name). */
static UnkBitFlags_80014E04 s_flags;

extern "C" {

void fn_800C9F14(UnkGadgetOwner_800C9CD0 *owner, Fn8040Vector3 *position) {
    position->x = owner->m_record->position.x;
    position->y = owner->m_record->position.y;
    position->z = owner->m_record->position.z;
}

void fn_800C9ED4(UnkGadgetOwner_800C9CD0 *owner, UnkRotation3 *rotation) {
    rotation->x = DegreesToRadians(owner->m_record->rotation.x);
    rotation->y = DegreesToRadians(owner->m_record->rotation.y);
    rotation->z = DegreesToRadians(owner->m_record->rotation.z);
}

void fn_800C9EC4(UnkGadgetOwner_800C9CD0 *owner, u32 *flags) {
    *flags = owner->m_record->flags;
}

void fn_800C9EB0(UnkGadgetOwner_800C9CD0 *owner, u32 bits) {
    owner->m_record->flags |= bits;
}

void fn_800C9E9C(UnkGadgetOwner_800C9CD0 *owner, u32 bits) {
    owner->m_record->flags &= ~bits;
}

bool fn_800C9E80(UnkGadgetOwner_800C9CD0 *owner, u32 bits) {
    return (owner->m_record->flags & bits) == bits;
}

void fn_800C9E70(UnkGadgetOwner_800C9CD0 *owner, u32 *flags) {
    *flags = owner->m_record->field_0x1C;
}

void fn_800C9E60(UnkGadgetOwner_800C9CD0 *owner, u8 *value) {
    *value = owner->m_record->field_0x22;
}

void fn_800C9E50(UnkGadgetOwner_800C9CD0 *owner, s32 *value) {
    *value = owner->m_record->field_0x22;
}

void fn_800C9E18(UnkGadgetOwner_800C9CD0 *owner, float *value) {
    *value = 100.0f * owner->m_record->field_0x23;
}

void fn_800C9DBC(UnkGadgetOwner_800C9CD0 *owner, void *params, int size) {
    if (size == owner->m_record->parameterSize) {
        owner->m_record->flags &= ~0x20000000;
        memcpy(params, owner->m_record->parameters, size);
    } else {
        owner->m_record->flags |= 0x20000000;
    }
}

void fn_800C9D68(UnkGadgetOwner_800C9CD0 *owner, const void *params, int size) {
    if (size == owner->m_record->parameterSize) {
        owner->m_record->flags &= ~0x20000000;
        memcpy(owner->m_record->parameters, params, size);
    } else {
        owner->m_record->flags |= 0x20000000;
    }
}

void *fn_800C9D30(UnkGadgetOwner_800C9CD0 *owner) {
    if (lbl_8052B080[owner->field_0x10]->params != 0 && owner->m_record->parameters != 0) {
        return owner->m_record->parameters;
    }
    return 0;
}

u16 fn_800C9D24(UnkGadgetOwner_800C9CD0 *owner) {
    return owner->m_record->kind;
}

bool fn_800C9D14(UnkGadgetOwner_800C9CD0 *owner) {
    return (owner->m_record->flags & 0x100) != 0;
}

bool fn_800C9D0C(UnkGadgetOwner_800C9CD0 *owner) {
    return false;
}

void fn_800C9CF8(UnkGadgetOwner_800C9CD0 *owner) {
    owner->m_record->flags &= ~0x100;
}

void fn_800C9CD0(UnkGadgetOwner_800C9CD0 *owner, Task *task) {
    owner->m_record->flags |= 2;
    owner->m_record->flags &= ~4;
    owner->m_task = task;
}

void fn_800C9BE8(UnkGadgetOwner_800C9CD0 *owner) {
    owner->m_record->flags &= ~2;
    owner->m_record->flags &= ~4;
    if (owner->m_record->flags & 0x40000000) {
        if (owner->m_adapterState != 0) {
            delete owner->m_adapterState;
            owner->m_adapterState = 0;
        }
        if (owner->m_record->parameters != 0) {
            if (owner->m_record->field_0x1C & 0x200000) {
                fn_80049B34(owner->m_record->parameters);
                owner->m_record->field_0x1C &= ~0x200000;
            }
            owner->m_record->parameterSize = 0;
            owner->m_record->parameters = 0;
        }
        owner->m_record->flags &= ~0x40000000;
    }
    owner->m_task = 0;
    owner->m_charInfo.reset();
}

UnkOwnerManager_800C9B84 *fn_800C9B84() {
    if (UnkOwnerManager_800C9B84::s_instance == 0) {
        static UnkOwnerManager_800C9B84 manager;
        UnkOwnerManager_800C9B84::s_instance = &manager;
    }
    return UnkOwnerManager_800C9B84::s_instance;
}

} // extern "C"

/* Defined after fn_800C9B84: the original's .sbss has this pointer after that function's local
 * static and its guard (a definition ahead of the function puts it before them). */
UnkOwnerManager_800C9B84 *UnkOwnerManager_800C9B84::s_instance;

extern "C" {

void fn_800C9B34(UnkGadgetOwner_800C9CD0 *owner) {
    owner->m_record->flags &= ~1;
    fn_800C9BE8(owner);
    fn_800CB534(fn_800C9B84(), owner->m_record->field_0x22, owner);
}

void fn_800C9B04(UnkGadgetOwner_800C9CD0 *owner) {
    owner->m_record->flags |= 8;
    fn_800C9B34(owner);
}

void fn_800C9AD4(UnkGadgetOwner_800C9CD0 *owner) {
    owner->m_record->flags |= 0x10000;
    fn_800C9B34(owner);
}

bool fn_800C9A64(UnkGadgetOwner_800C9CD0 *owner) {
    if (s_flags.Test(0) && !(owner->m_record->flags & 0x8000)) {
        return true;
    }
    if (owner->m_record->flags & 4) {
        return true;
    }
    return false;
}

void fn_800C99EC(UnkGadgetOwner_800C9CD0 *owner) {
    owner->m_record = 0;
    owner->m_prev = 0;
    owner->m_next = 0;
    owner->m_task = 0;
    owner->field_0x10 = -1;
    owner->m_charInfo.reset();
    if (owner->m_adapterState != 0) {
        delete owner->m_adapterState;
        owner->m_adapterState = 0;
    }
}

bool fn_800C996C(UnkGadgetOwner_800C9CD0 *owner) {
    if (owner->m_record->flags & 0x800) {
        return false;
    }
    Fn8040Vector3 position(owner->m_record->position.x, owner->m_record->position.y,
                           owner->m_record->position.z);
    float range = 100.0f * owner->m_record->field_0x23 + s_rangeMargin.value;
    range *= range;
    return fn_80169BE4(&position, range);
}

float fn_800C9938(UnkGadgetOwner_800C9CD0 *owner) {
    return 100.0f * owner->m_record->field_0x23 + 100.0f;
}

void fn_800C9930(UnkGadgetOwner_800C9CD0 *owner, SetAdapterState *state) {
    owner->m_adapterState = state;
}

void fn_800C9894(UnkGadgetOwner_800C9CD0 *owner) {
    if (owner->m_adapterState != 0) {
        delete owner->m_adapterState;
        owner->m_adapterState = 0;
    }
}

bool fn_800C9870(UnkGadgetOwner_800C9CD0 *owner) {
    if (owner->m_record->flags & 0x10000) {
        return false;
    }
    return (owner->m_record->flags & 1) == 0;
}

void fn_800C985C(UnkGadgetOwner_800C9CD0 *owner) {
    owner->m_record->flags |= 8;
}

void fn_800C97F8(UnkGadgetOwner_800C9CD0 *owner, boost::shared_ptr<CharInfo> charInfo) {
    owner->m_charInfo = charInfo;
}

void fn_800C973C(UnkGadgetOwner_800C9CD0 *owner, CharCommand *command) {
    if (command != 0) {
        if (boost::shared_ptr<CharInfo> charInfo = owner->m_charInfo.lock()) {
            charInfo->fn_801DC980(command);
            return;
        }
        delete command;
    }
}

void fn_800C9718() {
    s_flags.Clear();
}

void fn_800C96F4() {
    s_flags.Clear();
}

void fn_800C96CC() {
    s_flags.Set(0);
}

void fn_800C96A4() {
    s_flags.Reset(0);
}

void fn_800C9690(UnkGadgetOwner_800C9CD0 *owner) {
    owner->m_record->flags |= 0x20000000;
}
}
