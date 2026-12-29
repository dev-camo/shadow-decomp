/* The MOVE_FOOTING gadget (class described in Game/FootingMovable.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first).
 *
 * The character info's command handler and the damage callback of the model entry's attack object
 * are boost::function objects built with boost::bind(&FootingMovable::method, this, _1); their
 * managers, invokers and copy functions come from the boost headers. */
#include <cmath>
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included only for the RTTI
 * records that their never-called stand-in functions emit (see the notes there); no code in this
 * file uses TNumEdit or CharaColliBaseCharInfo. TNumEdit.h comes first, in the order their names
 * appear in the unit's .rodata (alphabetical order would reverse them). Revisit when the original
 * inline functions or their real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/FootingMovable.h"
#include "Game/AngleConversion.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharaColliBase.h"
#include "Game/CharInfo.h"
#include "Game/DebugDisp.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/GadgetUtility.h"
#include "Game/MetersToUnits.h"
#include "Game/CharCommonCommand.h"
#include "Game/GameState.h"
#include "Game/SwitchManager.h"
#include "Game/GadgetData.h"
#include "Game/NearZero.h"
#include "Game/ResourceRequest.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

/* The length of the character info's m_velocity above which UpdateSound requests the move sound
 * (name inferred). */
static const float s_moveSoundSpeed = MetersToUnits(0.05f);

/* value modulo divisor rounded to the nearest integer, or 0 unless divisor >= 0.5 (so also for
 * NaN) (name inferred). */
static inline u32 ModuloRounded(u32 value, float divisor) {
    return divisor >= 0.5f ? value % (u32)(0.5f + divisor) : 0;
}

namespace FootingMovable {

const char *FootingMovable::s_name = "FootingMovable";

FootingMovable::FootingMovable(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_FOOTING_MOVABLE, CharInfo::CATEGORY_GADGET);
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&FootingMovable::OnCommand, this, _1));

    ReadOwner(owner);
    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "FOOTINGMOVABLE.BIN");
    m_modelIndex = m_params.model;
    m_model->CreateModel(m_modelIndex, 1);
    m_model->EnableCollisionSetting(m_modelIndex, boost::weak_ptr<CharInfo>(m_charInfo));

    m_flags.Reset(FLAG_SOUND);
    m_flags.Reset(FLAG_SOUND_START);
    if (m_model->m_gadgetData != 0) {
        GadgetBuilder::SoundInfo *soundInfo =
            GadgetBuilder::FindSoundInfo(m_model->m_gadgetData, m_modelIndex);

        if (soundInfo != 0) {
            m_moveSound = soundInfo->soundId;
            m_flags.Set(FLAG_SOUND);
            m_flags.Set(FLAG_SOUND_START);
        }
    }

    UpdateModelMatrix();
}

FootingMovable::~FootingMovable() {
    m_sound.Stop();
}

void FootingMovable::UpdateWaitSwitch(float dt) {
    if (SwitchManager::Instance()->GetState(m_comId) == 1) {
        if (m_type == TYPE_NORMAL) {
            m_state = STATE_NORMAL_START;
        } else if (m_type == TYPE_PATH) {
            m_state = STATE_PATH_START;
        } else if (m_type == TYPE_LOOP_PATH) {
            /* Nothing: ReadOwner does not make this type wait. */
        } else if (m_type == TYPE_ONE_WAY) {
            m_state = STATE_ONE_WAY;
        } else if (m_type == TYPE_NORMAL_PAUSE) {
            m_state = STATE_NORMAL_PAUSE_START;
        }
    }
}

void FootingMovable::UpdateNormalStart(float dt) {
    /* The start phase from "spd" (see the class comment). */
    m_angle = ModuloRounded(g_gameState.clock.stageFrameCount, m_params.spd);
    m_state = STATE_NORMAL;
    SetupParticleCtrl();
}

