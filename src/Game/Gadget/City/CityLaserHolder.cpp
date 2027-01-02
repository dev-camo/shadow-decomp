/* CityLaserHolder (class name from RTTI): the gadget of a laser in the city stage. It holds a
 * CityLaser (named after the boost::checked_deleter<CityLaser> RTTI string and the CITYLASER.BIN
 * model file) that, as far as the code shows (behaviour inferred), waits until a character comes
 * within the range, counts down a timer, then shows the beam and creates a CommonBomb task at its
 * own position when the beam starts and at each new target that the beam's collision object
 * reports. File name inferred from the class. Method names marked "(name inferred)" are not
 * original. Deferred inlining emits these definitions in reverse order, with helper copies after
 * their callers. */
#include "Game/Math/AngleConversion.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonBomb.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Motion/MotionControl.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Gadget/GadgetParticleCtrl.h"
#include "Game/Collision/CollisionResultList.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/TaskManager.h"
#include "Game/Sound/SoundId.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <algorithm>
#include <vector>

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Collision::CollisionResultIterator;
using SonicteamUSA::System::Collision::CollisionResultList;

class CityLaser;
class CityLaserHolder;

/* The height of the segment that goes up from the laser, and the radius around it that the bombs
 * are placed in: each bomb goes to the target's position, moved towards the nearest point of the
 * segment until it is at most s_hitRadius away from it (names inferred). */
static const float s_hitHeight = MetersToUnits(100.0f);
static const float s_hitRadius = MetersToUnits(1.0f);
/* The length and radius of the beam's collision object (names inferred). */
static const float s_beamLength = MetersToUnits(50.0f);
static const float s_beamRadius = MetersToUnits(1.0f);

/* The gadget parameters in the order of the descriptor's table below. */
struct CityLaserParams {
    /* The values of mode, named after the table's label "0:NORMAL 1:RENDITION". */
    enum Mode { MODE_NORMAL = 0, MODE_RENDITION = 1 };

    /* 0x0 */ s32 mode;          /* Mode */
    /* 0x4 */ float rangeLength; /* RANGE_LENGTH (m); converted to the game's units */
    /* 0x8 */ float timer;       /* TIMER (sec) */
};
CHECK_SIZEOF(CityLaserParams, 0xC);

/* Two words per mode (names inferred): whom the laser's bombs hit, and whether STATE_FIRING plays
 * the model's particle effects. */
struct CityLaserConfig {
    /* 0x0 */ s32 bombFlags; /* CommonBombHitFlag bits */
    /* 0x4 */ u8 playsEffects;
};
CHECK_SIZEOF(CityLaserConfig, 0x8);

static const CityLaserConfig s_configs[2] = {{COMMON_BOMB_HIT_ALL, 1},
                                             {COMMON_BOMB_HIT_ENEMY | COMMON_BOMB_HIT_GADGET, 0}};

class CityLaser {
  public:
    /* The values of m_state (names inferred: the models of CITYLASER.BIN that two of them show are
     * called "LaserPredict" and "Laser"). */
    enum State {
        STATE_WAITING = 0,    /* until the first player comes into range */
        STATE_COUNTDOWN = 1,  /* until m_timer has run out */
        STATE_PREDICTING = 2, /* shows where the beam will be; only with MODE_NORMAL */
        STATE_FIRING = 3,
        STATE_FINISHED = 4 /* the holder finishes */
    };

    CityLaser(CityLaserHolder *holder, SetAdapter *owner);
    ~CityLaser();

    /* Runs the state machine for one frame (name inferred). */
    void Update(float dt);
    /* Changes the state and sets up what the new one shows (name inferred). */
    void SetState(State state);
    /* Re-reads the owner's position and byte and redraws the shapes (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Places the model at the character info's position (name inferred). */
    void UpdateModelMatrix();
    /* Draws two debug spheres (the range and a fixed radius of 50) and two debug cylinders (the
     * beam's collision object and the bomb placement radius) (name inferred). */
    void DrawRange();

    /* Creates a blast at position (name inferred).
     *
     * Matching workaround: SpawnBomb exists only as an inline member so that the caller's character
     * info position is read through the out-of-line operator->, as in the original. Revisit if the
     * original's helper is found. */
    void SpawnBomb(const Vector3 *position) {
        CreateCommonBomb(position, COMMON_BOMB_NORMAL, m_config->bombFlags, 1.0f);
    }

