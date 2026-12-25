/* The functions that read and change a SetAdapter and its record, and the flags that MustFinish
 * tests. File name inferred from the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/AngleConversion.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/Gadget.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/SetAdapterState.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/SetAdapter.h"
#include "Game/SetManager.h"
#include "Game/fn_80169BE4.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cstring>

/* Added to 100 times the record's range to give the distance that IsOutOfRange tests (name
 * inferred). */
static const float s_rangeMargin = MetersToUnits(5.0f);
/* The flags described with SuspendSetAdapters in Game/Gadget.h and their only bit (names
 * inferred). */
enum { FLAG_SUSPENDED };
static UnkBitFlags_80014E04 s_flags;

void SetAdapter::GetPosition(Vector3 *position) {
    position->x = m_record->position.x;
    position->y = m_record->position.y;
    position->z = m_record->position.z;
}

void SetAdapter::GetRotation(UnkRotation3 *rotation) {
    rotation->x = DegreesToRadians(m_record->rotation.x);
    rotation->y = DegreesToRadians(m_record->rotation.y);
    rotation->z = DegreesToRadians(m_record->rotation.z);
}

void SetAdapter::GetFlags(u32 *flags) {
    *flags = m_record->flags;
}

void SetAdapter::SetFlags(u32 bits) {
    m_record->flags |= bits;
}

void SetAdapter::ClearFlags(u32 bits) {
    m_record->flags &= ~bits;
}

bool SetAdapter::TestFlags(u32 bits) {
    return (m_record->flags & bits) == bits;
}

void SetAdapter::GetInitialFlags(u32 *flags) {
    *flags = m_record->initialFlags;
}

void SetAdapter::GetComId(u8 *value) {
    *value = m_record->comId;
}

void SetAdapter::GetComId(s32 *value) {
    *value = m_record->comId;
}

void SetAdapter::GetRange(float *value) {
    *value = 100.0f * m_record->range;
}

void SetAdapter::GetParams(void *params, int size) {
    if (size == m_record->parameterSize) {
        m_record->flags &= ~FLAG_ERROR;
        memcpy(params, m_record->parameters, size);
    } else {
        m_record->flags |= FLAG_ERROR;
    }
}

void SetAdapter::SetParams(const void *params, int size) {
    if (size == m_record->parameterSize) {
        m_record->flags &= ~FLAG_ERROR;
        memcpy(m_record->parameters, params, size);
    } else {
        m_record->flags |= FLAG_ERROR;
    }
}

void *SetAdapter::GetParamBlock() {
    if (lbl_8052B080[m_typeIndex]->params != 0 && m_record->parameters != 0) {
        return m_record->parameters;
    }
    return 0;
}

u16 SetAdapter::GetKind() {
    return m_record->kind;
}

bool SetAdapter::IsChanged() {
    return (m_record->flags & FLAG_CHANGED) != 0;
}

bool SetAdapter::IsEditing() {
    return false;
}

void SetAdapter::ClearChanged() {
    m_record->flags &= ~FLAG_CHANGED;
}

void SetAdapter::AttachTask(Task *task) {
    m_record->flags |= FLAG_HAS_TASK;
    m_record->flags &= ~FLAG_FINISH;
    m_task = task;
}

void SetAdapter::DetachTask() {
    m_record->flags &= ~FLAG_HAS_TASK;
    m_record->flags &= ~FLAG_FINISH;
    if (m_record->flags & FLAG_RELEASE_ON_DETACH) {
        if (m_adapterState != 0) {
            delete m_adapterState;
            m_adapterState = 0;
        }
        if (m_record->parameters != 0) {
            if (m_record->initialFlags & FLAG_OWNS_PARAMETERS) {
                fn_80049B34(m_record->parameters);
                m_record->initialFlags &= ~FLAG_OWNS_PARAMETERS;
            }
            m_record->parameterSize = 0;
            m_record->parameters = 0;
        }
        m_record->flags &= ~FLAG_RELEASE_ON_DETACH;
    }
    m_task = 0;
    m_charInfo.reset();
}

void SetAdapter::Deactivate() {
    m_record->flags &= ~FLAG_ACTIVE;
    DetachTask();
    SetManager::Instance()->RemoveAdapter(m_record->comId, this);
}

void SetAdapter::DeactivateAndKeepState() {
    m_record->flags |= FLAG_KEEP_STATE;
    Deactivate();
}

void SetAdapter::DeactivateUntilOutOfRange() {
    m_record->flags |= FLAG_REACTIVATE_OUT_OF_RANGE;
    Deactivate();
}

bool SetAdapter::MustFinish() {
    if (s_flags.Test(FLAG_SUSPENDED) && !(m_record->flags & FLAG_DS1_SET)) {
        return true;
    }
    if (m_record->flags & FLAG_FINISH) {
        return true;
    }
    return false;
}

void SetAdapter::Reset() {
    m_record = 0;
    m_prev = 0;
    m_next = 0;
    m_task = 0;
    m_typeIndex = -1;
    m_charInfo.reset();
    if (m_adapterState != 0) {
        delete m_adapterState;
        m_adapterState = 0;
    }
}

bool SetAdapter::IsOutOfRange() {
    if (m_record->flags & FLAG_ALWAYS_IN_RANGE) {
        return false;
    }
    Vector3 position(m_record->position.x, m_record->position.y, m_record->position.z);
    float range = 100.0f * m_record->range + s_rangeMargin;
    range *= range;
    return fn_80169BE4(&position, range);
}

float SetAdapter::GetRangeWithMargin() {
    return 100.0f * m_record->range + 100.0f;
}

void SetAdapter::SetState(SetAdapterState *state) {
    m_adapterState = state;
}

void SetAdapter::DeleteState() {
    if (m_adapterState != 0) {
        delete m_adapterState;
        m_adapterState = 0;
    }
}

bool SetAdapter::IsDeactivated() {
    if (m_record->flags & FLAG_REACTIVATE_OUT_OF_RANGE) {
        return false;
    }
    return (m_record->flags & FLAG_ACTIVE) == 0;
}

void SetAdapter::KeepState() {
    m_record->flags |= FLAG_KEEP_STATE;
}

void SetAdapter::SetCharInfo(boost::shared_ptr<CharInfo> charInfo) {
    m_charInfo = charInfo;
}

void SetAdapter::SendCommand(CharCommand *command) {
    if (command != 0) {
        if (boost::shared_ptr<CharInfo> charInfo = m_charInfo.lock()) {
            charInfo->ReceiveCommand(command);
            return;
        }
        delete command;
    }
}

extern "C" {

void InitializeSetAdapterFlags() {
    s_flags.Clear();
}

void FinalizeSetAdapterFlags() {
    s_flags.Clear();
}

void SuspendSetAdapters() {
    s_flags.Set(FLAG_SUSPENDED);
}

void ResumeSetAdapters() {
    s_flags.Reset(FLAG_SUSPENDED);
}

} // extern "C"

void SetAdapter::MarkError() {
    m_record->flags |= FLAG_ERROR;
}
