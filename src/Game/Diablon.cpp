/* Boss::Diablon::Diablon (class name from RTTI): the boss's character info, its factory and the
 * helpers that the behaviours and desires use for its target and counters. The file name is
 * inferred from the class. This file also keeps the weak copies of the boost::shared_ptr and
 * deleter members for Boss::Diablon::Diablon and CharCommandUnit that it uses. Method names marked
 * "(name inferred)" are not original. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/Diablon.h"
#include "Game/DiablonController.h"
#include "Game/DiablonEffect.h"
#include "Game/DiablonExecuter.h"
#include "Game/Task.h"
#include "Game/UnkManager_80079808.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* params must point to a valid table at the call: CreateTasks reads its field_0x00. The
 * allocation is not checked: when it fails only the constructor call is skipped, and the stores
 * that follow go through the null pointer. */
extern "C" boost::shared_ptr<Boss::Diablon::Diablon>
fn_802D9B18(Task *parent, s32 resourceKey, const Boss::Diablon::UnkDiablonParams_80558710 *params) {
    boost::shared_ptr<Boss::Diablon::Diablon> diablon =
        boost::shared_ptr<Boss::Diablon::Diablon>(new Boss::Diablon::Diablon());
    diablon->field_0x84 = resourceKey;
    diablon->m_params = params;
    diablon->m_self = diablon;
    diablon->CreateTasks(parent);
    return diablon;
}

namespace Boss {
namespace Diablon {

/* The Executer's constructor stores the task in field_0x68. Nothing checks it: if that allocation
 * fails, the Effect task gets a null parent and the call of fn_802DA06C goes through a null
 * pointer. */
void Diablon::CreateTasks(Task *parent) {
    boost::shared_ptr<Diablon> self = m_self.lock();

    field_0xCC = m_params->field_0x00;
    field_0xD0 = 0;

    new Controller(UnkTaskManager_8001C4F8::Instance()->GetLayer(7), self);
    new Executer(parent, self);
    new Effect(field_0x68, self);

    field_0x98.field_0x24 = 8;
    field_0x68->fn_802DA06C();
}

Diablon::Diablon() : CharInfo(0xAC) {
    field_0x5C = 3;
    m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit());
    m_controller = 0;
    field_0x68 = 0;
    m_effect = 0;
    m_params = 0;
}

Diablon::~Diablon() {}

void Diablon::fn_801DC980(CharCommand *command) {
    if (m_commandUnit.get() != 0) {
        fn_801D9C0C(m_commandUnit, command);
    } else {
        delete command;
    }
}

} // namespace Diablon
} // namespace Boss

/* The ratio of field_0xCC to m_params->field_0x00, at most 1. */
extern "C" float fn_802D96FC(Boss::Diablon::Diablon *diablon) {
    float ratio = (float)diablon->field_0xCC / (float)diablon->m_params->field_0x00;
    return fn_800704AC(ratio, 1.0f);
}

extern "C" void fn_802D96B0(Boss::Diablon::Diablon *diablon, s32 amount) {
    diablon->field_0xCC += amount;
    diablon->field_0xCC = fn_8016F21C(diablon->field_0xCC, 0, diablon->m_params->field_0x00);
}

/* The highest charge level (name inferred): the charge meters have an effect for each level from 0
 * to 5. */
static const s32 s_maxChargeLevel = 5;

extern "C" void fn_802D9664(Boss::Diablon::Diablon *diablon, s32 amount) {
    diablon->field_0xD0 += amount;
    diablon->field_0xD0 = fn_8016F21C(diablon->field_0xD0, 0, s_maxChargeLevel);
}

extern "C" float fn_802D9570(Boss::Diablon::Diablon *diablon) {
    boost::shared_ptr<CharInfo> target = diablon->m_target.lock();
    if (target.get() == 0) {
        return -1.0f;
    }

    Fn8040Vector3 toTarget = target->m_position - diablon->m_position;
    toTarget.y = 0.0f;
    fn_8040CE74(&toTarget);

    Fn8040Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = fn_8040D0AC(forward, diablon->m_rotation.y);
    return fn_8040CF90(toTarget, forward);
}

extern "C" float fn_802D94B8(Boss::Diablon::Diablon *diablon) {
    boost::shared_ptr<CharInfo> target = diablon->m_target.lock();
    if (target.get() == 0) {
        return 0.0f;
    }

    Fn8040Vector3 offset = target->m_position - diablon->m_position;
    offset.y = 0.0f;
    return fn_8040CF50(offset);
}