void FootingMovable::UpdatePathStart(float dt) {
    if (PathManager::Instance()->SelectPathByNumber(&m_path, m_params.param0)) {
        m_path.MoveToStart();
        m_charInfo->m_position = m_path.GetPosition();
        m_charInfo->m_rotation = m_path.GetRotation(false, PATH_DIRECTION_FORWARD);

        /* The start phase from "spd" (see the class comment). */
        m_angle = ModuloRounded(g_gameState.clock.stageFrameCount, m_params.spd);
        m_state = STATE_PATH;
    }
    SetupParticleCtrl();
}

void FootingMovable::UpdateLoopPathStart(float dt) {
    if (PathManager::Instance()->SelectPathByNumber(&m_path, m_params.param0)) {
        m_path.MoveToStart();
        m_charInfo->m_position = m_path.GetPosition();
        m_charInfo->m_rotation = m_path.GetRotation(false, PATH_DIRECTION_FORWARD);
        m_angle = 0.0f;
        m_state = STATE_LOOP_PATH;
        m_charInfo->m_rotation.x = 0.0f;
        m_charInfo->m_rotation.z = 0.0f;
        UpdateModelMatrix();
    }
    SetupParticleCtrl();
}

void FootingMovable::UpdateNormal(float dt) {
    Vector3 end(m_params.param0, m_params.param1, m_params.param2);

    /* Adds the start to the offset and subtracts it again, as the original does (it calls
     * Vector3::Add and then Vector3::Difference). */
    end += m_start;

    Vector3 direction = end - m_start;
    float halfLength = 0.5f * direction.Length();

    direction = direction.Normalized();
    m_angle += m_params.acc;
    direction *= halfLength - halfLength * std::cos(ToRadians(m_angle));
    m_charInfo->m_position = direction + m_start;
    UpdateModelMatrix();
}

void FootingMovable::UpdatePath(float dt) {
    m_angle += m_params.acc;

    float halfLength = 0.5f * m_path.GetLength();
    float distance = halfLength - halfLength * std::cos(DegreesToRadians(m_angle));

    m_path.MoveToStart();
    PathManager::Instance()->AdvanceAlongPath(&m_path, distance, PATH_DIRECTION_FORWARD,
                                              &m_charInfo->m_position, &m_charInfo->m_rotation,
                                              false);
    m_charInfo->m_rotation.x = 0.0f;
    m_charInfo->m_rotation.z = 0.0f;
    UpdateModelMatrix();
}

void FootingMovable::UpdateLoopPath(float dt) {
    m_angle += m_params.acc * dt;
    m_path.MoveToStart();
    if (PathManager::Instance()->AdvanceAlongPath(&m_path, m_angle, PATH_DIRECTION_FORWARD,
                                                  &m_charInfo->m_position, &m_charInfo->m_rotation,
                                                  true)) {
        m_angle -= m_path.GetLength();
    }
    m_charInfo->m_rotation.x = 0.0f;
    m_charInfo->m_rotation.z = 0.0f;
    UpdateModelMatrix();
}

void FootingMovable::UpdateOneWay(float dt) {
    m_angle += 0.001f * m_params.spd * dt;
    if (m_angle > 1.0f) {
        m_angle = 1.0f;
    }

    Vector3 offset(m_params.param0, m_params.param1, m_params.param2);

    offset *= m_angle;
    m_charInfo->m_position = m_start + offset;
    UpdateModelMatrix();
}

void FootingMovable::UpdateNormalSyncStart(float dt) {
    m_syncTime = g_gameState.clock.stageTime;
    MoveNormalSync(m_syncTime);
    UpdateModelMatrix();
    m_state = STATE_NORMAL_SYNC;
    SetupParticleCtrl();
}

void FootingMovable::UpdateNormalSync(float dt) {
    m_syncTime += m_charInfo->GetFrameTime()->time;
    MoveNormalSync(m_syncTime);
    UpdateModelMatrix();
}

