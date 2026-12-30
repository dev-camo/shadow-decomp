/* Game/PlayerEffect.cpp (file name from the type names of its classes,
 * "@unnamed@PlayerEffect_cpp@::RangeEffect" and the others): Player::Effect, the implementation
 * object that it owns and the effect tasks that the implementation creates. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). The names of the
 * task classes come from RTTI and StopElectric's from a text of the North American Xbox release
 * (see the header). The other names are inferred from their use. */
#include "Game/PlayerEffect.h"
#include "Game/CharacterFile.h"
#include "Game/CommonEffectId.h"
#include "Game/GroundRecord.h"
#include "Game/PlayerJingle.h"
#include "Game/CameraModeUser.h"
#include "Game/KeyFrameCamera.h"
#include "Game/CameraUtility.h"
#include "Game/EffectElement.h"
#include "Game/EffectLauncher.h"
#include "Game/EffectManagerPJS.h"
#include "Game/StageCameraSystem.h"
#include "Game/CameraRequest.h"
#include "Game/KeyFrameMotion.h"
#include "Game/PJSCameraIds.h"
#include "Game/Player.h"
#include "Game/PlayerBarrier.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerShadowElectric.h"
#include "Game/PlayerShadowSuper.h"
#include "Game/SetClumpWorld.h"
#include "Game/AngleConversion.h"
#include "Game/SoundBase.h"
#include "Game/TestEffBelt.h"
#include "Game/ToRwMatrix.h"
#include "Game/EffectFileData.h"
#include "Game/EffectScreenParamsRW3.h"
#include "Game/GameState.h"
#include "Game/CharacterResourceManager.h"
#include "Game/VibrationRequest.h"
#include "Game/StageStatus.h"
#include "Game/ResourceManager.h"
#include "Game/AudioLoopHandle.h"
#include "Game/AudioManager.h"
#include "Game/MotionBinding.h"
#include "Game/ClumpUtility.h"
#include "Game/Random.h"
#include "Game/UpdateClumpUVAnim.h"
#include "Game/CharacterTable.h"
#include "Game/Geometry.h"
#include "Game/LandManager.h"
#include "Game/ClumpAttribute.h"
#include "Game/SoundId.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "layout_check.h"
#include <cstdio>
#include <cstdlib>

using Effect::PJS::EffectManagerPJS;
using Effect::System::EffectElement;
using PJSCamera::CreateExternalCameraRequest;
using PJSCamera::ReleaseExternalCameraRequest;
using Player::PlayerBase;
using Player::PlayerMotion;
using Player::PlayerMotionNode;
using SonicteamUSA::System::Camera::CameraAdjustParam;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeParam;
using SonicteamUSA::System::Camera::CameraModeUser;
using SonicteamUSA::System::Camera::CameraRequest;
using SonicteamUSA::System::Camera::CreateCameraModeUser;
using SonicteamUSA::System::Camera::DiagonalToViewAngles;

namespace {

/* The camera motion of CameraDemo, by its CameraDemoType. No type selects the third. */
const int s_cameraDemoMotions[3] = {ShadowFile::CAM_CB_CAMERA1_SNB, ShadowFile::CAM_CC_CAMERA1_SNB,
                                    ShadowFile::CAM_CC_CAMERA1_SNB};
/* The nodes at which Jet's models stand. The last one is not used, because Jet creates only three
 * models. */
const PlayerMotion::Node s_jetNodes[4] = {
    PlayerMotion::NODE_RIGHT_TOE, PlayerMotion::NODE_RIGHT_FOOT, PlayerMotion::NODE_LEFT_TOE,
    PlayerMotion::NODE_LEFT_FOOT};
/* The defaults that ResetPlayerGroundEffect restores in s_effects. */
const GroundEffect s_defaultEffects[16] = {
    {COMMON_EFFECT_STEP_ROCK, COMMON_EFFECT_JET_CONCRETE, -1, SE_Z0004_FOOTSTEP_A},
    {-1, -1, -1, SE_Z0005_FOOTSTEP_B},
    {-1, -1, -1, SE_Z0006_FOOTSTEP_C},
    {COMMON_EFFECT_STEP_GRASS, COMMON_EFFECT_JET_GRASS, -1, SE_Z0007_FOOTSTEP_D},
    {COMMON_EFFECT_STEP_SAND, COMMON_EFFECT_JET_SAND, -1, SE_Z0008_FOOTSTEP_E},
    {COMMON_EFFECT_STEP_SAND, COMMON_EFFECT_JET_SAND, -1, SE_Z0009_FOOTSTEP_F},
    {COMMON_EFFECT_STEP_ROCK, COMMON_EFFECT_JET_ROCK, -1, SE_Z0010_FOOTSTEP_G},
    {-1, -1, -1, SE_Z0011_FOOTSTEP_H},
    {-1, -1, -1, SE_Z0012_FOOTSTEP_I},
    {COMMON_EFFECT_STEP_BK, COMMON_EFFECT_JET_BK, -1, SE_Z0013_FOOTSTEP_J},
    {COMMON_EFFECT_STEP_WATER, COMMON_EFFECT_JET_WATER, -1, SE_Z0014_FOOTSTEP_K},
    {-1, COMMON_EFFECT_JET_WIRE, -1, SE_Z0015_FOOTSTEP_L},
    {-1, COMMON_EFFECT_JET_TRON, -1, SE_Z0016_FOOTSTEP_M},
    {-1, -1, -1, SE_Z0017_FOOTSTEP_N},
    {-1, -1, -1, SE_Z0018_FOOTSTEP_O},
    {-1, -1, -1, -1},
};

/* RangeEffect's three effects: the node at which each stands and its effect (name inferred). */
struct RangeEffectParams {
    /* 0x0 */ PlayerMotion::Node node;
    /* 0x4 */ int effectId;
};
CHECK_SIZEOF(RangeEffectParams, 0x8);
const RangeEffectParams s_rangeEffects[3] = {
    {PlayerMotion::NODE_LEFT_HAND_MODEL, COMMON_EFFECT_PUNCH_EFF},
    {PlayerMotion::NODE_RIGHT_HAND_MODEL, COMMON_EFFECT_PUNCH_EFF},
    {PlayerMotion::NODE_RIGHT_FOOT, COMMON_EFFECT_KICK_EFF}};

/* The table that the effects use, indexed by the kind of ground in the player's m_ground. */
GroundEffect s_effects[16] = {
    {COMMON_EFFECT_STEP_ROCK, COMMON_EFFECT_JET_CONCRETE, -1, SE_Z0004_FOOTSTEP_A},
    {-1, -1, -1, SE_Z0005_FOOTSTEP_B},
    {-1, -1, -1, SE_Z0006_FOOTSTEP_C},
    {COMMON_EFFECT_STEP_GRASS, COMMON_EFFECT_JET_GRASS, -1, SE_Z0007_FOOTSTEP_D},
    {COMMON_EFFECT_STEP_SAND, COMMON_EFFECT_JET_SAND, -1, SE_Z0008_FOOTSTEP_E},
    {COMMON_EFFECT_STEP_SAND, COMMON_EFFECT_JET_SAND, -1, SE_Z0009_FOOTSTEP_F},
    {COMMON_EFFECT_STEP_ROCK, COMMON_EFFECT_JET_ROCK, -1, SE_Z0010_FOOTSTEP_G},
    {-1, -1, -1, SE_Z0011_FOOTSTEP_H},
    {-1, -1, -1, SE_Z0012_FOOTSTEP_I},
    {COMMON_EFFECT_STEP_BK, COMMON_EFFECT_JET_BK, -1, SE_Z0013_FOOTSTEP_J},
    {COMMON_EFFECT_STEP_WATER, COMMON_EFFECT_JET_WATER, -1, SE_Z0014_FOOTSTEP_K},
    {-1, COMMON_EFFECT_JET_WIRE, -1, SE_Z0015_FOOTSTEP_L},
    {-1, COMMON_EFFECT_JET_TRON, -1, SE_Z0016_FOOTSTEP_M},
    {-1, -1, -1, SE_Z0017_FOOTSTEP_N},
    {-1, -1, -1, SE_Z0018_FOOTSTEP_O},
    {-1, -1, -1, -1},
};

/* The effects of s_rangeEffects. Each one follows its node as long as Show is called for it in
 * every frame. */
class RangeEffect : public Task {
  public:
    struct Entry {
        /* 0x0 */ boost::weak_ptr<EffectElement> m_effect;
        /* 0x8 */ bool m_active;
    };