    /* 0x00 */ CityLaserHolder *m_holder;
    /* 0x04 */ const CityLaserConfig *m_config;
    /* 0x08 */ State m_state;
    /* 0x0C */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x14 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x1C */ boost::shared_ptr<CharaColliBase> m_colli;
    /* 0x24 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x2C */ std::vector<boost::weak_ptr<CharaColliBase> > m_hits;
    /* 0x38 */ float m_timer;
    /* 0x3C */ u8 m_comId; /* the owner's com id (SetAdapter::GetComId) */
};
CHECK_SIZEOF(CityLaser, 0x40);

class CityLaserHolder : public Gadget {
  public:
    CityLaserHolder(Task *parent, SetAdapter *owner);
    virtual ~CityLaserHolder();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root and its laser (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests CITYLASER.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the parameters from the owner (name inferred). */
    void CopyFromOwner(SetAdapter *owner);
    /* Builds the laser (name inferred). */
    void CreateLaser(SetAdapter *owner);

    /* The parameters (name inferred; so are the pointer return and the definition in the class).
     * Matching workaround: an inferred inline accessor of the same form as ChaoHolder's (see
     * ChaoHolder.cpp), used wherever the laser reads the parameters. In CityLaser::Update the PS2
     * release (SLUS-21261) forms the address of m_params behind the distance (0x47A914) and reads
     * rangeLength from there. Reading the member directly differs on the PS2, a local pointer or
     * reference to m_params on the GameCube, and a local copy of rangeLength on both. Revisit when
     * the original accessor is found. */
    const CityLaserParams *GetParams() const {
        return &m_params;
    }

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<CityLaser> m_laser;
    /* 0x38 */ CityLaserParams m_params;
};
CHECK_SIZEOF(CityLaserHolder, 0x48);

const char *CityLaserHolder::s_name = "CityLaserHolder";

/* The predicate that remove_if uses to drop the targets that are gone (name inferred). */
static bool IsExpired(boost::weak_ptr<CharaColliBase> target) {
    return target.expired();
}

CityLaser::CityLaser(CityLaserHolder *holder, SetAdapter *owner)
    : m_holder(holder), m_config(&s_configs[m_holder->GetParams()->mode]), m_state(STATE_WAITING) {
    m_timer = 0.0f;
    m_colli.reset();
    m_hits.clear();
    m_hits.reserve(8);

    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_CITY_LASER_HOLDER, CharInfo::CATEGORY_GADGET);
    m_charInfo->m_rotation.Clear();
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetComId(&m_comId);

    m_model = CreateGadgetModelInfo(RESOURCE_STAGE_GADGET, "CITYLASER.BIN");
}

CityLaser::~CityLaser() {}