void FootingMovable::UpdatePathSyncStart(float dt) {
    if (PathManager::Instance()->SelectPathByNumber(&m_path, m_params.param0)) {
        m_path.MoveToStart();
        m_charInfo->m_position = m_path.GetPosition();
        m_charInfo->m_rotation = m_path.GetRotation(false, PATH_DIRECTION_FORWARD);
        m_state = STATE_PATH_SYNC;
        UpdateModelMatrix();
    }
    m_syncTime = g_gameState.clock.stageTime;
    SetupParticleCtrl();
}

void FootingMovable::UpdatePathSync(float dt) {
    m_syncTime += m_charInfo->GetFrameTime()->time;
    m_angle = 0.05f * (m_params.spd * (20.0f * m_syncTime)) + m_angleOffset;

    float halfLength = 0.5f * m_path.GetLength();
    float distance = halfLength - halfLength * std::cos(DegreesToRadians(m_angle));

    m_path.MoveToStart();
    PathManager::Instance()->AdvanceAlongPath(&m_path, distance, PATH_DIRECTION_FORWARD,
                                              &m_charInfo->m_position, &m_charInfo->m_rotation,
                                              false);
    m_charInfo->m_rotation.x = 0.0f;
    m_charInfo->m_rotation.z = 0.0f;
    UpdateModelMatrix();
}

void FootingMovable::UpdateNormalPauseStart(float dt) {
    MovePause(dt);
    UpdateModelMatrix();
    m_flags.Set(FLAG_TO_END);
    m_state = STATE_NORMAL_PAUSE;
    SetupParticleCtrl();
}

void FootingMovable::UpdateNormalPause(float dt) {
    if (m_flags.Test(FLAG_PAUSE)) {
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_flags.Reset(FLAG_PAUSE);
        }
    } else {
        MovePause(dt);
    }
    UpdateModelMatrix();
}

void FootingMovable::MoveNormalSync(float time) {
    m_angle = 0.05f * (m_params.spd * (20.0f * time)) + m_angleOffset;

    Vector3 end(m_params.param0, m_params.param1, m_params.param2);

    /* Adds the start to the offset and subtracts it again, as the original does (it calls
     * Vector3::Add and then Vector3::Difference). */
    end += m_start;

    Vector3 direction = end - m_start;
    float halfLength = 0.5f * direction.Length();

    direction = direction.Normalized();
    direction *= halfLength - halfLength * std::cos(ToRadians(m_angle));
    m_charInfo->m_position = direction + m_start;
}

void FootingMovable::UpdateBody(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->Update(dt);
    }

    switch (m_state) {
    case STATE_WAIT_SWITCH:
        UpdateWaitSwitch(dt);
        break;
    case STATE_NORMAL_START:
        UpdateNormalStart(dt);
        break;
    case STATE_PATH_START:
        UpdatePathStart(dt);
        break;
    case STATE_LOOP_PATH_START:
        UpdateLoopPathStart(dt);
        break;
    case STATE_NORMAL:
        UpdateNormal(dt);
        break;
    case STATE_PATH:
        UpdatePath(dt);
        break;
    case STATE_LOOP_PATH:
        UpdateLoopPath(dt);
        break;
    case STATE_DAMAGE_PAUSE:
        m_timer -= dt;
        if (m_timer <= 0.0f) {
            m_timer = 0.0f;
            m_state = m_resumeState;
            m_flags.Set(FLAG_DAMAGE_PAUSE);
        }
        break;
    case STATE_ONE_WAY:
        UpdateOneWay(dt);
        break;
    case STATE_NORMAL_SYNC_START:
        UpdateNormalSyncStart(dt);
        break;
    case STATE_NORMAL_SYNC:
        UpdateNormalSync(dt);
        break;
    case STATE_PATH_SYNC_START:
        UpdatePathSyncStart(dt);
        break;
    case STATE_PATH_SYNC:
        UpdatePathSync(dt);
        break;
    case STATE_NORMAL_PAUSE_START:
        UpdateNormalPauseStart(dt);
        break;
    case STATE_NORMAL_PAUSE:
        UpdateNormalPause(dt);
        break;
    }

    UpdateSound(dt);
}