    RangeEffect(Task *parent, const boost::shared_ptr<PlayerBase> &player, RangeEffect **slot);
    virtual ~RangeEffect();
    virtual void Update(float dt);

    void Show(const int *index);
    void UpdateEffect(int index);

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ RangeEffect **m_slot;
    /* 0x34 */ Entry m_entries[3];
};
CHECK_SIZEOF(RangeEffect, 0x58);

/* The effect that follows the player's feet while the status bits OnGround and FastRun are set: the
 * footmark effect of the ground. */
class Footmark : public Task {
  public:
    Footmark(Task *parent, const boost::shared_ptr<PlayerBase> &player, Footmark **slot);
    virtual ~Footmark();
    virtual void Update(float dt);

    int GetEffectId();

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ Footmark **m_slot;
    /* 0x34 */ boost::weak_ptr<EffectElement> m_effect;
};
CHECK_SIZEOF(Footmark, 0x40);

/* The slow motion of the status bit Slow, with inverted colours and a blur. It takes 2000 a second
 * off the hero gauge. m_level goes from 0 to 1 and back in half a second each. */
class Slow : public Task {
  public:
    Slow(Task *parent, const boost::shared_ptr<PlayerBase> &player, Slow **slot);
    virtual ~Slow();
    virtual void Update(float dt);

    void UpdateBlur();

    /* Lets the effect fade out. Matching workaround: an inferred inline member (name inferred).
     * EffectImpl::StopSlow, which uses it, stays a call in this file (USA (GUPE8P) 0x800A29F4), as
     * the compiler leaves a function of this size only if it contains a call that could be expanded
     * as well. Revisit when a release with a copy turns up. */
    void End() {
        m_ending = true;
    }

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ Slow **m_slot;
    /* 0x34 */ bool m_ending;
    /* 0x38 */ float m_level;
};
CHECK_SIZEOF(Slow, 0x40);

/* What an awakening of one type has (names inferred). The effects and the sound are ids. */
struct AwakeParams {
    /* 0x00 */ Player::PlayerStatus::Bit status;
    /* 0x04 */ int startEffect;
    /* 0x08 */ int activeEffect;
    /* 0x0C */ int startSound;
    /* 0x10 */ PlayerJingle jingle;
    /* 0x14 */ HeroDarkGauges::Kind drainedGauge;
    /* 0x18 */ HeroDarkGauges::Kind lockedGauge;
    /* 0x1C */ const char *modelName;
};
CHECK_SIZEOF(AwakeParams, 0x20);

/* The awakening of a full gauge: the player is invincible, has unlimited bullets and has a second
 * model over its own (EFFSHADOWEVIL.DFF or EFFSHADOWHERO.DFF), which the player's motion moves. It
 * takes 1500 a second off the gauge, except during Chaos Blast, Chaos Control and Slow, and ends
 * when the gauge is empty or its status bit is cleared. */
class Awake : public Task {
  public:
    /* The index in s_awakeParams (names inferred). */
    enum Type { TYPE_DARK = 0, TYPE_HERO = 1 };

    /* Names inferred. */
    enum State {
        STATE_START = 0,      /* the first 1.5 seconds, with the start effect */
        STATE_FADE_IN = 100,  /* the model appears */
        STATE_ON = 101,       /* until the status bit is cleared */
        STATE_WAIT_END = 500, /* until Chaos Blast, Chaos Control and Slow are over */
        STATE_FADE_OUT = 501  /* the model disappears */
    };

    Awake(Task *parent, const boost::shared_ptr<PlayerBase> &player, Awake **slot, int type);
    virtual ~Awake();
    virtual void Update(float dt);

    void Hide();
    void Show();
    void AddToWorld();
    void RemoveFromWorld();

    /* Begins the end of the effect and gives up the owner's pointer (name inferred). */
    void End() {
        if (m_state < STATE_WAIT_END) {
            m_state = STATE_WAIT_END;
        }
        if (m_slot != 0) {
            *m_slot = 0;
        }
        m_slot = 0;
    }

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ MotionBinding *m_motionBinding;
    /* 0x34 */ Awake **m_slot;
    /* 0x38 */ float m_level;
    /* 0x3C */ int m_state;
    /* 0x40 */ int m_type;
    /* 0x44 */ float m_time;
    /* 0x48 */ bool m_hidden;
};
CHECK_SIZEOF(Awake, 0x50);

/* The sound of grinding. */
class Grind : public Task {
  public:
    Grind(Task *parent, const boost::shared_ptr<PlayerBase> &player, Grind **slot);
    virtual ~Grind();
    virtual void Update(float dt);

    void End();
    void SetPlaying(bool playing);
    void Play();

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ Grind **m_slot;
    /* 0x34 */ bool m_playing;
    /* 0x38 */ AudioLoopHandle m_sound;
};
CHECK_SIZEOF(Grind, 0x58);

/* The jets at the player's feet: copies of the model SHADOW_FOOTEFF_R.DFF at the nodes s_jetNodes,
 * which turn and fade in and out. */
class Jet : public Task {
  public:
    /* Names inferred. */
    enum State {
        STATE_START = 0,
        STATE_FADE_IN = 1,
        STATE_ON = 100,
        STATE_STOP = 500, /* stops the sound */
        STATE_FADE_OUT = 501
    };

    Jet(Task *parent, const boost::shared_ptr<PlayerBase> &player, Jet **slot, bool hasSound);
    virtual ~Jet();
    virtual void Update(float dt);

    void UpdateModels();
    void UpdateVisibility();

    /* Begin the effect again while it is ending, and begin its end. Matching workaround: two
     * inferred inline members (names inferred), like Slow::End: EffectImpl's StartRunJet and
     * StartAirJet (USA (GUPE8P) 0x800A2CD0 and 0x800A2D1C), StopRunJet and StopAirJet (0x800A2CA8
     * and 0x800A2CF4) stay calls, too. Revisit when a release with copies turns up. */
    void Restart() {
        if (m_state > STATE_ON) {
            m_state = STATE_START;
        }
    }

    void End() {
        if (m_state < STATE_STOP) {
            m_state = STATE_STOP;
        }
    }

