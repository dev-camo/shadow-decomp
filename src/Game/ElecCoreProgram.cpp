/* The ELEC_CORE gadget (behaviour in the class comment). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * The command handler and the model attack object's callback are boost::function objects built with
 * boost::bind(&ElecCoreProgram::OnCommand, this, _1) and boost::bind(&ElecCoreProgram::OnDamage,
 * this, _1); their manager, invoker and copy functions come from the boost headers. */
/* Matching workaround: the unit's .data holds the base lists of the type records of TNumEdit's
 * and CharaColliBase's derived classes, which these two headers emit through their stand-in
 * inline functions (see TNumEdit.h). TNumEdit.h comes before CharaColliBaseCharInfo.h, in the
 * order their names appear in the unit's .rodata. Revisit when the original inline functions or
 * their real callers are recovered. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/ElecCoreProgram.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/ColorARGB.h"
#include "Game/FrameRotationAxes.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/SharedConstants.h"
#include "Game/MaterialState.h"
#include "Game/PartFrameSearch.h"
#include "Game/VibrationRequest.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/ResourceRequest.h"
#include "Game/Geometry.h"
#include "Game/MissionManager.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"
#include "rw/rpworld.h"
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The part callback (name inferred; ElecFireWall's and ElecSecurityCode's have the same body):
 * stores the frame of the clump of the part whose id equals the searched id and stops the walk once
 * a frame is found. */
static GadgetModelPart *FindPartFrame(GadgetModelPart *part, void *userData) {
    PartFrameSearch *search = static_cast<PartFrameSearch *>(userData);

    if (search != 0 && part->clump != 0 && part->id == search->id) {
        search->frame = static_cast<RwFrame *>(part->clump->object.parent);
        if (search->frame != 0) {
            return 0;
        }
    }
    return part;
}

const char *ElecCoreProgram::s_name = "ElecCoreProgram";

/* The value that goes linearly from `from` at t0 to `to` at t1 (name inferred). */
static inline float Interpolate(float t, float from, float to, float t0, float t1) {
    float ratio = (t - t0) / (t1 - t0);

    return from + ratio * (to - from);
}

ElecCoreProgram::ElecCoreProgram(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_SPRING, CharInfo::CATEGORY_GADGET, "ElecCoreProgram");

    m_missionTarget = GiMissionTarget::Create(Mission::Type::Dark, 0);
    m_missionTarget->SetFarDistance(1200.0f);
    m_missionTarget->SetVisible(true);

    m_charInfo->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit);
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&ElecCoreProgram::OnCommand, this, _1));

    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "CORE.BIN");
    m_model->CreateModel(0, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));
    m_target = Target::Create(Target::Status::Homing | Target::Status::Weapon);

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->CreateAttack(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->SetDamageCallback(
            ATTACK_LEVEL_0, AttackCallback(boost::bind(&ElecCoreProgram::OnDamage, this, _1)));
    }

    m_model->EnableMaterialSetting("mat1");
    m_model->EnableMaterialSetting("mat2");
    m_model->EnableMaterialSetting("mat3");
    m_model->EnableMaterialSetting("mat4_1");
    m_model->EnableMaterialSetting("mat4_2");
    m_model->EnableMaterialSetting("mat4_3");
    m_model->EnableMaterialSetting("mat4_4");
    m_model->EnableMaterialSetting("mat4_5");
    m_model->EnableMaterialSetting("mat5");

    CopyFromOwner(m_owner);
    m_state = STATE_IDLE;
    m_hitsLeft = 16;
    m_time = 0.0f;
    m_hitTime = 0.0f;
    UpdateModelMatrix();
}

ElecCoreProgram::~ElecCoreProgram() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
    Target::Release(m_target);
}

void ElecCoreProgram::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->Update(dt);
    }
    UpdateModelMatrix();
    RotateParts(dt);

    switch (m_state) {
    case STATE_IDLE:
        UpdateIdle(dt);
        break;

    case STATE_BREAKING:
        if (m_time >= 1.0f) {
            boost::shared_ptr<Mission::Mission> mission =
                MissionManager::Instance()->GetMission(Mission::Type::Dark).lock();

            if (mission.get() != 0 && !mission->IsCompleted()) {
                mission->SetInProgress(true);
                mission->Complete();
            }

            Vibration::StartWithPos(9, &m_charInfo->m_position, Vibration::PAD_ALL);
            Deactivate();
            Finish();
        } else {
            UpdateBreakColors(dt);
            UpdateBreakScale();
        }
        break;
    }
}