void FootingMovable::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    if (m_model.get() == 0) {
        return;
    }

    if (m_modelIndex != m_params.model) {
        int count = m_model->GetModelCount();

        m_modelIndex = m_params.model;
        if (m_modelIndex < 0) {
            m_modelIndex = 0;
        }
        if (m_modelIndex > count - 1) {
            m_modelIndex = count - 1;
        }

        m_particleCtrl.reset();
        m_model->DisableAllCollisionSettings();
        m_model->DeleteAllModels();
        m_model->CreateModel(m_modelIndex, 1);
        m_model->EnableCollisionSetting(m_modelIndex, boost::weak_ptr<CharInfo>(m_charInfo));

        boost::weak_ptr<CharaColliAttack> attackWeak = m_model->CreateAttack(m_modelIndex);

        if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback =
                AttackCallback(boost::bind(&FootingMovable::OnDamage, this, _1));
        }

        m_params.model = m_modelIndex;
        owner->SetParams(&m_params, sizeof(m_params));
    }

    UpdateModelMatrix();

    Vector3 start = m_charInfo->m_position;
    Vector3 end(m_params.param0, m_params.param1, m_params.param2);

    end += start;
    DrawDebugLine(Line(start, end), g_defaultDebugColor);
    m_model->DrawDebug();
}

void FootingMovable::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_params, sizeof(m_params));
    owner->GetComId(&m_comId);
    m_angle = 0.0f;
    m_type = m_params.type;
    m_flags.Clear();
    m_particleCtrl.reset();

    if (m_params.pauseDamage > 0.0f) {
        m_flags.Set(FLAG_DAMAGE_PAUSE);
    } else {
        m_flags.Reset(FLAG_DAMAGE_PAUSE);
    }

    switch (m_type) {
    case TYPE_NORMAL:
        m_state = STATE_NORMAL_START;
        break;
    case TYPE_PATH:
        m_state = STATE_PATH_START;
        break;
    case TYPE_LOOP_PATH:
        m_state = STATE_LOOP_PATH_START;
        break;
    case TYPE_NORMAL_SYNC:
        m_state = STATE_NORMAL_SYNC_START;
        break;
    case TYPE_PATH_SYNC:
        m_state = STATE_PATH_SYNC_START;
        break;
    case TYPE_NORMAL_PAUSE:
        m_state = STATE_NORMAL_PAUSE_START;
        break;
    default:
        m_state = STATE_WAIT_SWITCH;
        break;
    }

    switch (m_type) {
    case TYPE_NORMAL:
    case TYPE_ONE_WAY:
    case TYPE_NORMAL_PAUSE:
        if (m_comId > 0) {
            m_state = STATE_WAIT_SWITCH;
        }
        break;
    }

    m_start = m_charInfo->m_position;
    m_angleOffset = 180.0f - 180.0f * m_params.pos;
    m_syncTime = 0.0f;
}

void FootingMovable::UpdateModelMatrix() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.RotateX(m_charInfo->m_rotation.x);
        matrix.RotateZ(m_charInfo->m_rotation.z);
        m_model->SetMatrix(&matrix);
    }
}

void FootingMovable::MovePause(float dt) {
    m_angle += dt * (20.0f * m_params.acc);

    Vector3 offset(m_params.param0, m_params.param1, m_params.param2);
    /* Nothing reads end; the original computes it all the same. */
    Vector3 end = m_start + offset;
    float halfLength = 0.5f * offset.Length();

    offset = offset.Normalized();
    if (m_flags.Test(FLAG_TO_END)) {
        if (m_angle > 180.0f) {
            m_angle = 180.0f;
            m_flags.Reset(FLAG_TO_END);
            m_flags.Set(FLAG_TO_START);
            m_flags.Set(FLAG_PAUSE);
            m_timer = m_params.pause;
        }
    } else if (m_flags.Test(FLAG_TO_START)) {
        if (m_angle > 360.0f) {
            m_angle = 0.0f;
            m_flags.Reset(FLAG_TO_START);
            m_flags.Set(FLAG_TO_END);
            m_flags.Set(FLAG_PAUSE);
            m_timer = m_params.pause;
        }
    }

    offset *= halfLength - halfLength * std::cos(ToRadians(m_angle));
    m_charInfo->m_position = offset + m_start;
}

