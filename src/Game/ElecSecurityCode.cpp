/* ElecSecurityCode (behaviour in the class comment): the objects that the ELEC_SECURITY gadget
 * (ElecSecurityCodeGenerator.cpp) creates. File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first).
 *
 * The three callbacks of the model's attack object are boost::function objects built with
 * boost::bind(&ElecSecurityCode::..., this, _1); their manager, invoker and copy functions come
 * from the boost headers. */
/* Matching workaround: TNumEdit.h is included only for the RTTI records that its never-called
 * stand-in functions emit (see the note there), and it comes before CharaColliBaseCharInfo.h, in
 * the order their names appear in the unit's .rodata (alphabetical order would reverse them).
 * Revisit with the TNumEdit stand-ins. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/ElecSecurityCode.h"
#include "Game/AdjustAngle.h"
#include "Game/CharInfo.h"
#include "Game/ElecSecurityCodeGenerator.h"
#include "Game/FrameRotationAxes.h"
#include "Game/GadgetCrash3D.h"
#include "Game/SharedConstants.h"
#include "Game/GameState.h"
#include "Game/PartFrameSearch.h"
#include "Game/ResourceManager.h"
#include "Game/GadgetData.h"
#include "Game/AudioManager.h"
#include "Game/fn_8026EE9C.h"
#include "Game/Geometry.h"
#include "Game/PlayerManager.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "rw/rpworld.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionFilterRecord;

/* The most a chasing code turns its pitch and its yaw per update, in radians (inferred: the step is
 * passed to AdjustAngle without dt). */
static const float s_turnStep = 0.33333f * g_pi;
/* How fast a code spins its character info's yaw in STATE_GROWING, in radians per second
 * (inferred). */
static const float s_spinSpeed = 6.0f * g_pi;

/* The height of the target above the character info for each type (name inferred). */
static const float s_targetHeights[3] = {15.0f, 10.0f, 6.5f};

/* The name of the character info (identifier inferred). */
static const char s_name[] = "ElecSecurityCode";

/* The part callback (name inferred; ElecFireWall's and ElecCoreProgram's have the same body):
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

ElecSecurityCode::ElecSecurityCode(s32 type, const Vector3 &position,
                                   ElecSecurityCodeGenerator *generator, const Angle2 &rotation,
                                   SplitSide splitSide)
    : m_type(type), m_rotation(rotation), m_splitSide(splitSide) {
    m_time = 0.0f;
    m_state = STATE_GROWING;
    m_scale.x = m_scale.z = 0.0f;
    m_scale.y = 3.0f;
    m_partAngles[0] = m_partAngles[1] = m_partAngles[2] = 0.0f;

    m_charInfo =
        CreateGadgetCharInfo(CharInfo::ID_ELEC_SECURITY_CODE, CharInfo::CATEGORY_GADGET, s_name);
    m_charInfo->m_position = position;
    m_charInfo->m_rotation = Angle3(0.0f, 0.0f, 0.0f);

    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "SECURITY.BIN");
    m_model->CreateModel(m_type, 0);
    m_model->EnableCollisionSetting(m_type, boost::weak_ptr<CharInfo>(m_charInfo));
    m_target =
        Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                       Target::Status::Homing | Target::Status::Weapon | Target::Status::GroupGun);
    m_attack = m_model->CreateAttack(m_type);

    if (boost::shared_ptr<CharaColliAttack> attack = m_attack.lock()) {
        attack->SetAttack(ATTACK_LEVEL_1, 1.0f, ATTACK_KIND_BODY,
                          AttackCallback(boost::bind(&ElecSecurityCode::OnHitBefore, this, _1)),
                          AttackCallback(boost::bind(&ElecSecurityCode::OnHitAfter, this, _1)));
        attack->SetDamageCallback(
            ATTACK_LEVEL_1, AttackCallback(boost::bind(&ElecSecurityCode::OnDamage, this, _1)));
        attack->m_attackEnabled = false;

        if (m_model != 0) {
            m_model->DisableCollision(m_type, -1);
        }
    }

    UpdateModelMatrix();
    m_generator = generator;
    AudioManager::Instance()->Play(SE_Z2058_SCODE_APPEAR, &m_charInfo->m_position, 0,
                                   SE_OPTION_POSITION);
}

ElecSecurityCode::~ElecSecurityCode() {
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }

    Target::Release(m_target);
}

bool ElecSecurityCode::Update(float dt) {
    if (m_model != 0) {
        m_model->Update(dt);
    }

    if (g_gameState.currentStage.IsStopped()) {
        return true;
    }

    switch (m_state) {
    case STATE_GROWING: {
        m_time += dt;

        float progress = m_time;

        if (progress >= 1.0f) {
            progress = 1.0f;

            if (boost::shared_ptr<CharaColliAttack> attack = m_attack.lock()) {
                attack->m_attackEnabled = true;

                if (m_model != 0) {
                    m_model->EnableCollision(m_type, -1);
                }
            }

            m_state = STATE_CHASING;
        }

        m_scale.x = m_scale.z = progress;
        m_scale.y = 2.0f * (1.0f - progress) + 1.0f;
        m_charInfo->m_rotation.y += s_spinSpeed * dt;

        if (m_splitSide != SPLIT_SIDE_NONE) {
            MoveApart(dt);
        }
        break;
    }

    case STATE_CHASING:
        Chase(dt);
        AudioManager::Instance()->Play(SE_Z2059_SCODE_MOVING_LP, &m_charInfo->m_position, this,
                                       SE_OPTION_POSITION | SE_OPTION_RENEW, 0, 5);
        break;

    case STATE_HIT:
        if (boost::shared_ptr<CharaColliAttack> attack = m_attack.lock()) {
            attack->m_attackEnabled = false;

            if (m_model != 0) {
                m_model->DisableCollision(m_type, -1);
            }
        }

        AudioManager::Instance()->Play(SE_Z2065_CWALL_BREAK, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);

        if (m_type == 0 || m_type == 1) {
            /* Creates two codes of the next type, 5 units from the code on either side along a
             * direction made from the one away from the nearest character info: (z, 0, x),
             * normalised and turned by pi / 8 about the x axis; (1, 0, 0.5) normalised
             * when that direction has no x or z, and (1, 0, 0) without a character info. */
            boost::shared_ptr<CharInfo> nearest =
                PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();
            Vector3 direction;

            if (nearest.get() != 0) {
                direction = m_charInfo->m_position - nearest->m_position;

                if (direction.x == 0.0f && direction.z == 0.0f) {
                    direction = Vector3(1.0f, 0.0f, 0.5f).Normalized();
                } else {
                    direction = Vector3(direction.z, 0.0f, direction.x).Normalized();
                    direction = RotateX(direction, 0.125f * g_pi);
                }
            } else {
                direction = Vector3(1.0f, 0.0f, 0.0f);
            }

            m_generator->m_codes.push_back(
                new ElecSecurityCode(m_type + 1, m_charInfo->m_position + direction * 5.0f,
                                     m_generator, ForwardToAngles(direction), SPLIT_SIDE_RIGHT));
            m_generator->m_codes.push_back(
                new ElecSecurityCode(m_type + 1, m_charInfo->m_position - direction * 5.0f,
                                     m_generator, ForwardToAngles(direction), SPLIT_SIDE_LEFT));

            m_generator->field_0x3C = nearest;
            return false;
        } else if (m_type == 2) {
            ShowBreakEffect();
            return false;
        }
        break;
    case STATE_UNUSED_3:
        break;
    }

    UpdateModelMatrix();
    RotateParts(dt);
    return true;
}