    /* Matching workaround: infer separate inline Hide and Show methods, like the two out-of-line
     * visibility methods on Awake. In UpdateVisibility the hide loop copies its zeroed counter to
     * the clump offset. Writing both loops directly loads a second zero. Revisit if a direct form
     * reproduces both loops or the original methods are found. */
    void Hide() {
        if (m_hidden) {
            return;
        }

        m_hidden = true;
        for (int i = 0; i < 4; i++) {
            if (m_clumps[i] != 0) {
                objRpClumpForAllAtomicsToHide(m_clumps[i]);
            }
        }
    }

    void Show() {
        if (!m_hidden) {
            return;
        }

        m_hidden = false;
        for (int i = 0; i < 4; i++) {
            if (m_clumps[i] != 0) {
                objRpClumpForAllAtomicsToRender(m_clumps[i]);
            }
        }
    }

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ Jet **m_slot;
    /* 0x34 */ int m_state;
    /* 0x38 */ bool m_hidden;
    /* 0x39 */ bool m_hasSound;
    /* 0x3C */ AudioLoopHandle m_sound;
    /* 0x58 */ float m_level;
    /* 0x5C */ RpClump *m_clumps[4];
    /* 0x6C */ RwFrame *m_frames[4];
    /* 0x7C */ float m_angles[4];
};
CHECK_SIZEOF(Jet, 0x90);

/* The belt that follows the player, and the effect in the slot EFFECT_SLOT_BELT. */
class Belt : public Task {
  public:
    Belt(Task *parent, const boost::shared_ptr<PlayerBase> &player, float width);
    virtual ~Belt();
    virtual void Update(float dt);

    void Stop() {
        if (m_belt != 0) {
            m_belt->Stop();
            m_belt = 0;
        }
    }

    /* 0x28 */ Test::EffBelt *m_belt;
    /* 0x2C */ boost::shared_ptr<PlayerBase> m_player;
};
CHECK_SIZEOF(Belt, 0x38);

/* The camera work of Chaos Blast and Chaos Control, a motion of the camera around the player. When
 * the motion of Chaos Control has ended, the camera looks at the player's front instead. */
class CameraDemo : public Task {
  public:
    CameraDemo(Task *parent, const boost::shared_ptr<PlayerBase> &player, int type);
    virtual ~CameraDemo();
    virtual void Update(float dt);

    void UpdateCamera();
    void OnSwitchOn(CameraModeUser::SwitchEventArgs &args);
    void OnUpdate(CameraModeUser::UpdateEventArgs &args);
    void Start();
    void CreateCameraMode();
    void StartChaosBlastCamera();
    void StartChaosControlCamera();
    void StartLookFront();

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ int m_type; /* a Player::Effect::CameraDemoType */
    /* 0x34 */ KeyFrameMotion *m_motion;
    /* 0x38 */ float m_frame;
    /* 0x3C */ float m_speed;
    /* 0x40 */ int m_state; /* 0 while the camera's motion plays, then 1 */
    /* 0x44 */ boost::weak_ptr<PJSCamera::ExternalCameraRequest> m_request;
    /* 0x4C */ boost::shared_ptr<CameraModeUser> m_cameraMode;
};
CHECK_SIZEOF(CameraDemo, 0x58);

} // namespace

namespace Player {

class EffectImpl {
  public:
    EffectImpl(const boost::shared_ptr<PlayerBase> &player);
    ~EffectImpl();

    void CreateTasks(Effect *effect);
    Task *StartCameraDemo(Effect *effect, int type);
    void StartBelt(Effect *effect, float width);
    void StopBelt();
    void StartAirJet(Effect *effect);
    void StopAirJet();
    void StartRunJet(Effect *effect);
    void StopRunJet();
    void StartGrind(Effect *effect);
    void StopGrind();
    void SetGrindPlaying(bool playing);
    void StartDarkAwake(Effect *effect);
    void StartHeroAwake(Effect *effect);
    void StartChaosControl();
    void StopChaosControl();
    void StartSlow(Effect *effect);
    void StopSlow();
    void PlayStepEffect(int attribute);
    void CreateContactEffect(int kind, const Vector3 *position, const Vector3 *normal);
    void ShowRangeEffect(const int *index);

    void StartSuper(Effect *effect) {
        if (m_super == 0) {
            new Shadow::Super(effect, m_player, &m_super);
        }
    }
    void StopSuper() {
        if (m_super != 0) {
            m_super->End();
        }
    }
    void StartElectric(Effect *effect) {
        if (m_electric == 0) {
            new Shadow::Electric(effect, m_player, &m_electric);
        }
        m_electricCount++;
    }
    void StopElectric() {
        m_electricCount--;
        if (m_electricCount < 0) {
            m_electricCount = 0;
        }
        if (m_electricCount == 0) {
            if (m_electric != 0) {
                m_electric->End();
            }
        }
    }
    void StartItemEffect(ItemKind item) {
        if (m_barrier != 0) {
            switch (item) {
            case ITEM_BARRIER:
            case ITEM_HEAT_BARRIER:
            case ITEM_MAGNET_BARRIER:
            case ITEM_UNBEATEN:
                m_barrier->HandleItem(item);
                break;
            }
        }
    }
    void ClearBarrier() {
        if (m_barrier != 0) {
            m_barrier->ClearBarrier();
        }
    }
    void ClearBarrierImmediate() {
        if (m_barrier != 0) {
            m_barrier->ClearBarrierImmediate();
        }
    }

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ Belt *m_belt;
    /* 0x0C */ Jet *m_airJet;
    /* 0x10 */ Jet *m_runJet;
    /* 0x14 */ Grind *m_grind;
    /* 0x18 */ Awake *m_awake;
    /* 0x1C */ Shadow::Super *m_super;
    /* 0x20 */ int m_electricCount;
    /* 0x24 */ Shadow::Electric *m_electric;
    /* 0x28 */ boost::weak_ptr<EffectElement> m_chaosControlEffect;
    /* 0x30 */ Slow *m_slow;
    /* 0x34 */ Footmark *m_footmark;
    /* 0x38 */ RangeEffect *m_rangeEffect;
    /* 0x3C */ Barrier *m_barrier;
};
CHECK_SIZEOF(EffectImpl, 0x40);

} // namespace Player

using Player::EffectImpl;