void FootingMovable::UpdateSound(float dt) {
    if (m_flags.Test(FLAG_SOUND)) {
        if (m_flags.Test(FLAG_SOUND_START)) {
            m_sound.Stop();
            m_lastPosition = m_charInfo->m_position;
            m_flags.Reset(FLAG_SOUND_START);
        } else {
            if (IsNearZero(dt)) {
                m_charInfo->m_velocity = g_zeroVector;
            } else {
                m_charInfo->m_velocity = (m_charInfo->m_position - m_lastPosition) * (1.0f / dt);
            }

            if (m_charInfo->m_velocity.Length() > s_moveSoundSpeed) {
                if (m_sound.m_owner == 0) {
                    m_sound = PlayLoopFollowingByTable(m_moveSound, &m_charInfo->m_position, this);
                }
            } else if (m_sound.m_owner != 0) {
                m_sound.Stop();
            }

            m_lastPosition = m_charInfo->m_position;
        }
    }
}

void FootingMovable::OnDamage(AttackCallbackParam &param) {
    if (m_flags.Test(FLAG_DAMAGE_PAUSE)) {
        if (boost::shared_ptr<CharaColliAttack> attack = param.m_attacker.lock()) {
            if ((attack->m_kindFlags & (ATTACK_KIND_BULLET | ATTACK_KIND_LASER)) == 0) {
                param.m_result = ATTACK_RESULT_BLOCKED;
                return;
            }

            m_resumeState = m_state;
            m_state = STATE_DAMAGE_PAUSE;
            m_timer = m_params.pauseDamage;
            m_flags.Reset(FLAG_DAMAGE_PAUSE);
            param.m_result = ATTACK_RESULT_DAMAGED;
            return;
        }
    }

    param.m_result = ATTACK_RESULT_BLOCKED;
}

void FootingMovable::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_SET_TRANSPARENT: {
        SetTransparentCommand &transparent = static_cast<SetTransparentCommand &>(command);

        if (transparent.m_enable) {
            if (m_model.get() != 0) {
                m_model->SetOpacity(transparent.m_alpha);

                boost::shared_ptr<CharaColliBase> probe =
                    m_model->GetCollision(m_modelIndex).lock();

                if (probe.get() != 0) {
                    int count = probe->GetRangeCount();

                    if (count > 16) {
                        count = 16;
                    }
                    for (int i = 0; i < count; i++) {
                        int flags = probe->GetRangeFlags(i);

                        m_probeFlags[i] = flags;
                        flags |= s_transparentFlag;
                        probe->SetRangeFlags(flags, i);
                    }
                }
            }
        } else if (m_model.get() != 0) {
            m_model->ResetOpacity();

            boost::shared_ptr<CharaColliBase> probe = m_model->GetCollision(m_modelIndex).lock();

            if (probe.get() != 0) {
                int count = probe->GetRangeCount();

                if (count > 16) {
                    count = 16;
                }
                for (int i = 0; i < count; i++) {
                    probe->SetRangeFlags(m_probeFlags[i], i);
                }
            }
        }
        break;
    }
    }
    command.m_flags |= CharCommand::FLAG_RECEIVED;
}

void FootingMovable::SetupParticleCtrl() {
    if (m_particleCtrl.get() == 0 && m_model.get() != 0) {
        m_particleCtrl = CreateGadgetParticleCtrl();

        WeakGadgetParticleCtrl weakParticleCtrl;

        weakParticleCtrl.ptr = m_particleCtrl;
        m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
    }
    if (m_particleCtrl.get() != 0) {
        m_particleCtrl->PlayRefExternal(-1);
    }
}

} // namespace FootingMovable

