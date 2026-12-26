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
#include "Game/MinMax.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace Boss {
namespace Diablon {

/* Highest charge level (name inferred): the charge meters have an effect for each level from 0
 * to 5. */
static const s32 s_maxChargeLevel = 5;

/* params must point to a valid table at the call: CreateTasks reads its field_0x00. The
 * allocation is not checked: when it fails only the constructor call is skipped, and the stores
 * that follow go through the null pointer. */
boost::shared_ptr<Diablon> Diablon::Create(Task *parent, s32 resourceKey,
                                           const UnkDiablonParams_80558710 *params) {
    boost::shared_ptr<Diablon> diablon = boost::shared_ptr<Diablon>(new Diablon());
    diablon->field_0x84 = resourceKey;
    diablon->m_params = params;
    diablon->m_self = diablon;
    diablon->CreateTasks(parent);
    return diablon;
}

/* The Executer's constructor stores the task in m_executer. Nothing checks it: if that allocation
 * fails, the Effect task gets a null parent and the call of CreateParts goes through a null
 * pointer. */
void Diablon::CreateTasks(Task *parent) {
    boost::shared_ptr<Diablon> self = m_self.lock();

    m_hp = m_params->field_0x00;
    m_chargeLevel = 0;

    new Controller(TaskManager::Instance()->GetTaskRoot(7), self);
    new Executer(parent, self);
    new Effect(m_executer, self);

    m_materialParam.lightNum = 8;
    m_executer->CreateParts();
}

Diablon::Diablon() : CharInfo(ID_DIABLON) {
    m_category = CATEGORY_ENEMY;
    m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit());
    m_controller = 0;
    m_executer = 0;
    m_effect = 0;
    m_params = 0;
}

Diablon::~Diablon() {}

void Diablon::ReceiveCommand(CharCommand *command) {
    if (m_commandUnit.get() != 0) {
        SendCommand(m_commandUnit, command);
    } else {
        delete command;
    }
}

/* The ratio of m_hp to m_params->field_0x00, at most 1. */
float Diablon::GetHpRatio() {
    float ratio = (float)m_hp / (float)m_params->field_0x00;
    return Min(ratio, 1.0f);
}

void Diablon::AddHp(s32 amount) {
    m_hp += amount;
    m_hp = Clamp<s32>(m_hp, 0, m_params->field_0x00);
}

void Diablon::AddChargeLevel(s32 amount) {
    m_chargeLevel += amount;
    m_chargeLevel = Clamp<s32>(m_chargeLevel, 0, s_maxChargeLevel);
}

float Diablon::GetTargetForwardDot() {
    boost::shared_ptr<CharInfo> target = m_target.lock();
    if (target.get() == 0) {
        return -1.0f;
    }

    Vector3 toTarget = target->m_position - m_position;
    toTarget.y = 0.0f;
    toTarget.Normalize();

    Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = RotateY(forward, m_rotation.y);
    return Dot(toTarget, forward);
}

float Diablon::GetTargetDistanceXZ() {
    boost::shared_ptr<CharInfo> target = m_target.lock();
    if (target.get() == 0) {
        return 0.0f;
    }

    Vector3 offset = target->m_position - m_position;
    offset.y = 0.0f;
    return offset.Length();
}

} // namespace Diablon
} // namespace Boss
