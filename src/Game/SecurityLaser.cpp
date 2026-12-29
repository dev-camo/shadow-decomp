/* The SecurityLaser gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The attack object's two callbacks are boost::function objects built with
 * boost::bind(&SetSecurityLaser::OnHitBefore, this, _1) and the same for OnHitAfter; their manager,
 * invoker and copy functions come from the boost headers. */
/* TNumEdit.h comes before CharaColliBaseCharInfo.h, in the order their names appear in the unit's
 * .rodata (alphabetical order would reverse them). */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/GadgetStageData.h"
#include "Game/SecurityLaser.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/GadgetUtility.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/BulletUtility.h"
#include "Game/AudioManager.h"
#include "Game/CollisionManager.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>
#include <cstdio>

using Effect::System::EffectElement;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionResult;

static const char *s_modelFile = "SECURITYLASER.BIN";

/* The default of the parameter "length", the distance by which the beam stops short of its end or
 * of the object it hits, and a third value that nothing in this file reads (the names are
 * inferred, and that the third one is a length). */
static const float s_defaultLength = MetersToUnits(10.0f);
static const float s_beamMargin = MetersToUnits(1.0f);
static const float s_unusedValue = MetersToUnits(0.3f);

/* The filter of UpdateBeam: rejects the gadget's own collision object, which is the context (name
 * inferred). */
static bool IsNotOwnColli(const CollisionFilterRecord *record) {
    if (record->target != 0 &&
        record->target == reinterpret_cast<CharaColliBase *>(record->context)) {
        return false;
    }
    return true;
}

namespace SecurityLaser {

const char *SetSecurityLaser::s_name = "SetSecurityLaser";

SetSecurityLaser::SetSecurityLaser(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_modelIndex(0), m_length(s_defaultLength), m_rotTime(0.0f),
      m_rotY(0.0f), m_moveTime(0.0f), m_moveX(0.0f), m_moveY(0.0f), m_moveZ(0.0f),
      m_type(TYPE_NORMAL) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_SECURITY_LASER, CharInfo::CATEGORY_GADGET);
    ReadOwner(owner);

    m_loadedModelIndex = m_modelIndex;
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_model->CreateModel(m_loadedModelIndex, 0);
    m_gadgetData = static_cast<GadgetBuilder::GadgetData *>(
        ResourceManager::Instance()->GetData(RESOURCE_STAGE_GADGET, s_modelFile));
    m_beamModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_beamModel->CreateModel(2, 0);
    m_endModel = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, s_modelFile);
    m_endModel->CreateModel(3, 0);

    m_model->EnableCollisionSetting(m_loadedModelIndex, boost::weak_ptr<CharInfo>(m_charInfo));
    m_colli = m_model->GetCollision(m_loadedModelIndex);

    m_attack = Weapon::Bullet::CreateAttack(
        Weapon::Bullet::Side::Enemy, boost::weak_ptr<CharInfo>(m_charInfo),
        AttackCallback(boost::bind(&SetSecurityLaser::OnHitBefore, this, _1)),
        AttackCallback(boost::bind(&SetSecurityLaser::OnHitAfter, this, _1)), 1.0f);

    if (m_flags.Test(FLAG_EFFECT_AND_SOUND)) {
        Vector3 position = m_charInfo->m_position;

        Vector3 direction(0.0f, 0.0f, -1.0f);

        m_effect = PlayStageEffect(&position, &direction, 0x4D);
    }

    FindLoopSound();
    UpdateModelMatrices();
}

SetSecurityLaser::~SetSecurityLaser() {
    if (!m_effect.expired()) {
        boost::shared_ptr<EffectElement> effect(m_effect.lock());

        if (effect.get() != 0) {
            effect->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        }

        m_effect.reset();
    }

    if (m_attack.get() != 0) {
        m_attack.reset();
    }
}

void SetSecurityLaser::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_beamModel.get() != 0) {
        m_beamModel->Update(dt);
    }
    if (m_endModel.get() != 0) {
        m_endModel->Update(dt);
    }

    UpdateMotion(dt);
    UpdateModelMatrices();
}