void FootingMovable::FootingMovable::Initialize() {
    RequestResource("FOOTINGMOVABLE.BIN", REQUEST_BIN);
}

void FootingMovable::FootingMovable::Finalize() {}

void FootingMovable::FootingMovable::Create(SetAdapter *owner) {
    new FootingMovable(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

/* The names of the values of the "type" parameter, and the labels of "spd", "acc", "pause",
 * "pos", "param0", "param1" and "param2" for each type. */
static const char *s_typeLabels[FootingMovable::FootingMovable::TYPE_COUNT] = {
    "type : normal",       "type : path",       "type : loop path",     "type : one way",
    "type : normal(sync)", "type : path(sync)", "type : normal(pause)",
};
static const char *s_spdLabels[FootingMovable::FootingMovable::TYPE_COUNT] = {
    "spd", "spd", "N/A", "spd", "spd", "spd", "N/A"};
static const char *s_accLabels[FootingMovable::FootingMovable::TYPE_COUNT] = {
    "acc", "acc", "acc", "N/A", "N/A", "N/A", "acc"};
static const char *s_pauseLabels[FootingMovable::FootingMovable::TYPE_COUNT] = {
    "N/A", "N/A", "N/A", "N/A", "N/A", "N/A", "pause(sec)"};
static const char *s_posLabels[FootingMovable::FootingMovable::TYPE_COUNT] = {
    "N/A", "N/A", "N/A", "N/A", "Init Pos(0.0-1.0)", "Init Pos(0.0-1.0)", "N/A",
};
static const char *s_param0Labels[FootingMovable::FootingMovable::TYPE_COUNT] = {
    "X", "path id", "path id", "X", "X", "path id", "X"};
static const char *s_param1Labels[FootingMovable::FootingMovable::TYPE_COUNT] = {
    "Y", "N/A", "N/A", "Y", "Y", "N/A", "Y"};
static const char *s_param2Labels[FootingMovable::FootingMovable::TYPE_COUNT] = {
    "Z", "N/A", "N/A", "Z", "Z", "N/A", "Z"};

/* The label callback of the descriptor's "type", "spd", "acc", "pause", "pos", "param0", "param1"
 * and "param2" entries (name inferred): the labels of the parameters after "type" follow the value
 * of the last "type" label request. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static s32 s_type = 0;

    if (cursor->m_index == 1) {
        s_type = cursor->m_value;
        return s_typeLabels[cursor->m_value];
    } else if (cursor->m_index == 2) {
        return s_spdLabels[s_type];
    } else if (cursor->m_index == 3) {
        return s_accLabels[s_type];
    } else if (cursor->m_index == 4) {
        return s_pauseLabels[s_type];
    } else if (cursor->m_index == 5) {
        return s_posLabels[s_type];
    } else if (cursor->m_index == 6) {
        return s_param0Labels[s_type];
    } else if (cursor->m_index == 7) {
        return s_param1Labels[s_type];
    } else if (cursor->m_index == 8) {
        return s_param2Labels[s_type];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "model", 0, 0, 65536, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINT32, "type", FootingMovable::FootingMovable::TYPE_NORMAL,
     FootingMovable::FootingMovable::TYPE_NORMAL, FootingMovable::FootingMovable::TYPE_NORMAL_PAUSE,
     0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "spd", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "acc", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "pause", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "pos", 0, 0, 0, 0.0f, 0.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "param0", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "param1", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "param2", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "pause damage", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_footingMovableGadgetTypeInfo = {
    "MOVE_FOOTING",
    FootingMovable::FootingMovable::Initialize,
    FootingMovable::FootingMovable::Finalize,
    FootingMovable::FootingMovable::Create,
    0,
    0,
    0xF,
    1,
    0,
    10,
    s_paramInfo,
};