void CityLaser::Update(float dt) {
    switch (m_state) {
    case STATE_WAITING: {
        boost::shared_ptr<CharInfo> character =
            PlayerManager::Instance()->GetPlayer(g_player1Id).lock();

        if (character) {
            Vector3 distance = character->m_position - m_charInfo->m_position;
            if (distance.Length() < m_holder->GetParams()->rangeLength) {
                SetState(STATE_COUNTDOWN);
            }
        }
        break;
    }
    case STATE_COUNTDOWN:
        m_timer -= dt;
        if (m_timer < 0.0f) {
            if (m_holder->GetParams()->mode == CityLaserParams::MODE_NORMAL) {
                SetState(STATE_PREDICTING);
            } else {
                SetState(STATE_FIRING);
            }
        }
        break;
    case STATE_PREDICTING: {
        boost::shared_ptr<_stMtnPlayWork> motion = m_model->GetMotionPlayWork(0).lock();

        if (motion) {
            if (stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                SetState(STATE_FIRING);
            }
        }
        break;
    }
    case STATE_FIRING: {
        boost::shared_ptr<_stMtnPlayWork> motion = m_model->GetMotionPlayWork(1).lock();

        if (motion) {
            if (stMtnControlWorkFlag(motion.get(), 0, 3, ST_MTN_FLAG_CTRL_READ)) {
                SetState(STATE_FINISHED);
            } else if (m_colli) {
                CollisionResultList *hits = m_colli->GetHits();

                if (hits) {
                    /* Drop the targets that are gone from the list of the ones that already got
                     * a bomb. */
                    m_hits.erase(std::remove_if(m_hits.begin(), m_hits.end(), IsExpired),
                                 m_hits.end());

                    Line segment(Vector3(m_charInfo->m_position.x,
                                         s_hitHeight + m_charInfo->m_position.y,
                                         m_charInfo->m_position.z),
                                 m_charInfo->m_position);

                    for (CollisionResultIterator iterator(hits->Begin()); iterator != hits->End();
                         iterator++) {
                        boost::shared_ptr<CharaColliBase> target = (*iterator)->GetTarget().lock();

                        if (target) {
                            std::vector<boost::weak_ptr<CharaColliBase> >::iterator known =
                                m_hits.begin();

                            for (; known != m_hits.end(); known++) {
                                boost::shared_ptr<CharaColliBase> listed = known->lock();

                                if (listed && listed == target) {
                                    break;
                                }
                            }
                            if (known == m_hits.end()) {
                                m_hits.push_back(boost::weak_ptr<CharaColliBase>(target));

                                /* Set when the target's owner is a player or an NPC (both have
                                 * ID_PLAYER; the bomb tests the category instead); only
                                 * MODE_RENDITION checks it. */
                                bool skip = false;

                                if (m_holder->GetParams()->mode ==
                                    CityLaserParams::MODE_RENDITION) {
                                    boost::shared_ptr<CharInfo> owner =
                                        CharaColliManagerSingleton::Instance()
                                            ->GetOwner(target)
                                            .lock();

                                    if (owner && owner->GetId() == CharInfo::ID_PLAYER) {
                                        skip = true;
                                    }
                                }
                                if (!skip) {
                                    const Vector3 *position = target->GetPosition();
                                    Vector3 point = GetClosestPointOnSegment(&segment, position);
                                    Vector3 clamped = *position - point;
                                    if (clamped.Length() > s_hitRadius) {
                                        clamped.Normalize();
                                        clamped *= s_hitRadius;
                                    }
                                    point += clamped;
                                    SpawnBomb(&point);
                                }
                            }
                        }
                    }
                }
            }
        }
        break;
    }
    }

    m_model->Update(dt);
    if (m_particleCtrl) {
        m_particleCtrl->Update(dt);
    }
}

void CityLaser::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetComId(&m_comId);
    UpdateModelMatrix();
    DrawRange();
    m_model->UpdateMotion();
}

