/* The CityChaosEmerald gadget (behaviour in the class comment). File name inferred from the class.
 * Method names marked "(name inferred)" are not original.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The model's collision callback is a boost::function object built with
 * boost::bind(&CityChaosEmerald::OnCollision, this, _1); its manager, invoker and copy functions
 * come from the boost headers. */
#include "Game/CityChaosEmerald.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCollision.h"
#include "Game/GadgetStageData.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GameState.h"
#include "Game/StageEffectId.h"
#include "Game/SwitchManager.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

const char *CityChaosEmerald::s_name = "CityChaosEmerald";

CityChaosEmerald::CityChaosEmerald(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CITY_CHAOS_EMERALD, CharInfo::CATEGORY_GADGET);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "CITYCHAOSEMERALD.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting(0, boost::weak_ptr<CharInfo>(m_charInfo));

    m_model->m_collisionCallback =
        ColliDetectCallback(boost::bind(&CityChaosEmerald::OnCollision, this, _1));

    CopyFromOwner(owner);
    UpdateModelMatrix();
    m_sound = PlayLoopAt(SE_Z1046_CHAOSEMERALD, &m_charInfo->m_position, this);
}

CityChaosEmerald::~CityChaosEmerald() {
    m_sound.Stop();
}

void CityChaosEmerald::Initialize() {
    RequestResource("CITYCHAOSEMERALD.BIN", REQUEST_BIN);
}

void CityChaosEmerald::Finalize() {}

void CityChaosEmerald::Create(SetAdapter *owner) {
    new CityChaosEmerald(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

void CityChaosEmerald::UpdateBody(float dt) {
    m_model->Update(dt);
}

void CityChaosEmerald::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    m_model->UpdateMotion();
}

void CityChaosEmerald::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetComId(&m_comId);
}

void CityChaosEmerald::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    matrix.RotateY(m_charInfo->m_rotation.y);
    m_model->SetMatrix(&matrix);
}

void CityChaosEmerald::OnCollision(ColliDetectArgs &args) {
    if (IsTouchedByPlayerCharacter(args.m_hits)) {
        Vector3 direction(0.0f, 0.0f, -1.0f);

        PlayStageEffect(&m_charInfo->m_position, &direction, STAGE_EFFECT_CHAOS_EMERALD);
        AudioManager::Instance()->Play(SE_SY23_GETKEY, 0, 0);
        g_gameState.currentStage.goalTouched = true;
        SwitchManager::Instance()->SetStateAndKeep(m_comId, 1);
        m_owner->DeactivateAndKeepState();
        Finish();
    }
}

GadgetTypeInfo g_cityChaosEmeraldGadgetTypeInfo = {
    "CityChaosEmerald",
    CityChaosEmerald::Initialize,
    CityChaosEmerald::Finalize,
    CityChaosEmerald::Create,
    0,
    0,
    0x3E8,
    1,
    0,
    10,
    0,
};