namespace {

CameraDemo::CameraDemo(Task *parent, const boost::shared_ptr<PlayerBase> &player, int type)
    : Task(parent), m_player(player), m_type(type) {
    m_name = "CameraDemo";
    m_motion = 0;
    ResourceManager *resources = ResourceManager::Instance();
    m_motion =
        resources->GetCameraMotion(CharacterResourceManagerSingleton::Instance()->GetResourceKey(
                                       CharacterResourceManager::KIND_SHADOW),
                                   s_cameraDemoMotions[m_type]);
    Start();
    m_player->SetIgnoreCameraTranparent(m_player->GetUserID(), 1);
}

CameraDemo::~CameraDemo() {
    ReleaseExternalCameraRequest(m_request);
    g_gameState.currentStage.SetCameraDemoActive(0);
    m_player->SetIgnoreCameraTranparent(m_player->GetUserID(), 0);
}

void CameraDemo::Update(float dt) {
    m_speed = 60.0f * dt * m_player->GetFrameTime()->scale;
    switch (m_state) {
    case 0:
        if (AdvanceMotionFrame(m_motion, &m_frame, &m_speed) != 0) {
            if (m_type == Player::Effect::CAMERA_DEMO_CHAOS_CONTROL) {
                StartLookFront();
                m_state++;
            } else {
                Finish();
            }
        }
        break;
    }
    if (!m_player->m_status.Test(Player::PlayerStatus::ChaosBlast) &&
        !m_player->m_status.Test(Player::PlayerStatus::ChaosControl)) {
        Finish();
    }
}

void CameraDemo::UpdateCamera() {
    if (m_motion != 0) {
        Matrix34 matrix = Matrix34::Translation(m_player->m_position);
        matrix *= m_player->m_normalMatrix;
        matrix.RotateY(m_player->m_rotation.y);
        matrix.RotateX(m_player->m_rotation.x);
        matrix.RotateZ(m_player->m_rotation.z);
        matrix.Translate(0.0f, -m_player->m_radius, 0.0f);
        ApplyCameraMotionToMode(m_cameraMode, m_motion, m_frame, &matrix);
    }
}

void CameraDemo::OnSwitchOn(CameraModeUser::SwitchEventArgs &) {
    UpdateCamera();
}

void CameraDemo::OnUpdate(CameraModeUser::UpdateEventArgs &) {
    UpdateCamera();
}

void CameraDemo::Start() {
    m_frame = 0.0f;
    m_state = 0;
    switch (m_type) {
    case Player::Effect::CAMERA_DEMO_CHAOS_BLAST:
        StartChaosBlastCamera();
        break;
    case Player::Effect::CAMERA_DEMO_CHAOS_CONTROL:
        StartChaosControlCamera();
        break;
    }
    g_gameState.currentStage.SetCameraDemoActive(1);
}

void CameraDemo::CreateCameraMode() {
    m_cameraMode = CreateCameraModeUser(0, 0);
    if (m_cameraMode.get() != 0) {
        m_cameraMode->m_switchOnCallback =
            CameraSwitchCallback(boost::bind(&CameraDemo::OnSwitchOn, this, _1));
        m_cameraMode->m_updateCallback =
            CameraUpdateCallback(boost::bind(&CameraDemo::OnUpdate, this, _1));
    }
    if (m_motion != 0) {
        m_frame = m_motion->startFrame;
    }
}

void CameraDemo::StartChaosBlastCamera() {
    CreateCameraMode();
    CameraAdjustParam params(0.25f, 0.0f);
    m_request = CreateExternalCameraRequest(m_cameraMode, 0, PJSCamera::Adjust::None, 0,
                                            PJSCamera::Adjust::LinerWorld, &params,
                                            CameraRequest::FLAG_RESET_START);
}

void CameraDemo::StartChaosControlCamera() {
    CreateCameraMode();
    m_request = CreateExternalCameraRequest(m_cameraMode, 0, PJSCamera::Adjust::None, 0,
                                            PJSCamera::Adjust::Void, 0, 0);
}

void CameraDemo::StartLookFront() {
    ReleaseExternalCameraRequest(m_request);
    g_gameState.currentStage.SetCameraDemoActive(0);
    /* 140 degrees is the diagonal view angle of the camera (DiagonalToViewAngles). The six floats
     * are explained at LookFrontImpl. */
    CameraModeParam params;
    params.SetViewAngles(DiagonalToViewAngles(DegreesToRadians(140.0f)));
    params.m_float[0] = 200.0f;
    params.m_float[1] = 15.0f;
    params.m_float[2] = 10.0f;
    params.m_float[3] = 360.0f;
    params.m_float[4] = 60.0f;
    params.m_float[5] = 180.0f;
    CameraAdjustParam adjustParams(1.0f, 2.0f);
    CameraAdjustParam returnAdjustParams(0.0f, 0.5f);
    boost::shared_ptr<CameraMode> mode =
        SonicteamUSA::System::Camera::CreateCameraMode(PJSCamera::Mode::LookFront, &params, 0);
    m_request = CreateExternalCameraRequest(mode, 0, PJSCamera::Adjust::LinerLocal, &adjustParams,
                                            PJSCamera::Adjust::OnlyAov, &returnAdjustParams, 0);
}

Belt::Belt(Task *parent, const boost::shared_ptr<PlayerBase> &player, float width)
    : Task(parent), m_player(player) {
    m_name = "Belt";
    const CharacterRecord *character = &g_characterTable[m_player->GetCharacter()];
    /* 0x3C is the belt's ring capacity: 60 slots, keeping at most 59 points (see Test::EffBelt). */
    m_belt =
        new Test::EffBelt(m_player, 0x3C, width,
                          ColorARGB(character->beltRed, character->beltGreen, character->beltBlue));

    PlayerMotion *motion = m_player->m_motion;
    if (motion != 0) {
        boost::weak_ptr<EffectElement> &effect = motion->m_effects[PlayerMotion::EFFECT_SLOT_BELT];
        if (!effect.expired()) {
            effect.lock()->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        }
        effect = m_player->m_effect->LaunchEffectFollowingNode(PlayerMotion::NODE_EFFECT,
                                                               character->beltEffectId);
        if (m_player->IsHidden()) {
            boost::shared_ptr<EffectElement> element = effect.lock();
            if (element.get() != 0) {
                element->SetFlags(Effect::System::ELEMENT_HIDDEN);
            }
        }
    }
}

Belt::~Belt() {
    if (m_belt != 0) {
        m_belt->Finish();
    }
    PlayerMotion *motion = m_player->m_motion;
    if (motion != 0) {
        boost::weak_ptr<EffectElement> &effect = motion->m_effects[PlayerMotion::EFFECT_SLOT_BELT];
        if (!effect.expired()) {
            effect.lock()->SetFlags(Effect::System::ELEMENT_STOP_REQUESTED);
        }
    }
}

void Belt::Update(float) {
    if (m_belt == 0 || !m_belt->IsAlive()) {
        Finish();
    } else {
        m_belt->AddPoint(m_player->m_position);
    }
}

Jet::Jet(Task *parent, const boost::shared_ptr<PlayerBase> &player, Jet **slot, bool hasSound)
    : Task(parent), m_player(player), m_slot(slot), m_hasSound(hasSound) {
    m_name = "Jet";
    if (m_slot != 0) {
        *m_slot = this;
    }
    m_state = STATE_START;
    m_hidden = false;
    m_level = 0.0f;

    ResourceManager *resources = ResourceManager::Instance();
    LandManager *worlds = LandManager::Instance();
    int key = CharacterResourceManagerSingleton::Instance()->GetResourceKey(
        CharacterResourceManager::KIND_SHADOW);
    m_clumps[0] = static_cast<RpClump *>(resources->GetData(key, "SHADOW_FOOTEFF_R.DFF"));
    m_clumps[1] = 0;
    m_clumps[2] = 0;
    m_clumps[3] = 0;
    if (m_clumps[0] != 0) {
        m_clumps[1] = RpClumpClone(m_clumps[0]);
        m_clumps[2] = RpClumpClone(m_clumps[0]);
        m_clumps[0] = RpClumpClone(m_clumps[0]);
    }
    for (int i = 0; i < 4; i++) {
        if (m_clumps[i] != 0) {
            WorldIndex index = GetWorldIndex(GetClumpWorldParm(m_clumps[i]));
            SetClumpWorld(worlds->GetWorld(index), m_clumps[i]);
            m_frames[i] = RwFrameGetRoot(static_cast<RwFrame *>(m_clumps[i]->object.parent));
        }
        m_angles[i] = 0.0f;
    }
}

Jet::~Jet() {
    if (m_slot != 0) {
        *m_slot = 0;
    }
    for (int i = 0; i < 4; i++) {
        if (m_clumps[i] != 0) {
            RpWorld *world = RpClumpGetWorld(m_clumps[i]);
            if (world != 0) {
                RpWorldRemoveClump(world, m_clumps[i]);
            }
            RpClumpDestroy(m_clumps[i]);
        }
    }
    m_sound.Stop();
}

void Jet::Update(float) {
    float speed = m_player->GetFrameTime()->time;
    switch (m_state) {
    case STATE_START:
        m_sound.Stop();
        if (m_hasSound) {
            m_sound = m_player->m_sound->PlayLoopSound(6, this);
        }
        m_state++;
        break;
    case STATE_FADE_IN:
        m_level += 15.0f * speed;
        if (m_level >= 1.0f) {
            m_level = 1.0f;
            m_state = STATE_ON;
        }
        break;
    case STATE_ON:
        break;
    case STATE_STOP:
        m_sound.Stop();
        m_state++;
    case STATE_FADE_OUT:
        m_level -= 4.0f * speed;
        if (m_level <= 0.0f) {
            m_level = 0.0f;
            Finish();
            if (m_slot != 0) {
                *m_slot = 0;
            }
            m_slot = 0;
        }
        break;
    }
    UpdateModels();
    UpdateVisibility();
}

void Jet::UpdateModels() {
    for (int i = 0; i < 4; i++) {
        if (m_clumps[i] != 0) {
            RwRGBAReal color;
            color.alpha = m_level;
            color.red = -1.0f;
            color.green = -1.0f;
            color.blue = -1.0f;
            objRpClumpForAllMaterialsToChangeMaterialColor(m_clumps[i], &color);
            m_angles[i] += RandomRange(DegreesToRadians(40.0f), DegreesToRadians(50.0f));
            /* The matrix of the node is not checked; the original does not check it either. */
            PlayerMotionNode *node = m_player->m_motion->GetNode(s_jetNodes[i]);
            RwMatrix &matrix = m_frames[i]->modelling;
            matrix = ToRwMatrix(*node->matrix * Matrix34::RotationY(m_angles[i]));
            RwFrameUpdateObjects(m_frames[i]);
        }
    }
}

void Jet::UpdateVisibility() {
    if (m_player->IsHidden()) {
        Hide();
    } else {
        Show();
    }
}

Grind::Grind(Task *parent, const boost::shared_ptr<PlayerBase> &player, Grind **slot)
    : Task(parent), m_player(player), m_slot(slot) {
    m_name = "Grind";
    if (m_slot != 0) {
        *m_slot = this;
    }
    m_playing = false;
    Play();
}

Grind::~Grind() {
    if (m_slot != 0) {
        *m_slot = 0;
    }
    if (m_playing) {
        m_sound.Stop();
        m_playing = false;
    }
}

void Grind::Update(float) {}

void Grind::End() {
    if (m_playing) {
        m_sound.Stop();
        m_playing = false;
    }
    Finish();
}

void Grind::SetPlaying(bool playing) {
    if (playing) {
        Play();
    } else if (m_playing) {
        m_sound.Stop();
        m_playing = false;
    }
}

void Grind::Play() {
    if (!m_playing) {
        /* In the stages 302 and 404 (STG0302 and STG0404 in the names of the game's files) the
         * sound of grinding is SE_Z0003_GRINDING2, started after SE_Z0002_GRINDLANDING2, instead of
         * the player's sound 0xB. */
        switch (g_gameState.currentStage.stageNumber) {
        case 302:
        case 404:
            AudioManager::Instance()->Play(SE_Z0002_GRINDLANDING2, 0, 0);
            m_sound = PlayLoop(SE_Z0003_GRINDING2, this);
            break;
        default:
            m_player->m_sound->PlaySound(0xA);
            m_sound = m_player->m_sound->PlayLoopSound(0xB, this);
            break;
        }
        Vibration::Start(0xA, m_player->GetUserID());
        m_playing = true;
    }
}

const AwakeParams s_awakeParams[2] = {
    {Player::PlayerStatus::DarkAwake, COMMON_EFFECT_AWAKENING_EVIL, COMMON_EFFECT_AWOKE_EVIL, 0x1A,
     PLAYER_JINGLE_AWAKE_DARK, HeroDarkGauges::DARK, HeroDarkGauges::HERO, "EFFSHADOWEVIL.DFF"},
    {Player::PlayerStatus::HeroAwake, COMMON_EFFECT_AWAKENING_GOOD, COMMON_EFFECT_AWOKE_GOOD, 0x19,
     PLAYER_JINGLE_AWAKE_HERO, HeroDarkGauges::HERO, HeroDarkGauges::DARK, "EFFSHADOWHERO.DFF"},
};

Awake::Awake(Task *parent, const boost::shared_ptr<PlayerBase> &player, Awake **slot, int type)
    : Task(parent), m_player(player), m_slot(slot), m_type(type) {
    m_name = "Awake";
    m_motionBinding = 0;
    m_hidden = false;
    _stMtnPlayWork *motionWork = 0;
    if (m_player->m_motion != 0) {
        motionWork = m_player->m_motion->GetPlayWork();
    }
    m_level = 0.0f;
    m_time = 0.0f;
    if (m_slot != 0) {
        *m_slot = this;
    }

    const AwakeParams *params = &s_awakeParams[m_type];
    ResourceManager *resources = ResourceManager::Instance();
    int key = CharacterResourceManagerSingleton::Instance()->GetResourceKey(
        CharacterResourceManager::KIND_SHADOW);
    RpClump *clump = static_cast<RpClump *>(resources->GetData(key, params->modelName));
    if (clump != 0 && motionWork != 0) {
        m_motionBinding = new MotionBinding(clump, motionWork);
    }

    m_player->SetInvincible(1);
    m_player->SetUnlimitedBullet(1);
    PlayerMotion *motion = m_player->m_motion;
    if (motion != 0) {
        boost::weak_ptr<EffectElement> &effect = motion->m_effects[PlayerMotion::EFFECT_SLOT_AWAKE];
        if (!effect.expired()) {
            effect.lock()->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        }
        effect = m_player->m_effect->LaunchEffectFollowingNode(PlayerMotion::NODE_PLAYER,
                                                               params->startEffect);
        if (m_player->IsHidden()) {
            Hide();
        }
    }
    m_player->m_status.Set(params->status);
    m_player->m_sound->PlaySound(params->startSound);
    PlayPlayerJingle(params->jingle);
    StageStatus::Instance()->m_gauges.Lock(params->lockedGauge);
    Vibration::StartTimed(8, 2.0f, m_player->GetUserID());
    m_state = STATE_START;
}

Awake::~Awake() {
    m_player->SetInvincible(0);
    m_player->SetUnlimitedBullet(0);
    PlayerMotion *motion = m_player->m_motion;
    if (motion != 0) {
        boost::weak_ptr<EffectElement> &effect = motion->m_effects[PlayerMotion::EFFECT_SLOT_AWAKE];
        if (!effect.expired()) {
            effect.lock()->SetFlags(Effect::System::ELEMENT_STOP_REQUESTED);
        }
    }
    const AwakeParams *params = &s_awakeParams[m_type];
    StopPlayerJingle(params->jingle);
    StageStatus::Instance()->m_gauges.Unlock(params->lockedGauge);
    RemoveFromWorld();
    if (m_motionBinding != 0) {
        delete m_motionBinding;
    }
    if (m_slot != 0) {
        *m_slot = 0;
    }
}

void Awake::Update(float) {
    const AwakeParams *params = &s_awakeParams[m_type];
    float speed = m_player->GetFrameTime()->time;
    StageStatus *stageStatus = StageStatus::Instance();
    if (!m_player->m_status.Test(Player::PlayerStatus::ChaosBlast) &&
        !m_player->m_status.Test(Player::PlayerStatus::ChaosControl) &&
        !m_player->m_status.Test(Player::PlayerStatus::Slow)) {
        stageStatus->m_gauges.Add(params->drainedGauge, -1500.0f * speed);
    }
    if (stageStatus->m_gauges.m_states[params->drainedGauge].value <= 0.0f) {
        m_player->m_status.Reset(params->status);
    }
    if (!m_player->m_status.Test(params->status)) {
        if (m_state < STATE_WAIT_END) {
            m_state = STATE_WAIT_END;
        }
    }
    m_time += speed;
    switch (m_state) {
    case STATE_START:
        if (m_time >= 1.5f) {
            PlayerMotion *motion = m_player->m_motion;
            if (motion != 0) {
                boost::weak_ptr<EffectElement> &effect =
                    motion->m_effects[PlayerMotion::EFFECT_SLOT_AWAKE];
                if (!effect.expired()) {
                    effect.lock()->ClearFlags(Effect::System::ELEMENT_ACTIVE);
                }
                effect = m_player->m_effect->LaunchEffectFollowingNode(
                    PlayerMotion::NODE_PLAYER, s_awakeParams[m_type].activeEffect);
                m_hidden = true;
                Show();
            }
            AddToWorld();
            m_state = STATE_FADE_IN;
        }
        break;
    case STATE_FADE_IN:
        m_level += 4.0f * speed;
        if (m_level >= 1.0f) {
            m_level = 1.0f;
            m_state++;
        }
        break;
    case STATE_ON:
        break;
    case STATE_WAIT_END:
        if (!m_player->m_status.Test(Player::PlayerStatus::ChaosBlast) &&
            !m_player->m_status.Test(Player::PlayerStatus::ChaosControl) &&
            !m_player->m_status.Test(Player::PlayerStatus::Slow)) {
            m_state++;
        }
        break;
    case STATE_FADE_OUT:
        m_level -= 2.0f * speed;
        if (m_level <= 0.0f) {
            m_level = 0.0f;
            Finish();
        }
        break;
    }
    if (m_motionBinding != 0) {
        RwRGBAReal color;
        color.alpha = m_level;
        color.red = -1.0f;
        color.green = -1.0f;
        color.blue = -1.0f;
        objRpClumpForAllMaterialsToChangeMaterialColor(m_motionBinding->GetClump(), &color);
        UpdateClumpUVAnim(m_motionBinding->GetClump(), speed, -1.0f);
        m_motionBinding->Update();
    }
    if (m_player->IsHidden()) {
        Hide();
    } else {
        Show();
    }
}

void Awake::Hide() {
    if (!m_hidden) {
        m_hidden = true;
        if (m_motionBinding != 0 && m_motionBinding->GetClump() != 0) {
            objRpClumpForAllAtomicsToHide(m_motionBinding->GetClump());
        }
    }
}

void Awake::Show() {
    if (m_hidden) {
        m_hidden = false;
        if (m_motionBinding != 0 && m_motionBinding->GetClump() != 0) {
            objRpClumpForAllAtomicsToRender(m_motionBinding->GetClump());
        }
    }
}

void Awake::AddToWorld() {
    if (m_motionBinding != 0) {
        RpClump *clump = m_motionBinding->GetClump();
        RpWorld *world = LandManager::Instance()->GetWorld(GetWorldIndex(GetClumpWorldParm(clump)));
        if (world != 0) {
            SetClumpWorld(world, clump);
        }
    }
}

void Awake::RemoveFromWorld() {
    if (m_motionBinding != 0) {
        RpClump *clump = m_motionBinding->GetClump();
        RpWorld *world = RpClumpGetWorld(clump);
        if (world != 0) {
            RpWorldRemoveClump(world, clump);
        }
    }
}

Slow::Slow(Task *parent, const boost::shared_ptr<PlayerBase> &player, Slow **slot)
    : Task(parent), m_player(player), m_slot(slot) {
    m_name = "Slow";
    if (m_slot != 0) {
        *m_slot = this;
    }
    m_ending = false;
    m_level = 0.0f;
    m_player->m_status.Set(Player::PlayerStatus::Slow);
    g_gameState.currentStage.SetSlowMotionActive(1);
    Effect::RW3::ScreenColorParam parameters;
    parameters = EffectManagerPJS::Instance()->GetScreenColorParam();
    parameters.m_enable = true;
    parameters.m_inverse = true;
    EffectManagerPJS::Instance()->SetScreenColorParam(parameters);
}

Slow::~Slow() {
    m_player->m_status.Reset(Player::PlayerStatus::Slow);
    g_gameState.currentStage.SetSlowMotionActive(0);
    g_gameState.frameTime.character.scale = g_gameState.frameTime.characterTimeScale = 1.0f;
    StopPlayerJingle(PLAYER_JINGLE_CHAOS_CONTROL_SLOW);
    Effect::RW3::ScreenColorParam parameters;
    parameters = EffectManagerPJS::Instance()->GetScreenColorParam();
    parameters.m_enable = false;
    parameters.m_inverse = false;
    EffectManagerPJS::Instance()->SetScreenColorParam(parameters);
    if (m_slot != 0) {
        *m_slot = 0;
    }
}

void Slow::Update(float dt) {
    if (m_ending) {
        m_level -= dt / 0.5f;
        if (m_level < 0.0f) {
            m_level = 0.0f;
        }
    } else {
        m_level += dt / 0.5f;
        if (m_level > 1.0f) {
            m_level = 1.0f;
        }
    }
    g_gameState.frameTime.character.scale = g_gameState.frameTime.characterTimeScale =
        0.125f * m_level;
    UpdateBlur();
    StageStatus::Instance()->m_gauges.Add(HeroDarkGauges::HERO,
                                          -2000.0f * m_player->GetFrameTime()->time);
    if (m_level <= 0.0f) {
        Finish();
    }
}

void Slow::UpdateBlur() {
    Effect::RW3::BlurParam parameters;
    parameters.m_enable = m_level <= 0.0f ? false : true;
    parameters.m_alpha = 64.0f * m_level;
    parameters.m_scale = 1.05f;
    EffectManagerPJS::Instance()->SetBlurParam(&parameters);
}

Footmark::Footmark(Task *parent, const boost::shared_ptr<PlayerBase> &player, Footmark **slot)
    : Task(parent), m_player(player), m_slot(slot) {
    m_name = "Footmark";
    if (m_slot != 0) {
        *m_slot = this;
    }
}

Footmark::~Footmark() {
    if (m_slot != 0) {
        *m_slot = 0;
    }
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
}

void Footmark::Update(float) {
    boost::shared_ptr<EffectElement> element = m_effect.lock();
    if (m_player->m_status.Test(Player::PlayerStatus::OnGround) &&
        m_player->m_status.Test(Player::PlayerStatus::FastRun)) {
        PlayerMotionNode *left = m_player->m_motion->GetNode(PlayerMotion::NODE_LEFT_FOOT);
        PlayerMotionNode *right = m_player->m_motion->GetNode(PlayerMotion::NODE_RIGHT_FOOT);
        Vector3 position;
        Vector3 direction;
        position = (left->position + right->position) * 0.5f;
        direction = ((left->up + right->up) * -0.5f).Normalized();
        int id = GetEffectId();
        if (element.get() != 0 && id != element->m_definition->id) {
            element->RequestStop();
            element.reset();
            m_effect.reset();
        }
        if (element.get() == 0 && id >= 0) {
            m_effect = m_player->m_effect->LaunchEffectAtDirection(&position, &direction, id);
            element = m_effect.lock();
        }
        if (element.get() != 0) {
            Angle2 angles = ZAxisToAngles(-direction);
            element->SetBasePosition(position);
            element->SetBaseRotation(Vector3(angles.x, angles.y, 0.0f));
            if (m_player->IsHidden()) {
                element->SetFlags(Effect::System::ELEMENT_HIDDEN);
            } else {
                element->ClearFlags(Effect::System::ELEMENT_HIDDEN);
            }
        }
    } else if (element.get() != 0) {
        element->RequestStop();
        m_effect.reset();
    }
}

int Footmark::GetEffectId() {
    return s_effects[m_player->m_ground->kind].footmarkEffect;
}

RangeEffect::RangeEffect(Task *parent, const boost::shared_ptr<PlayerBase> &player,
                         RangeEffect **slot)
    : Task(parent), m_player(player), m_slot(slot) {
    m_name = "RangeEffect";
    if (m_slot != 0) {
        *m_slot = this;
    }
    for (int i = 0; i < 3; i++) {
        m_entries[i].m_active = false;
    }
}

RangeEffect::~RangeEffect() {
    if (m_slot != 0) {
        *m_slot = 0;
    }
    boost::shared_ptr<EffectElement> element;
    for (int i = 0; i < 3; i++) {
        element = m_entries[i].m_effect.lock();
        if (element.get() != 0) {
            element->RequestStop();
            m_entries[i].m_effect.reset();
            m_entries[i].m_active = false;
        }
    }
}

void RangeEffect::Update(float) {
    boost::shared_ptr<EffectElement> element;
    for (int i = 0; i < 3; i++) {
        element = m_entries[i].m_effect.lock();
        if (element.get() != 0) {
            if (!element->HasFlags(Effect::System::ELEMENT_ACTIVE)) {
                m_entries[i].m_effect.reset();
            } else if (!m_entries[i].m_active) {
                element->RequestStop();
                m_entries[i].m_effect.reset();
            } else {
                UpdateEffect(i);
            }
            m_entries[i].m_active = false;
        }
    }
}

void RangeEffect::Show(const int *index) {
    boost::shared_ptr<EffectElement> element = m_entries[*index].m_effect.lock();
    if (element.get() == 0) {
        m_entries[*index].m_effect =
            m_player->m_effect->LaunchEffect(s_rangeEffects[*index].effectId);
        UpdateEffect(*index);
    }
    m_entries[*index].m_active = true;
}

void RangeEffect::UpdateEffect(int index) {
    boost::shared_ptr<EffectElement> element = m_entries[index].m_effect.lock();
    if (element.get() != 0) {
        PlayerMotionNode *node = m_player->m_motion->GetNode(s_rangeEffects[index].node);
        element->SetBaseMatrix(*node->matrix);
        if (m_player->IsHidden()) {
            element->SetFlags(Effect::System::ELEMENT_HIDDEN);
        } else {
            element->ClearFlags(Effect::System::ELEMENT_HIDDEN);
        }
    }
}

} // namespace