void ElecCoreProgram::UpdateBreakColors(float dt) {
    static ColorARGB s_mat1Color0(0xFE, 0xB2, 0xB2, 0xB2);
    static ColorARGB s_mat1Color1(0xFE, 0x19, 0x19, 0x19);
    static ColorARGB s_mat1Color2(0xFE, 0xFF, 0xFF, 0xFF);
    static ColorARGB s_mat1Color3(0xFE, 0x00, 0x00, 0x00);
    static ColorARGB s_fadeColor0(0xFE, 0xFF, 0xFF, 0xFF);
    static ColorARGB s_fadeColor1(0xFE, 0x00, 0x00, 0x00);
    static ColorARGB s_mat5Color0(0xFE, 0x00, 0x00, 0x00);
    static ColorARGB s_mat5Color1(0xFE, 0x7F, 0x7F, 0x7F);

    MaterialState *mat1 = m_model->GetMaterialState("mat1");
    MaterialState *mat2 = m_model->GetMaterialState("mat2");
    MaterialState *mat3 = m_model->GetMaterialState("mat3");
    MaterialState *mat4_1 = m_model->GetMaterialState("mat4_1");
    MaterialState *mat4_2 = m_model->GetMaterialState("mat4_2");
    MaterialState *mat4_3 = m_model->GetMaterialState("mat4_3");
    MaterialState *mat4_4 = m_model->GetMaterialState("mat4_4");
    MaterialState *mat4_5 = m_model->GetMaterialState("mat4_5");
    MaterialState *mat5 = m_model->GetMaterialState("mat5");

    m_time += dt;
    float time = m_time;

    if (mat1 != 0) {
        if (0.0f <= time && time < 0.2f) {
            InterpolateMaterialColor(mat1, time, 0.0f, 0.2f, s_mat1Color0, s_mat1Color1);
        } else if (0.2f <= time && time < 0.8f) {
            InterpolateMaterialColor(mat1, time, 0.2f, 0.8f, s_mat1Color1, s_mat1Color2);
        } else {
            InterpolateMaterialColor(mat1, time, 0.8f, 1.0f, s_mat1Color2, s_mat1Color3);
        }
    }

    if (mat2 != 0 && mat3 != 0 && mat4_1 != 0 && mat4_2 != 0 && mat4_3 != 0 && mat4_4 != 0 &&
        mat4_5 != 0 && 0.8f <= time) {
        InterpolateMaterialColor(mat2, time, 0.8f, 1.0f, s_fadeColor0, s_fadeColor1);
        InterpolateMaterialColor(mat3, time, 0.8f, 1.0f, s_fadeColor0, s_fadeColor1);
        InterpolateMaterialColor(mat4_1, time, 0.8f, 1.0f, s_fadeColor0, s_fadeColor1);
        InterpolateMaterialColor(mat4_2, time, 0.8f, 1.0f, s_fadeColor0, s_fadeColor1);
        InterpolateMaterialColor(mat4_3, time, 0.8f, 1.0f, s_fadeColor0, s_fadeColor1);
        InterpolateMaterialColor(mat4_4, time, 0.8f, 1.0f, s_fadeColor0, s_fadeColor1);
        InterpolateMaterialColor(mat4_5, time, 0.8f, 1.0f, s_fadeColor0, s_fadeColor1);
    }

    if (mat5 != 0) {
        if (0.0f <= time && time < 0.1f) {
            InterpolateMaterialColor(mat5, time, 0.0f, 0.1f, s_mat5Color0, s_mat5Color1);
        } else if (0.8f <= time) {
            InterpolateMaterialColor(mat5, time, 0.8f, 1.0f, s_mat5Color1, s_mat5Color0);
        }
    }
}

/* Requires a nonzero period and a quotient that fits in an int after truncation. */
static float TimeInCycle(float time, float period);

