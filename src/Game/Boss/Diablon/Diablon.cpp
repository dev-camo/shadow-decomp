/* Boss::Diablon::Diablon (class name from RTTI): the boss's character info, its factory and the
 * helpers that the behaviours and desires use for its target and counters. The file name is
 * inferred from the class. This file also keeps the weak copies of the boost::shared_ptr and
 * deleter members for Boss::Diablon::Diablon and CharCommandUnit that it uses. Method names marked
 * "(name inferred)" are not original. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Boss/Diablon/Diablon.h"
#include "Game/Boss/Diablon/DiablonController.h"
#include "Game/Boss/Diablon/DiablonEffect.h"
#include "Game/Boss/Diablon/DiablonExecuter.h"
#include "Game/Math/MinMax.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace Boss {
namespace Diablon {

/* Highest charge level (name inferred): the charge meters have an effect for each level from 0
 * to 5. */
static const s32 s_maxChargeLevel = 5;

/* params must point to a valid table at the call: CreateTasks reads its maxHp. The allocation is
 * not checked: when it fails only the constructor call is skipped, and the stores that follow go
 * through the null pointer. */
boost::shared_ptr<Diablon> Diablon::Create(Task *parent, s32 resourceKey,
                                           const DiablonParams *params) {
    boost::shared_ptr<Diablon> diablon = boost::shared_ptr<Diablon>(new Diablon());
    diablon->m_resourceKey = resourceKey;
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

    m_hp = m_params->maxHp;
    m_chargeLevel = 0;

    new Controller(TaskManager::Instance()->GetTaskRoot(TaskRoot::Controller), self);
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
    if (m_commandUnit) {
        SendCommand(m_commandUnit, command);
    } else {
        delete command;
    }
}

/* The ratio of m_hp to m_params->maxHp, at most 1. */
float Diablon::GetHpRatio() {
    float ratio = (float)m_hp / (float)m_params->maxHp;
    return Min(ratio, 1.0f);
}

void Diablon::AddHp(s32 amount) {
    m_hp += amount;
    m_hp = Clamp<s32>(m_hp, 0, m_params->maxHp);
}

void Diablon::AddChargeLevel(s32 amount) {
    m_chargeLevel += amount;
    m_chargeLevel = Clamp<s32>(m_chargeLevel, 0, s_maxChargeLevel);
}

float Diablon::GetTargetForwardDot() {
    boost::shared_ptr<CharInfo> target = m_target.lock();
    if (!target) {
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
    if (!target) {
        return 0.0f;
    }

    Vector3 offset = target->m_position - m_position;
    offset.y = 0.0f;
    return offset.Length();
}

} // namespace Diablon
} // namespace Boss