namespace Player {

EffectImpl::EffectImpl(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player), m_belt(0), m_airJet(0), m_runJet(0), m_grind(0), m_awake(0), m_super(0),
      m_electricCount(0), m_electric(0), m_slow(0), m_footmark(0), m_rangeEffect(0), m_barrier(0) {}

EffectImpl::~EffectImpl() {
    if (m_airJet != 0) {
        m_airJet->Finish();
    }
    if (m_belt != 0) {
        m_belt->Finish();
    }
    if (m_footmark != 0) {
        m_footmark->Finish();
    }
    if (m_awake != 0) {
        m_awake->End();
    }
    if (m_slow != 0) {
        m_slow->End();
    }
}

void EffectImpl::CreateTasks(Effect *effect) {
    new Footmark(effect, m_player, &m_footmark);
    new RangeEffect(effect, m_player, &m_rangeEffect);
    m_barrier = new Barrier(effect, m_player);
}

Task *EffectImpl::StartCameraDemo(Effect *effect, int type) {
    return new CameraDemo(effect, m_player, type);
}

void EffectImpl::StartBelt(Effect *effect, float width) {
    if (m_belt == 0) {
        m_belt = new Belt(effect, m_player, width);
    }
}

void EffectImpl::StopBelt() {
    if (m_belt != 0) {
        m_belt->Stop();
        m_belt = 0;
    }
}

void EffectImpl::StartAirJet(Effect *effect) {
    if (m_airJet == 0) {
        new Jet(effect, m_player, &m_airJet, true);
    } else {
        m_airJet->Restart();
    }
}

void EffectImpl::StopAirJet() {
    if (m_airJet != 0) {
        m_airJet->End();
    }
}

void EffectImpl::StartRunJet(Effect *effect) {
    if (m_runJet == 0) {
        new Jet(effect, m_player, &m_runJet, false);
    } else {
        m_runJet->Restart();
    }
}

void EffectImpl::StopRunJet() {
    if (m_runJet != 0) {
        m_runJet->End();
    }
}

void EffectImpl::StartGrind(Effect *effect) {
    if (m_grind == 0) {
        new Grind(effect, m_player, &m_grind);
    }
}

void EffectImpl::StopGrind() {
    if (m_grind != 0) {
        m_grind->End();
    }
}

void EffectImpl::SetGrindPlaying(bool playing) {
    if (m_grind != 0) {
        m_grind->SetPlaying(playing);
    }
}

void EffectImpl::StartDarkAwake(Effect *effect) {
    if (m_awake != 0) {
        m_awake->End();
    }
    new Awake(effect, m_player, &m_awake, Awake::TYPE_DARK);
}

void EffectImpl::StartHeroAwake(Effect *effect) {
    if (m_awake != 0) {
        m_awake->End();
    }
    new Awake(effect, m_player, &m_awake, Awake::TYPE_HERO);
}

/* Turns the screen's blur on (alpha 0x80, scale 1.05) and starts COMMON_EFFECT_CHAOS_CONTOROL.
 * StopChaosControl ends both. */
void EffectImpl::StartChaosControl() {
    ::Effect::RW3::BlurParam parameters;
    parameters.m_enable = 1;
    parameters.m_alpha = 0x80;
    parameters.m_scale = 1.05f;
    EffectManagerPJS::Instance()->SetBlurParam(&parameters);
    m_chaosControlEffect = m_player->m_effect->LaunchEffectFollowingNode(
        PlayerMotion::NODE_PLAYER, COMMON_EFFECT_CHAOS_CONTOROL);
}

void EffectImpl::StopChaosControl() {
    ::Effect::RW3::BlurParam parameters;
    parameters.m_enable = 0;
    parameters.m_alpha = 0x80;
    parameters.m_scale = 1.05f;
    EffectManagerPJS::Instance()->SetBlurParam(&parameters);
    if (!m_chaosControlEffect.expired()) {
        m_chaosControlEffect.lock()->RequestStop();
    }
    StopPlayerJingle(PLAYER_JINGLE_CHAOS_CONTROL);
}

void EffectImpl::StartSlow(Effect *effect) {
    if (m_slow != 0) {
        m_slow->End();
    }
    new Slow(effect, m_player, &m_slow);
}

void EffectImpl::StopSlow() {
    if (m_slow != 0) {
        m_slow->End();
    }
}

void EffectImpl::PlayStepEffect(int attribute) {
    if (m_player->m_status.Test(PlayerStatus::OnGround) && !m_player->IsHidden()) {
        GroundRecord *record = m_player->m_ground;
        int sound = -1;
        switch (attribute) {
        case MOTION_ATTRIBUTE_STEP:
        case MOTION_ATTRIBUTE_LANDING:
            sound = s_effects[record->kind].stepSound;
            break;
        case MOTION_ATTRIBUTE_SKATING_STEP:
            sound = SE_SD01_SKATING;
            break;
        }
        if (sound >= 0) {
            AudioManager::Instance()->Play(sound, 0, 0);
        }
        if (s_effects[record->kind].stepEffect >= 0) {
            m_player->m_effect->LaunchEffectAtDirection(&record->position, &record->normal,
                                                        s_effects[record->kind].stepEffect);
        }
    }
}

void EffectImpl::CreateContactEffect(int kind, const Vector3 *position, const Vector3 *normal) {
    int id = s_effects[kind].contactEffect;
    if (id >= 0) {
        m_player->m_effect->LaunchEffectAtDirection(position, normal, id);
    }
}

void EffectImpl::ShowRangeEffect(const int *index) {
    if (m_rangeEffect != 0) {
        m_rangeEffect->Show(index);
    }
}

Effect::Effect(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_impl(new EffectImpl(player)) {
    m_name = "Effect";
    m_impl->CreateTasks(this);
    m_impl->m_player->m_effect = this;
}

Effect::~Effect() {
    m_impl->m_player->m_effect = 0;
}

void Effect::Update(float) {
    if (m_impl->m_player->m_motion != 0) {
        m_impl->m_player->m_motion->UpdateLight();
    }
}

Task *Effect::StartCameraDemo(int type) {
    return m_impl->StartCameraDemo(this, type);
}

void Effect::StartBelt(float width) {
    m_impl->StartBelt(this, width);
}

void Effect::StopBelt() {
    m_impl->StopBelt();
}

void Effect::StartAirJet() {
    m_impl->StartAirJet(this);
}

void Effect::StopAirJet() {
    m_impl->StopAirJet();
}

void Effect::StartRunJet() {
    m_impl->StartRunJet(this);
}

void Effect::StopRunJet() {
    m_impl->StopRunJet();
}

void Effect::StartGrind() {
    m_impl->StartGrind(this);
}

void Effect::StopGrind() {
    m_impl->StopGrind();
}

void Effect::SetGrindPlaying(bool playing) {
    m_impl->SetGrindPlaying(playing);
}

void Effect::StartDarkAwake() {
    m_impl->StartDarkAwake(this);
}

void Effect::StartHeroAwake() {
    m_impl->StartHeroAwake(this);
}

void Effect::StartSuper() {
    m_impl->StartSuper(this);
}

void Effect::StopSuper() {
    m_impl->StopSuper();
}

void Effect::StartElectric() {
    m_impl->StartElectric(this);
}

void Effect::StopElectric() {
    m_impl->StopElectric();
}

void Effect::StartChaosControl() {
    m_impl->StartChaosControl();
}

void Effect::StopChaosControl() {
    m_impl->StopChaosControl();
}

void Effect::StartSlow() {
    m_impl->StartSlow(this);
}

void Effect::StopSlow() {
    m_impl->StopSlow();
}

void Effect::PlayStepEffect(int attribute) {
    m_impl->PlayStepEffect(attribute);
}

void Effect::CreateContactEffect(int kind, const Vector3 *position, const Vector3 *normal) {
    m_impl->CreateContactEffect(kind, position, normal);
}

void Effect::ShowRangeEffect(const int *index) {
    m_impl->ShowRangeEffect(index);
}

void Effect::StartItemEffect(ItemKind item) {
    m_impl->StartItemEffect(item);
}

void Effect::ClearBarrier() {
    m_impl->ClearBarrier();
}

void Effect::ClearBarrierImmediate() {
    m_impl->ClearBarrierImmediate();
}

boost::weak_ptr<EffectElement> Effect::LaunchEffectFollowingNode(PlayerMotion::Node node, int id) {
    return LaunchEffectFollowingMatrix(m_impl->m_player->m_motion->GetNode(node)->matrix, id);
}

boost::weak_ptr<EffectElement> Effect::LaunchEffectFollowingMatrix(const Matrix34 *matrix, int id) {
    return ::LaunchEffectFollowingMatrix(EFFECT_LAUNCHER_COMMON, matrix, id,
                                         &m_impl->m_player->GetFrameTime()->scale);
}

boost::weak_ptr<EffectElement> Effect::LaunchEffectAtDirection(const Vector3 *position,
                                                               const Vector3 *direction, int id) {
    return ::LaunchEffectAtDirection(EFFECT_LAUNCHER_COMMON, *position, direction, id,
                                     &m_impl->m_player->GetFrameTime()->scale);
}

boost::weak_ptr<EffectElement> Effect::LaunchEffectAtRotation(const Vector3 *position,
                                                              const Angle3 *rotation, int id) {
    return ::LaunchEffectAtRotation(EFFECT_LAUNCHER_COMMON, position, rotation, id,
                                    &m_impl->m_player->GetFrameTime()->scale);
}

boost::weak_ptr<EffectElement> Effect::LaunchEffect(int id) {
    return ::LaunchEffect(EFFECT_LAUNCHER_COMMON, id, &m_impl->m_player->GetFrameTime()->scale);
}

} // namespace Player

void SetPlayerGroundEffect(int kind, s32 stepEffect, s32 footmarkEffect, s32 contactEffect,
                           s32 stepSound) {
    s_effects[kind].stepEffect = stepEffect;
    s_effects[kind].footmarkEffect = footmarkEffect;
    s_effects[kind].contactEffect = contactEffect;
    s_effects[kind].stepSound = stepSound;
}

void ResetPlayerGroundEffect(int kind) {
    s_effects[kind] = s_defaultEffects[kind];
}

UnkObject_800A26E0::UnkObject_800A26E0() : field_0x0(0), field_0x4(0) {}

UnkObject_800A26E0::~UnkObject_800A26E0() {}

UnkObject_80079BA4::~UnkObject_80079BA4() {}