void ElecCoreProgram::UpdateIdle(float dt) {
    m_time += dt;

    static ColorARGB s_pulseColor0(0xFE, 0x7F, 0x66, 0x00);
    static ColorARGB s_pulseColor1(0xFE, 0xB2, 0xB2, 0xB2);

    float period = 1.0f / 3.0f;
    float phase = TimeInCycle(m_time, period);

    MaterialState *mat1 = m_model->GetMaterialState("mat1");
    if (mat1 != 0) {
        if (0.0f <= phase && phase < 0.25f) {
            InterpolateMaterialColor(mat1, phase, 0.0f, 0.25f, s_pulseColor0, s_pulseColor1);
        } else {
            InterpolateMaterialColor(mat1, phase, 0.25f, period, s_pulseColor1, s_pulseColor0);
        }
    }

    if (m_hitTime > 0.0f) {
        m_hitTime -= dt;
        if (m_hitTime < 0.0f) {
            m_hitTime = 0.0f;
        }
    } else {
        MaterialState *mat2 = m_model->GetMaterialState("mat2");
        if (mat2 != 0) {
            if (m_hitsLeft <= 1) {
                mat2->SetColor(0x40, 0x00, 0x00, 0x4C);
            } else if (m_hitsLeft <= 8) {
                mat2->SetColor(0x40, 0x7F, 0x00, 0x00);
            } else {
                mat2->SetColor(0x40, 0x00, 0x4D, 0x00);
            }
        }
    }
}

/* The time since the start of the current cycle.
 * Matching workaround: an inferred function (name included); its only caller has it expanded in
 * every release, and none has a copy. That it is a function, here, shows in its conversion
 * constant, which is at 0x805F6540 in USA (GUPE8P), before 1/3 in UpdateIdle. Written in the
 * caller, the constant moves to 0x805F6550. Revisit if a build with a copy turns up. */
static float TimeInCycle(float time, float period) {
    return time - static_cast<int>(time / period) * period;
}

void ElecCoreProgram::ResetFromOwner(SetAdapter *owner) {
    CopyFromOwner(owner);
    UpdateModelMatrix();
    if (m_model != 0) {
        m_model->UpdateMotion();
        m_model->DrawDebug();
    }
}

void ElecCoreProgram::CopyFromOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
}

void ElecCoreProgram::UpdateModelMatrix() {
    if (m_model != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        m_model->SetMatrix(&matrix);
    }
    if (m_target.get() != 0) {
        m_target->SetPosition(m_charInfo->m_position);
    }
    if (m_missionTarget.get() != 0) {
        Vector3 offset(0.0f, 34.0f, 0.0f);

        const Vector3 &position = offset + m_charInfo->m_position;
        m_missionTarget->SetPosition(position);
    }
}

void ElecCoreProgram::OnCommand(CharCommand &command) {}

/* How RotateParts turns the spinning parts (ids 3 to 7, in order; names inferred). */
struct ElecCorePartMotion {
    /* 0x0 */ float angleX;    /* the fixed angle about the x axis */
    /* 0x4 */ float angleZ;    /* the fixed angle about the z axis */
    /* 0x8 */ float spinSpeed; /* the angle about the y axis advances by this times dt */
};
CHECK_SIZEOF(ElecCorePartMotion, 0xC);

/* Defined before RotateParts, its only user; the original's .data has the table after the
 * constructor's two member function pointer constants. */
static ElecCorePartMotion s_partMotions[5] = {
    {-3.0f, -5.0f, 2.0f * g_pi},          /* part 3 */
    {0.0f, 30.0f, -2.0f * g_pi / 1.5f},   /* part 4 */
    {50.0f, 5.0f, -2.0f * g_pi / 1.2f},   /* part 5 */
    {30.0f, 70.0f, 2.0f * g_pi / 0.8f},   /* part 6 */
    {-30.0f, -50.0f, 2.0f * g_pi / 0.9f}, /* part 7 */
};