/* The filter that Move passes to MoveSphereThroughCollision with the character info as the context
 * (name inferred): collision objects that are not the character colliders of a living character
 * info are tested; a character collider is skipped when the record has the flag 0x100000, when its
 * owner is a player, an NPC or a vehicle (by its category), or when its owner is the code's own
 * character info. */
static bool IsObstacle(const CollisionFilterRecord *record) {
    CharInfo *owner = 0;
    CharaColliBaseCharInfo *collider = dynamic_cast<CharaColliBaseCharInfo *>(record->target);

    /* owner is a raw pointer taken from a temporary shared_ptr, which is released before owner is
     * read below, and the collider holds only a weak pointer: the reads rely on an owner outside
     * this function keeping the character info alive (which object that is is not identified). */
    if (collider != 0) {
        owner = collider->GetOwner().lock().get();
    }

    if (owner == 0) {
        return true;
    }

    if ((record->flags & 0x100000) != 0 || owner->GetCategory() == CharInfo::CATEGORY_PLAYER ||
        owner->GetCategory() == CharInfo::CATEGORY_NPC ||
        owner->GetCategory() == CharInfo::CATEGORY_VEHICLE ||
        reinterpret_cast<CharInfo *>(record->context) == owner) {
        return false;
    }
    return true;
}

void ElecSecurityCode::Chase(float dt) {
    boost::shared_ptr<CharInfo> nearest =
        PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();
    /* nearest is used without a null test, as in the original. */
    Vector3 toNearest = nearest->m_position - m_charInfo->m_position;

    Angle2 rotation = ForwardToAngles(toNearest);

    m_rotation.x = AdjustAngle(rotation.x, m_rotation.x, s_turnStep);
    m_rotation.y = AdjustAngle(rotation.y, m_rotation.y, s_turnStep);

    Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = RotateX(forward, m_rotation.x);
    forward = RotateY(forward, m_rotation.y);

    float distanceSquared = toNearest.LengthSquared();

    m_charInfo->m_acceleration = nearest->m_acceleration;
    if (distanceSquared > 0.0f) {
        m_charInfo->m_acceleration += forward * 50.0f;
    }

    Move(dt);
}