void SetSecurityLaser::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    UpdateModelMatrices();

    if (m_model.get() != 0) {
        if (m_modelIndex != m_loadedModelIndex) {
            m_model->DisableAllCollisionSettings();
            m_model->DeleteAllModels();
            m_loadedModelIndex = m_modelIndex;
            m_model->CreateModel(m_loadedModelIndex, 0);
            m_model->EnableCollisionSetting(m_loadedModelIndex,
                                            boost::weak_ptr<CharInfo>(m_charInfo));
            m_colli = m_model->GetCollision(m_loadedModelIndex);
        }

        /* Draws the beam at its full length and the line along which the gadget moves. */
        Vector3 end(0.0f, 0.0f, m_length);
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        end = matrix * end;
        DrawDebugLine(Line(m_charInfo->m_position, end), g_defaultDebugColor);

        Vector3 move(m_moveX, m_moveY, m_moveZ);
        Vector3 back = -move;
        Vector3 lineStart = m_charInfo->m_position + move;
        Vector3 lineEnd = m_charInfo->m_position + back;
        DrawDebugLine(Line(lineStart, lineEnd), g_defaultDebugColor);

        m_model->DrawDebug();
    }
}

void SetSecurityLaser::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    /* The nine parameters, m_modelIndex to m_type. */
    owner->GetParams(&m_modelIndex, 0x24);

    m_moveTimer = 0.0f;
    m_moveSpeed = (m_moveTime != 0.0f) ? 360.0f / m_moveTime : 0.0f;
    m_basePosition = m_charInfo->m_position;

    m_rotTimer = 0.0f;
    m_rotSpeed = (m_rotTime != 0.0f) ? 360.0f / m_rotTime : 0.0f;
    m_angle = 0.0f;
    m_beamFrame = 0;
    m_beamLength = 0.0f;

    m_flags.Clear();
    switch (m_type) {
    case TYPE_NORMAL:
        m_flags.Set(FLAG_CHECK_COLLISION);
        m_flags.Set(FLAG_EFFECT_AND_SOUND);
        break;
    case TYPE_FIXED:
        break;
    case TYPE_FIXED_WITH_EFFECT:
        m_flags.Set(FLAG_EFFECT_AND_SOUND);
        break;
    }

    m_loopSoundId = -1;
}

void SetSecurityLaser::UpdateModelMatrices() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }

    UpdateBeam();

    if (m_beamFrame == 0) {
        GadgetUtility::FrameSearch search;

        search.id = 1;
        m_model->ForAllParts(GadgetUtility::FindFrame, &search);
        m_beamFrame = search.frame;
    } else if (m_beamModel.get() != 0 && m_endModel.get() != 0) {
        RwMatrix *ltm = RwFrameGetLTM(m_beamFrame);
        Matrix34 matrix;

        matrix.SetIdentity();
        matrix.Translate(ltm->pos.x, ltm->pos.y, ltm->pos.z);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        matrix.RotateY(m_angle);
        matrix.Scale(1.0f, 1.0f, 0.1f * m_beamLength);
        m_beamModel->SetMatrix(&matrix);

        matrix.SetIdentity();
        matrix.Translate(ltm->pos.x, ltm->pos.y, ltm->pos.z);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        matrix.RotateY(m_angle);
        matrix.Translate(0.0f, 0.0f, m_beamLength);
        m_endModel->SetMatrix(&matrix);

        /* An original quirk: the u16 id is compared with -1, so the test always passes. */
        if (m_flags.Test(FLAG_EFFECT_AND_SOUND) && m_loopSoundId != -1) {
            Vector3 position(0.0f, 0.0f, 0.0f);

            position = matrix * position;
            AudioManager::Instance()->Play(m_loopSoundId, &position, this,
                                           SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 2);
        }
    }
}

void SetSecurityLaser::UpdateMotion(float dt) {
    if (m_moveTime > 0.0f) {
        m_moveTimer += dt;
        if (m_moveTimer > m_moveTime) {
            m_moveTimer = 0.0f;
        }

        float phase = m_moveSpeed * m_moveTimer;
        Vector3 move(m_moveX, m_moveY, m_moveZ);
        float distance = move.Length();

        move = move.Normalized();
        /* ToRadians converts as DegreesToRadians does; the original calls it here and converts the
         * swing's angles below in place. */
        move *= distance * std::sin(ToRadians(phase));
        m_charInfo->m_position = m_basePosition + move;
    }

    if (m_rotTime > 0.0f) {
        m_rotTimer += dt;
        if (m_rotTimer > m_rotTime) {
            m_rotTimer = 0.0f;
        }

        float amplitude = DegreesToRadians(0.5f * m_rotY);

        m_angle = amplitude * std::cos(DegreesToRadians(m_rotSpeed * m_rotTimer));
    }
}