void ElecCoreProgram::RotateParts(float dt) {
    if (m_model != 0) {
        PartFrameSearch search;

        for (int i = 0; i < 5; i++) {
            search.id = i + 3;
            search.frame = 0;
            m_model->ForAllParts(FindPartFrame, &search);
            m_partFrames[search.id] = search.frame;
            m_partMatrices[search.id] = search.frame->modelling;

            m_partAngles[search.id] += dt * s_partMotions[i].spinSpeed;
            RotateZ(m_partFrames[search.id], rwCOMBINEREPLACE, s_partMotions[i].angleZ);
            RotateX(m_partFrames[search.id], rwCOMBINEPRECONCAT, s_partMotions[i].angleX);
            RotateY(m_partFrames[search.id], rwCOMBINEPRECONCAT, m_partAngles[search.id]);
            RwFrameTransform(m_partFrames[search.id], &m_partMatrices[search.id],
                             rwCOMBINEPOSTCONCAT);
        }
    }
}

void ElecCoreProgram::UpdateBreakScale() {
    if (m_model != 0) {
        PartFrameSearch search;

        search.id = 0;
        search.frame = 0;
        m_model->ForAllParts(FindPartFrame, &search);
        m_partFrames[0] = search.frame;
        m_partMatrices[0] = search.frame->modelling;

        search.id = 8;
        search.frame = 0;
        m_model->ForAllParts(FindPartFrame, &search);
        m_partFrames[8] = search.frame;
        m_partMatrices[8] = search.frame->modelling;

        float time = m_time;

        if (m_partFrames[0] != 0) {
            float factor;

            if (time < 0.2f) {
                factor = Interpolate(time, 1.0f, 0.1f, 0.0f, 0.2f);
            } else if (time < 0.8f) {
                factor = Interpolate(time, 0.1f, 20.0f, 0.2f, 0.8f);
            } else {
                factor = Interpolate(time, 20.0f, 30.0f, 0.8f, 1.0f);
            }

            RwV3d scale = {factor, factor, factor};

            RwFrameScale(m_partFrames[0], &scale, rwCOMBINEREPLACE);
            RwFrameTransform(m_partFrames[0], &m_partMatrices[0], rwCOMBINEPOSTCONCAT);
        }

        if (m_partFrames[8] != 0) {
            float factor;

            if (time < 0.1f) {
                factor = Interpolate(time, 1.0f, 20.0f, 0.0f, 0.1f);
            } else if (time < 0.8f) {
                factor = Interpolate(time, 20.0f, 160.0f, 0.1f, 0.8f);
            } else {
                factor = Interpolate(time, 160.0f, 200.0f, 0.8f, 1.0f);
            }

            RwV3d scale = {factor, factor, factor};

            RwFrameScale(m_partFrames[8], &scale, rwCOMBINEREPLACE);
            RwFrameTransform(m_partFrames[8], &m_partMatrices[8], rwCOMBINEPOSTCONCAT);
        }
    }
}

void ElecCoreProgram::OnDamage(AttackCallbackParam &param) {
    if (m_hitTime == 0.0f && m_state == STATE_IDLE) {
        MaterialState *mat2 = m_model->GetMaterialState("mat2");
        if (mat2 != 0) {
            mat2->SetColor(0x60, 0xC0, 0x40, 0x40);
        }

        m_hitTime = 0.05f;
        m_hitsLeft--;
        if (m_hitsLeft <= 0) {
            param.m_result = ATTACK_RESULT_DESTROYED;
            m_state = STATE_BREAKING;
            m_time = 0.0f;
            AudioManager::Instance()->Play(SE_Z2065_CWALL_BREAK, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        } else {
            param.m_result = ATTACK_RESULT_DAMAGED;
            AudioManager::Instance()->Play(SE_Z2064_CWALL_DAMAGE, &m_charInfo->m_position, 0,
                                           SE_OPTION_POSITION);
        }
    } else {
        param.m_result = ATTACK_RESULT_IGNORED;
    }
}

void ElecCoreProgram::Initialize() {
    RequestResource("CORE.BIN", REQUEST_BIN);
}

void ElecCoreProgram::Finalize() {}

void ElecCoreProgram::Create(SetAdapter *owner) {
    new ElecCoreProgram(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

GadgetTypeInfo g_elecCoreProgramGadgetTypeInfo = {
    "ELEC_CORE",
    ElecCoreProgram::Initialize,
    ElecCoreProgram::Finalize,
    ElecCoreProgram::Create,
    0,
    0,
    0x7DB,
    1,
    0,
    10,
    0,
};