void ElecSecurityCode::MoveApart(float dt) {
    boost::shared_ptr<CharInfo> nearest =
        PlayerManager::Instance()->GetNearestPlayer(&m_charInfo->m_position).lock();
    /* nearest is used without a null test, as in the original. */
    Vector3 toNearest = nearest->m_position - m_charInfo->m_position;

    Angle2 rotation = ForwardToAngles(toNearest);

    switch (m_splitSide) {
    case SPLIT_SIDE_RIGHT:
        rotation.y -= 0.85f * g_pi;
        break;
    case SPLIT_SIDE_LEFT:
        rotation.y += 0.85f * g_pi;
        break;
    }
    m_rotation = rotation;

    Vector3 forward(0.0f, 0.0f, -1.0f);
    forward = RotateX(forward, m_rotation.x);
    forward = RotateY(forward, m_rotation.y);

    float distanceSquared = toNearest.LengthSquared();

    m_charInfo->m_acceleration = nearest->m_acceleration;
    if (distanceSquared > 0.0f) {
        m_charInfo->m_acceleration += forward * 75.0f;
    }

    Move(dt);
}

void ElecSecurityCode::Move(float dt) {
    Vector3 start = m_charInfo->m_position;
    IntegrateMotion(&m_charInfo->m_position, &m_charInfo->m_velocity, &m_charInfo->m_acceleration,
                    3.0f, dt);

    float radius = 0.0f;

    switch (m_type) {
    case 0:
        radius = 15.0f;
        break;
    case 1:
        radius = 10.0f;
        break;
    case 2:
        radius = 7.5f;
        break;
    }

    /* The sphere's centre is its radius above the position. */
    start.y += radius;
    m_charInfo->m_position.y += radius;
    MoveSphereThroughCollision(&m_charInfo->m_position, &start, radius, &m_charInfo->m_velocity,
                               IsObstacle, reinterpret_cast<std::intptr_t>(m_charInfo.get()));
    m_charInfo->m_position.y -= radius;
}

void ElecSecurityCode::UpdateModelMatrix() {
    if (m_model != 0) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
        matrix.Translate(m_charInfo->m_position);
        matrix.RotateY(m_charInfo->m_rotation.y);
        matrix.Scale(m_scale.x, m_scale.y, m_scale.z);
        m_model->SetMatrix(&matrix);
    }

    if (m_target.get() != 0) {
        Vector3 position = m_charInfo->m_position;
        position.y += s_targetHeights[m_type];
        m_target->SetPosition(position);
    }
}

void ElecSecurityCode::RotateParts(float dt) {
    if (m_model != 0) {
        PartFrameSearch search;
        int i;

        for (i = 0; i < 3; i++) {
            search.id = m_type * 3 + i;
            search.frame = 0;
            m_model->ForAllParts(FindPartFrame, &search);
            m_partFrames[i] = search.frame;
            if (search.frame != 0) {
                m_partMatrices[i] = search.frame->modelling;
            }
        }

        if (m_partFrames[0] != 0) {
            m_partAngles[0] += g_pi * dt;
            RotateY(m_partFrames[0], rwCOMBINEREPLACE, m_partAngles[0]);
            RwFrameTransform(m_partFrames[0], &m_partMatrices[0], rwCOMBINEPOSTCONCAT);
        }

        if (m_partFrames[1] != 0) {
            m_partAngles[1] += 2.0f * g_pi * dt;
            RotateY(m_partFrames[1], rwCOMBINEREPLACE, m_partAngles[1]);
            RwFrameTransform(m_partFrames[1], &m_partMatrices[1], rwCOMBINEPOSTCONCAT);
        }

        if (m_partFrames[2] != 0) {
            m_partAngles[2] += -2.0f * g_pi * dt;
            RotateY(m_partFrames[2], rwCOMBINEREPLACE, m_partAngles[2]);
            RwFrameTransform(m_partFrames[2], &m_partMatrices[2], rwCOMBINEPOSTCONCAT);
        }
    }
}

void ElecSecurityCode::ShowBreakEffect() {
    if (m_model != 0) {
        GadgetBuilder::ModelPartInfo *partInfo = m_model->GetPartInfo(9);

        if (partInfo != 0) {
            ResourceManager *resources = ResourceManager::Instance();
            EffectCrash3DRParams parameters(m_charInfo, 0);

            parameters.speed = 1.3f;
            parameters.clump = static_cast<RpClump *>(
                resources->GetData(RESOURCE_STAGE_GADGET, partInfo->clumpFile));
            parameters.playsEffects = 1;
            parameters.time = 150;
            SetEffectCrash3D_R(&parameters);
        }
    }
}

void ElecSecurityCode::OnHitBefore(AttackCallbackParam &param) {
    param.m_direction = m_charInfo->m_velocity;
    param.m_speed = param.m_direction.Length();
    param.m_direction.Normalize();

    if (param.m_speed == 0.0f) {
        Vector3 up(0.0f, 1.0f, 0.0f);

        param.m_direction = up;
        param.m_speed = 1.0f;
    }
}

void ElecSecurityCode::OnHitAfter(AttackCallbackParam &param) {}

void ElecSecurityCode::OnDamage(AttackCallbackParam &param) {
    if (m_state == STATE_CHASING) {
        param.m_result = ATTACK_RESULT_DESTROYED;
        m_state = STATE_HIT;
    } else {
        param.m_result = ATTACK_RESULT_BLOCKED;
    }
}