void SetSecurityLaser::UpdateBeam() {
    if (m_beamFrame == 0) {
        return;
    }

    m_beamLength = m_length;

    /* Set when the beam ends at an object it hit, and always for TYPE_FIXED_WITH_EFFECT; the effect
     * at the beam's end is shown then and hidden otherwise. */
    bool hit = false;
    RwMatrix *ltm = RwFrameGetLTM(m_beamFrame);
    Vector3 start(0.0f, 0.0f, 0.0f);
    Vector3 end(0.0f, 0.0f, m_beamLength);
    Matrix34 matrix;

    matrix.SetIdentity();
    matrix.Translate(ltm->pos.x, ltm->pos.y, ltm->pos.z);
    matrix.RotateY(m_charInfo->m_rotation.y);
    matrix.RotateX(m_charInfo->m_rotation.x);
    matrix.RotateZ(m_charInfo->m_rotation.z);
    matrix.RotateY(m_angle);
    start = matrix * start;
    end = matrix * end;

    if (m_flags.Test(FLAG_CHECK_COLLISION)) {
        Line segment(start, end);
        boost::shared_ptr<CharaColliBase> colli(m_colli.lock());

        if (colli.get() != 0) {
            CollisionResult *result = CollisionManagerSingleton::Instance()->FindNearestHit(
                &segment, COLLISION_QUERY_ALL, CULLING_GROUP_8, IsNotOwnColli,
                reinterpret_cast<std::intptr_t>(colli.get()));

            if (result != 0) {
                Vector3 hitPosition = result->GetDetail()->GetPoint();
                const Vector3 &difference = start - hitPosition;
                m_beamLength = difference.Length();
                end = hitPosition;
                hit = true;
                delete result;
            }
        }
    }

    m_beamLength -= s_beamMargin;
    if (m_beamLength < 0.0f) {
        m_beamLength = 0.0f;
    }

    Weapon::Bullet::TestHit(CULLING_GROUP_GADGET, &start, &end, m_attack);

    if (!m_flags.Test(FLAG_CHECK_COLLISION) && m_flags.Test(FLAG_EFFECT_AND_SOUND)) {
        hit = true;
    }

    if (!m_effect.expired()) {
        boost::shared_ptr<EffectElement> effect(m_effect.lock());

        if (effect.get() != 0) {
            effect->SetBasePosition(end);
            if (hit) {
                effect->ClearFlags(Effect::System::ELEMENT_HIDDEN);
            } else {
                effect->SetFlags(Effect::System::ELEMENT_HIDDEN);
            }
        }
    }
}

void SetSecurityLaser::FindLoopSound() {
    if (m_model.get() != 0) {
        const char *modelName = m_model->GetModelName();

        m_loopSoundId = -1;
        if (modelName != 0) {
            char soundName[64];

            sprintf(soundName, "%s_lp", modelName);

            GadgetBuilder::SoundInfo *soundInfo =
                GadgetBuilder::FindSoundInfo(m_gadgetData, soundName);

            if (soundInfo != 0) {
                m_loopSoundId = soundInfo->soundId;
            }
        }
    }
}

void SetSecurityLaser::OnHitBefore(AttackCallbackParam &param) {}

void SetSecurityLaser::OnHitAfter(AttackCallbackParam &param) {}

} // namespace SecurityLaser

static const char *s_typeLabels[3] = {"Normal", "Fixed", "Fixed w/Eff"};

/* The label callback of the "type" entry, the ninth of the table (name inferred). */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    if (cursor->m_index == 8) {
        return s_typeLabels[cursor->m_value];
    }

    return 0;
}

/* Uses the literal: the original takes the string's address here instead of loading s_modelFile. */
void SecurityLaser::SetSecurityLaser::Initialize() {
    RequestResource("SECURITYLASER.BIN", REQUEST_BIN);
}

void SecurityLaser::SetSecurityLaser::Finalize() {}

void SecurityLaser::SetSecurityLaser::Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

    new SetSecurityLaser(parent, owner);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "length", 0, 0, 0, s_defaultLength, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "rot time(sec)", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "rot Y(deg)", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "move sec", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "X", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Y", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINGLE, "Z", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_SINT32, "type", 0, 0, 2, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_securityLaserGadgetTypeInfo = {
    "SECURITY LASER",
    SecurityLaser::SetSecurityLaser::Initialize,
    SecurityLaser::SetSecurityLaser::Finalize,
    SecurityLaser::SetSecurityLaser::Create,
    0,
    0,
    0x13EF,
    1,
    0,
    10,
    s_paramInfo,
};