void CityLaser::SetState(State state) {
    switch (m_state) {
    case STATE_PREDICTING:
        if (m_particleCtrl) {
            m_particleCtrl->Stop();
            m_particleCtrl.reset();
        }
        m_model->ReleaseMotion(0);
        m_model->DeleteAllModels();
        break;
    case STATE_FIRING:
        if (m_particleCtrl) {
            m_particleCtrl->Stop();
            m_particleCtrl.reset();
        }
        m_model->ReleaseMotion(1);
        m_model->DeleteAllModels();
        CharaColliManagerSingleton::Instance()->Release(&m_colli);
        m_hits.clear();
        break;
    }

    switch (state) {
    case STATE_COUNTDOWN:
        m_timer = m_holder->GetParams()->timer;
        break;
    case STATE_PREDICTING:
        m_model->CreateModel(0, 0);
        m_model->SetupMotion(0);
        m_model->RequestMotion(0);
        UpdateModelMatrix();
        {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
            m_particleCtrl->PlayRefExternal(-1);
        }
        AudioManager::Instance()->Play(SE_Z1049_LASER1, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        AudioManager::Instance()->Play(SE_Z1050_LASER2, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    case STATE_FIRING: {
        m_model->CreateModel(1, 0);
        m_model->SetupMotion(1);
        m_model->RequestMotion(1);

        float halfLength = 0.5f * s_beamLength;
        Vector3 offset(0.0f, halfLength, 0.0f);
        Angle3 rotation(ToRadians(90.0f), 0.0f, 0.0f);

        m_colli = CharaColliManagerSingleton::Instance()->CreateCylinder(
            m_charInfo, halfLength, s_beamRadius, 0x40000, CULLING_GROUP_EXPLOSION, 0, offset,
            rotation, ROTATE_ORDER_XYZ);
        SwitchManager::Instance()->SetState(m_comId, 1);
        SpawnBomb(&m_charInfo->m_position);
        UpdateModelMatrix();
        if (m_config->playsEffects) {
            m_particleCtrl = CreateGadgetParticleCtrl();

            WeakGadgetParticleCtrl weakParticleCtrl;
            weakParticleCtrl.ptr = m_particleCtrl;
            m_model->ForAllParts(GadgetUtility::AddPartToParticleCtrl, &weakParticleCtrl);
            m_particleCtrl->PlayRefExternal(-1);
        }
        CameraManager::Instance()->StartShake(0.3f, 1.24f, 10.0f, 0);
        AudioManager::Instance()->Play(SE_Z1051_LASER3, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        AudioManager::Instance()->Play(SE_Z1052_LASER4, &m_charInfo->m_position, 0,
                                       SE_OPTION_POSITION);
        break;
    }
    }

    m_state = state;
}

void CityLaser::UpdateModelMatrix() {
    Matrix34 matrix;

    matrix = g_identityMatrix;
    matrix.Translate(m_charInfo->m_position);
    m_model->SetMatrix(&matrix);
}

void CityLaser::DrawRange() {
    DrawDebugSphere(m_charInfo->m_position, m_holder->GetParams()->rangeLength,
                    g_defaultDebugColor);
    DrawDebugSphere(m_charInfo->m_position, 50.0f, ColorARGB(0xC0, 0xFF, 0xFF, 0));

    float halfLength = 0.5f * s_beamLength;
    Vector3 up(0.0f, halfLength, 0.0f);
    Angle3 rotation(ToRadians(90.0f), 0.0f, 0.0f);
    DrawDebugCylinder(m_charInfo->m_position + up, halfLength, s_beamRadius, rotation,
                      ColorARGB(0xC0, 0xFF, 0xFF, 0), ROTATE_ORDER_XYZ);

    halfLength = 0.5f * s_hitHeight;
    Vector3 hitUp(0.0f, halfLength, 0.0f);
    Angle3 hitRotation(ToRadians(90.0f), 0.0f, 0.0f);
    DrawDebugCylinder(m_charInfo->m_position + hitUp, halfLength, s_hitRadius, hitRotation,
                      ColorARGB(0x80, 0, 0, 0xFF), ROTATE_ORDER_XYZ);
}

CityLaserHolder::CityLaserHolder(Task *parent, SetAdapter *owner) : Gadget(parent, owner) {
    m_name = s_name;
    CopyFromOwner(owner);
}

CityLaserHolder::~CityLaserHolder() {}

void CityLaserHolder::Initialize() {
    RequestResource("CITYLASER.BIN", REQUEST_BIN);
}

void CityLaserHolder::Finalize() {}

void CityLaserHolder::Create(SetAdapter *owner) {
    CityLaserHolder *holder =
        new CityLaserHolder(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);

    holder->CreateLaser(owner);
}

void CityLaserHolder::UpdateBody(float dt) {
    if (m_laser) {
        m_laser->Update(dt);
        if (m_laser->m_state == CityLaser::STATE_FINISHED) {
            Deactivate();
            Finish();
        }
    }
}

void CityLaserHolder::ResetFromOwner(SetAdapter *owner) {
    CityLaserParams previous = m_params;

    CopyFromOwner(owner);
    if (previous.mode != m_params.mode) {
        CreateLaser(owner);
    }
    if (m_laser) {
        m_laser->ReadOwner(owner);
    }
}

void CityLaserHolder::CreateLaser(SetAdapter *owner) {
    m_laser = boost::shared_ptr<CityLaser>(new CityLaser(this, owner));
}

void CityLaserHolder::CopyFromOwner(SetAdapter *owner) {
    owner->GetParams(&m_params, sizeof(m_params));
    m_params.rangeLength = MetersToUnits(m_params.rangeLength);
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "0:NORMAL 1:RENDITION", 0, 0, 1, 0.0f, 0.0f, 0.0f, GetParamName, 0},
    {PARAM_SINGLE, "RANGE_LENGTH (m)", 0, 0, 0, 20.0f, 0.1f, 200.0f, GetParamName, 0},
    {PARAM_SINGLE, "TIMER (sec)", 0, 0, 0, 2.0f, 0.0f, 20.0f, GetParamName, 0},
    {PARAM_END},
};

GadgetTypeInfo g_cityLaserHolderGadgetTypeInfo = {
    "CityLaser",
    CityLaserHolder::Initialize,
    CityLaserHolder::Finalize,
    CityLaserHolder::Create,
    0,
    0,
    0x3EA,
    1,
    0,
    10,
    s_paramInfo,
};
