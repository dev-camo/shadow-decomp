/* Game/PlayerEffect.cpp (file name from the type names of its classes,
 * "@unnamed@PlayerEffect_cpp@::RangeEffect" and the others): Player::Effect, the implementation
 * object that it owns and the effect tasks that the implementation creates. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). The task class
 * names come from RTTI; the names of the members (m_*), of the file's tables (s_*), of
 * CameraDemo::OnSwitch and OnUpdate and of Awake::End and Belt::Stop are inferred from their
 * use. */
#include "Game/PlayerEffect.h"
#include "Game/GroundRecord.h"
#include "Game/fn_801D3838.h"
#include "Game/CameraModeUser.h"
#include "Game/EffectElement.h"
#include "Game/EffectLauncher.h"
#include "Game/EffectManagerPJS.h"
#include "Game/ExternalCameraRequest.h"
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
#include "Game/UnkEffectFileData.h"
#include "Game/EffectScreenParamsRW3.h"
#include "Game/GameState.h"
#include "Game/CharacterResourceManager.h"
#include "Game/fn_80169BB0.h"
#include "Game/StageStatus.h"
#include "Game/ResourceManager.h"
#include "Game/AudioLoopHandle.h"
#include "Game/AudioManager.h"
#include "Game/MotionBinding.h"
#include "Game/ClumpUtility.h"
#include "Game/UpdateClumpUVAnim.h"
#include "Game/fn_802285A0.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/LandManager.h"
#include "Game/ClumpAttribute.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "layout_check.h"
#include <cstdio>
#include <cstdlib>

using Effect::PJS::EffectManagerPJS;
using Effect::System::EffectElement;
using Player::PlayerBase;
using Player::PlayerMotion;
using Player::PlayerMotionNode;
using SonicteamUSA::System::Camera::CameraMode;
using SonicteamUSA::System::Camera::CameraModeUser;

namespace {

/* The camera motion of CameraDemo, by its type. */
const int s_cameraDemoMotions[3] = {0x1C, 0x1D, 0x1D};
/* The nodes at which Jet's four models stand. */
const PlayerMotion::Node s_jetNodes[4] = {
    PlayerMotion::NODE_RIGHT_TOE, PlayerMotion::NODE_RIGHT_FOOT, PlayerMotion::NODE_LEFT_TOE,
    PlayerMotion::NODE_LEFT_FOOT};
/* The defaults that fn_800A26F0 restores in s_effects. */
const UnkEffectEntry_805217E0 s_defaultEffects[16] = {
    {0x20, 0x56, -1, 0x7004}, {-1, -1, -1, 0x7005},     {-1, -1, -1, 0x7006},
    {0x22, 0x35, -1, 0x7007}, {0x21, 0x2E, -1, 0x7008}, {0x21, 0x2E, -1, 0x7009},
    {0x20, 0x32, -1, 0x700A}, {-1, -1, -1, 0x700B},     {-1, -1, -1, 0x700C},
    {0x67, 0x64, -1, 0x700D}, {0x2B, 0x2F, -1, 0x700E}, {-1, 0x59, -1, 0x700F},
    {-1, 0x1A6, -1, 0x7010},  {-1, -1, -1, 0x7011},     {-1, -1, -1, 0x7012},
    {-1, -1, -1, -1},
};

/* RangeEffect's three effects: the node at which each stands and its effect id (placeholder
 * name). */
struct UnkRangeEffectEntry_804B26CC {
    /* 0x0 */ PlayerMotion::Node node;
    /* 0x4 */ int id;
};
CHECK_SIZEOF(UnkRangeEffectEntry_804B26CC, 0x8);
const UnkRangeEffectEntry_804B26CC s_rangeEffects[3] = {{PlayerMotion::NODE_LEFT_HAND_MODEL, 0x38},
                                                        {PlayerMotion::NODE_RIGHT_HAND_MODEL, 0x38},
                                                        {PlayerMotion::NODE_RIGHT_FOOT, 0x1E}};

/* The table that the effects use, indexed by the kind of ground in the player's m_ground. */
UnkEffectEntry_805217E0 s_effects[16] = {
    {0x20, 0x56, -1, 0x7004}, {-1, -1, -1, 0x7005},     {-1, -1, -1, 0x7006},
    {0x22, 0x35, -1, 0x7007}, {0x21, 0x2E, -1, 0x7008}, {0x21, 0x2E, -1, 0x7009},
    {0x20, 0x32, -1, 0x700A}, {-1, -1, -1, 0x700B},     {-1, -1, -1, 0x700C},
    {0x67, 0x64, -1, 0x700D}, {0x2B, 0x2F, -1, 0x700E}, {-1, 0x59, -1, 0x700F},
    {-1, 0x1A6, -1, 0x7010},  {-1, -1, -1, 0x7011},     {-1, -1, -1, 0x7012},
    {-1, -1, -1, -1},
};

/* Three effects that follow nodes of the motion while their flag is set (placeholder names). */
class RangeEffect : public Task {
  public:
    struct Entry {
        /* 0x0 */ boost::weak_ptr<EffectElement> m_effect;
        /* 0x8 */ bool m_active;
    };

    RangeEffect(Task *parent, const boost::shared_ptr<PlayerBase> &player, RangeEffect **slot);
    virtual ~RangeEffect();
    virtual void Update(float dt);

    void fn_800A3AA4(const int *index);
    void fn_800A39C0(int index);

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ RangeEffect **m_slot;
    /* 0x34 */ Entry m_entries[3];
};
CHECK_SIZEOF(RangeEffect, 0x58);

class Footmark : public Task {
  public:
    Footmark(Task *parent, const boost::shared_ptr<PlayerBase> &player, Footmark **slot);
    virtual ~Footmark();
    virtual void Update(float dt);

    int fn_800A3F18();

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ Footmark **m_slot;
    /* 0x34 */ boost::weak_ptr<EffectElement> m_effect;
};
CHECK_SIZEOF(Footmark, 0x40);

class Slow : public Task {
  public:
    Slow(Task *parent, const boost::shared_ptr<PlayerBase> &player, Slow **slot);
    virtual ~Slow();
    virtual void Update(float dt);

    void fn_800A43C8();

    /* Lets the effect fade out. Matching workaround: an inferred inline member (name inferred).
     * EffectImpl's fn_800A30C8, which uses it, stays a call in this file (USA (GUPE8P) 0x800A29F4),
     * as the compiler leaves a function of this size only if it contains a call that could be
     * expanded as well. Revisit when a release with a copy turns up. */
    void End() {
        m_ending = true;
    }

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ Slow **m_slot;
    /* 0x34 */ bool m_ending;
    /* 0x38 */ float m_level;
};
CHECK_SIZEOF(Slow, 0x40);

/* One entry of Awake's parameters, by its type (placeholder name). */
struct UnkAwakeParams_804B2904 {
    /* 0x00 */ Player::PlayerStatus::Bit status;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ int field_0x8;
    /* 0x0C */ int field_0xC;
    /* 0x10 */ int field_0x10;
    /* 0x14 */ HeroDarkGauges::Kind drainedGauge;
    /* 0x18 */ HeroDarkGauges::Kind lockedGauge;
    /* 0x1C */ const char *field_0x1C;
};
CHECK_SIZEOF(UnkAwakeParams_804B2904, 0x20);

class Awake : public Task {
  public:
    Awake(Task *parent, const boost::shared_ptr<PlayerBase> &player, Awake **slot, int type);
    virtual ~Awake();
    virtual void Update(float dt);

    void fn_800A48F8();
    void fn_800A48AC();
    void fn_800A481C();
    void fn_800A47D0();

    /* Begins the end of the effect and gives up the owner's pointer (name inferred). */
    void End() {
        if (m_state < 500) {
            m_state = 500;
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
    /* 0x48 */ bool m_48;
};
CHECK_SIZEOF(Awake, 0x50);

class Grind : public Task {
  public:
    Grind(Task *parent, const boost::shared_ptr<PlayerBase> &player, Grind **slot);
    virtual ~Grind();
    virtual void Update(float dt);

    void fn_800A519C();
    void fn_800A5148(bool start);
    void fn_800A5048();

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ Grind **m_slot;
    /* 0x34 */ bool m_playing;
    /* 0x38 */ AudioLoopHandle m_sound;
};
CHECK_SIZEOF(Grind, 0x58);

class Jet : public Task {
  public:
    Jet(Task *parent, const boost::shared_ptr<PlayerBase> &player, Jet **slot, bool type);
    virtual ~Jet();
    virtual void Update(float dt);

    void fn_800A53D0();
    void fn_800A530C();

    /* Begin the effect again while it is ending, and begin its end. Matching workaround: two
     * inferred inline members (names inferred), like Slow::End: fn_800A35A8 and fn_800A3640 (USA
     * (GUPE8P) 0x800A2CD0 and 0x800A2D1C), fn_800A3584 and fn_800A361C (0x800A2CA8 and 0x800A2CF4)
     * stay calls, too. Revisit when a release with copies turns up. */
    void Restart() {
        if (m_state > 100) {
            m_state = 0;
        }
    }

    void End() {
        if (m_state < 500) {
            m_state = 500;
        }
    }

    /* Matching workaround: infer separate inline Hide and Show methods, like the two
     * out-of-line visibility methods on Awake. In fn_800A530C the hide loop copies its
     * zeroed counter to the clump offset. Writing both loops directly loads a second zero.
     * Revisit if a direct form reproduces both loops or the original methods are found. */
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
    /* 0x39 */ bool m_type;
    /* 0x3C */ AudioLoopHandle m_sound;
    /* 0x58 */ float m_level;
    /* 0x5C */ RpClump *m_clumps[4];
    /* 0x6C */ RwFrame *m_frames[4];
    /* 0x7C */ float m_angles[4];
};
CHECK_SIZEOF(Jet, 0x90);

class Belt : public Task {
  public:
    Belt(Task *parent, const boost::shared_ptr<PlayerBase> &player, float arg2);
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

class CameraDemo : public Task {
  public:
    CameraDemo(Task *parent, const boost::shared_ptr<PlayerBase> &player, int type);
    virtual ~CameraDemo();
    virtual void Update(float dt);

    void fn_800A6DF4();
    void OnSwitch(CameraModeUser::SwitchEventArgs &args);
    void OnUpdate(CameraModeUser::UpdateEventArgs &args);
    void fn_800A6D4C();
    void fn_800A65AC();
    void fn_800A5F4C();
    void fn_800A5E8C();
    void fn_800A5C74();

    /* 0x28 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x30 */ int m_type;
    /* 0x34 */ UnkCameraMotion_80012510 *m_motion;
    /* 0x38 */ float m_time;
    /* 0x3C */ float m_speed;
    /* 0x40 */ int m_state;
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

    void fn_800A37CC(Effect *effect);
    Task *fn_800A3774(Effect *effect, int type);
    void fn_800A3708(Effect *effect, float arg1);
    void fn_800A36B4();
    void fn_800A3640(Effect *effect);
    void fn_800A361C();
    void fn_800A35A8(Effect *effect);
    void fn_800A3584();
    void fn_800A352C(Effect *effect);
    void fn_800A3500();
    void fn_800A34D4(bool start);
    void fn_800A3448(Effect *effect);
    void fn_800A33BC(Effect *effect);
    void fn_800A332C();
    void fn_800A3140();
    void fn_800A30E0(Effect *effect);
    void fn_800A30C8();
    void fn_800A2FC8(int type);
    void fn_800A2F74(int index, const Vector3 *position, const Vector3 *vector);
    void fn_800A2F48(void *payload);

    void fn_800A2B78(Effect *effect) {
        if (m_super == 0) {
            new Shadow::Super(effect, m_player, &m_super);
        }
    }
    void fn_800A2B44() {
        if (m_super != 0) {
            m_super->End();
        }
    }
    void fn_800A2AD8(Effect *effect) {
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
    void fn_800A2920(int arg1) {
        if (m_barrier != 0) {
            switch (arg1) {
            case 1:
            case 2:
            case 3:
            case 4:
                m_barrier->HandleItem(arg1);
                break;
            }
        }
    }
    void fn_800A28EC() {
        if (m_barrier != 0) {
            m_barrier->ClearBarrier();
        }
    }
    void fn_800A28B0() {
        if (m_barrier != 0) {
            m_barrier->ClearBarrierImmediate();
        }
    }

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ Belt *m_belt;
    /* 0x0C */ Jet *m_jet1;
    /* 0x10 */ Jet *m_jet0;
    /* 0x14 */ Grind *m_grind;
    /* 0x18 */ Awake *m_awake;
    /* 0x1C */ Shadow::Super *m_super;
    /* 0x20 */ int m_electricCount;
    /* 0x24 */ Shadow::Electric *m_electric;
    /* 0x28 */ boost::weak_ptr<EffectElement> m_effect;
    /* 0x30 */ Slow *m_slow;
    /* 0x34 */ Footmark *m_footmark;
    /* 0x38 */ RangeEffect *m_range;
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
    m_motion = static_cast<UnkCameraMotion_80012510 *>(
        resources->GetCameraMotion(CharacterResourceManagerSingleton::Instance()->GetResourceKey(
                                       CharacterResourceManager::KIND_SHADOW),
                                   s_cameraDemoMotions[m_type]));
    fn_800A6D4C();
    m_player->SetIgnoreCameraTranparent(m_player->field_0x54, 1);
}

CameraDemo::~CameraDemo() {
    fn_801CEAD4(m_request);
    g_gameState.currentStage.SetCameraDemoActive(0);
    m_player->SetIgnoreCameraTranparent(m_player->field_0x54, 0);
}

void CameraDemo::Update(float dt) {
    m_speed = 60.0f * dt * m_player->field_0x60[1];
    switch (m_state) {
    case 0:
        if (fn_80011B7C(m_motion, &m_time, &m_speed) != 0) {
            if (m_type == 1) {
                fn_800A5C74();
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

void CameraDemo::fn_800A6DF4() {
    if (m_motion != 0) {
        Matrix34 matrix = Matrix34::Translation(m_player->m_position);
        matrix *= m_player->m_normalMatrix;
        matrix.RotateY(m_player->m_rotation.y);
        matrix.RotateX(m_player->m_rotation.x);
        matrix.RotateZ(m_player->m_rotation.z);
        matrix.Translate(0.0f, -m_player->m_radius, 0.0f);
        fn_8000FBFC(m_cameraMode, m_motion, &matrix, m_time);
    }
}

void CameraDemo::OnSwitch(CameraModeUser::SwitchEventArgs &) {
    fn_800A6DF4();
}

void CameraDemo::OnUpdate(CameraModeUser::UpdateEventArgs &) {
    fn_800A6DF4();
}

void CameraDemo::fn_800A6D4C() {
    m_time = 0.0f;
    m_state = 0;
    switch (m_type) {
    case 0:
        fn_800A5F4C();
        break;
    case 1:
        fn_800A5E8C();
        break;
    }
    g_gameState.currentStage.SetCameraDemoActive(1);
}

void CameraDemo::fn_800A65AC() {
    m_cameraMode = fn_80009704(0, 0);
    if (m_cameraMode.get() != 0) {
        m_cameraMode->field_0xAC =
            CameraSwitchCallback(boost::bind(&CameraDemo::OnSwitch, this, _1));
        m_cameraMode->m_callback =
            CameraUpdateCallback(boost::bind(&CameraDemo::OnUpdate, this, _1));
    }
    if (m_motion != 0) {
        m_time = m_motion->field_0x4;
    }
}

void CameraDemo::fn_800A5F4C() {
    fn_800A65AC();
    UnkCameraParams_8000B31C params(0.25f, 0.0f);
    m_request = fn_801CED24(m_cameraMode, 0, 0, 0, 1, &params, 1);
}

void CameraDemo::fn_800A5E8C() {
    fn_800A65AC();
    m_request = fn_801CED24(m_cameraMode, 0, 0, 0, -1, 0, 0);
}

void CameraDemo::fn_800A5C74() {
    fn_801CEAD4(m_request);
    g_gameState.currentStage.SetCameraDemoActive(0);
    /* The mode is "LookFront" (0xB in PJSCameraFactory) for camera unit 0. 140 degrees is its
     * diagonal view angle (fn_8000F2E8), and the six floats are its parameters (see
     * UnkLookFrontState_801C557C). The two pairs are the times that the points and the view angles
     * take (see CameraAdjust): first for the adjuster that leads into the mode (2, "LinerLocal"),
     * second for the one that leads out of it (3, "OnlyAov"). */
    UnkCameraModeParams_8000EBB0 params;
    params.fn_800A5E78(fn_8000F2E8(DegreesToRadians(140.0f)));
    params.m_float[0] = 200.0f;
    params.m_float[1] = 15.0f;
    params.m_float[2] = 10.0f;
    params.m_float[3] = 360.0f;
    params.m_float[4] = 60.0f;
    params.m_float[5] = 180.0f;
    UnkCameraParams_8000B31C first(1.0f, 2.0f);
    UnkCameraParams_8000B31C second(0.0f, 0.5f);
    boost::shared_ptr<CameraMode> mode = fn_8026F6A4(0xB, &params, 0);
    m_request = fn_801CED24(mode, 0, 2, &first, 3, &second, 0);
}

Belt::Belt(Task *parent, const boost::shared_ptr<PlayerBase> &player, float arg2)
    : Task(parent), m_player(player) {
    m_name = "Belt";
    const UnkCharacterRecord_804F1834 *character = &lbl_804F1834[m_player->GetCharacter()];
    /* 0x3C is the belt's ring capacity: 60 slots, keeping at most 59 points (see Test::EffBelt). */
    m_belt = new Test::EffBelt(
        m_player, 0x3C,
        ColorARGB(character->field_0x20, character->field_0x24, character->field_0x28), arg2);

    PlayerMotion *motion = m_player->m_motion;
    if (motion != 0) {
        boost::weak_ptr<EffectElement> &effect = motion->m_effects[PlayerMotion::EFFECT_SLOT_BELT];
        if (!effect.expired()) {
            effect.lock()->ClearFlags(Effect::System::ELEMENT_ACTIVE);
        }
        effect = fn_800A2854(m_player->m_effect, PlayerMotion::NODE_EFFECT, character->field_0x1C);
        if (m_player->IsHidden()) {
            boost::shared_ptr<EffectElement> element = effect.lock();
            if (element.get() != 0) {
                element->SetFlags(Effect::System::ELEMENT_FLAG_8);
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
    if (m_belt == 0 || !fn_8004EAC0(m_belt)) {
        Finish();
    } else {
        m_belt->AddPoint(m_player->m_position);
    }
}

Jet::Jet(Task *parent, const boost::shared_ptr<PlayerBase> &player, Jet **slot, bool type)
    : Task(parent), m_player(player), m_slot(slot), m_type(type) {
    m_name = "Jet";
    if (m_slot != 0) {
        *m_slot = this;
    }
    m_state = 0;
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
    float speed = *m_player->field_0x60;
    switch (m_state) {
    case 0:
        m_sound.Stop();
        if (m_type) {
            m_sound = m_player->m_sound->PlayLoopSound(6, this);
        }
        m_state++;
        break;
    case 1:
        m_level += 15.0f * speed;
        if (m_level >= 1.0f) {
            m_level = 1.0f;
            m_state = 100;
        }
        break;
    case 100:
        break;
    case 500:
        m_sound.Stop();
        m_state++;
    case 501:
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
    fn_800A53D0();
    fn_800A530C();
}

void Jet::fn_800A53D0() {
    for (int i = 0; i < 4; i++) {
        if (m_clumps[i] != 0) {
            RwRGBAReal color;
            color.alpha = m_level;
            color.red = -1.0f;
            color.green = -1.0f;
            color.blue = -1.0f;
            objRpClumpForAllMaterialsToChangeMaterialColor(m_clumps[i], &color);
            m_angles[i] += fn_8040EC80(DegreesToRadians(40.0f), DegreesToRadians(50.0f));
            /* The matrix of the node is not checked; the original does not check it either. */
            PlayerMotionNode *node = m_player->m_motion->GetNode(s_jetNodes[i]);
            RwMatrix &matrix = m_frames[i]->modelling;
            matrix = ToRwMatrix(*node->matrix * Matrix34::RotationY(m_angles[i]));
            RwFrameUpdateObjects(m_frames[i]);
        }
    }
}

void Jet::fn_800A530C() {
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
    fn_800A5048();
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

void Grind::fn_800A519C() {
    if (m_playing) {
        m_sound.Stop();
        m_playing = false;
    }
    Finish();
}

void Grind::fn_800A5148(bool start) {
    if (start) {
        fn_800A5048();
    } else if (m_playing) {
        m_sound.Stop();
        m_playing = false;
    }
}

void Grind::fn_800A5048() {
    if (!m_playing) {
        /* For two values of this word (meanings unknown), the grind sound is 0x7503, started
         * after sound 0x7502, instead of the player's sound 0xB; the sound ids' meanings are
         * unknown too. */
        switch (g_gameState.currentStage.stageId) {
        case 0x12E:
        case 0x194:
            AudioManager::Instance()->Play(0x7502, 0, 0);
            m_sound = PlayLoop(0x7503, this);
            break;
        default:
            m_player->m_sound->PlaySound(0xA);
            m_sound = m_player->m_sound->PlayLoopSound(0xB, this);
            break;
        }
        fn_8034DF48(0xA, m_player->field_0x54);
        m_playing = true;
    }
}

const UnkAwakeParams_804B2904 s_awakeParams[2] = {
    {Player::PlayerStatus::DarkAwake, 0x4B, 0x54, 0x1A, 3, HeroDarkGauges::DARK,
     HeroDarkGauges::HERO, "EFFSHADOWEVIL.DFF"},
    {Player::PlayerStatus::HeroAwake, 0x3F, 0x49, 0x19, 4, HeroDarkGauges::HERO,
     HeroDarkGauges::DARK, "EFFSHADOWHERO.DFF"},
};

Awake::Awake(Task *parent, const boost::shared_ptr<PlayerBase> &player, Awake **slot, int type)
    : Task(parent), m_player(player), m_slot(slot), m_type(type) {
    m_name = "Awake";
    m_motionBinding = 0;
    m_48 = false;
    _stMtnPlayWork *motionWork = 0;
    if (m_player->m_motion != 0) {
        motionWork = m_player->m_motion->GetPlayWork();
    }
    m_level = 0.0f;
    m_time = 0.0f;
    if (m_slot != 0) {
        *m_slot = this;
    }

    const UnkAwakeParams_804B2904 *params = &s_awakeParams[m_type];
    ResourceManager *resources = ResourceManager::Instance();
    int key = CharacterResourceManagerSingleton::Instance()->GetResourceKey(
        CharacterResourceManager::KIND_SHADOW);
    RpClump *clump = static_cast<RpClump *>(resources->GetData(key, params->field_0x1C));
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
        effect = fn_800A2854(m_player->m_effect, PlayerMotion::NODE_PLAYER, params->field_0x4);
        if (m_player->IsHidden()) {
            fn_800A48F8();
        }
    }
    m_player->m_status.Set(params->status);
    m_player->m_sound->PlaySound(params->field_0xC);
    fn_801D3888(params->field_0x10);
    StageStatus::Instance()->m_gauges.Lock(params->lockedGauge);
    fn_8034DE74(8, m_player->field_0x54, 2.0f);
    m_state = 0;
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
    const UnkAwakeParams_804B2904 *params = &s_awakeParams[m_type];
    fn_801D3838(params->field_0x10);
    StageStatus::Instance()->m_gauges.Unlock(params->lockedGauge);
    fn_800A47D0();
    if (m_motionBinding != 0) {
        delete m_motionBinding;
    }
    if (m_slot != 0) {
        *m_slot = 0;
    }
}

void Awake::Update(float) {
    const UnkAwakeParams_804B2904 *params = &s_awakeParams[m_type];
    float speed = *m_player->field_0x60;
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
        if (m_state < 500) {
            m_state = 500;
        }
    }
    m_time += speed;
    switch (m_state) {
    case 0:
        if (m_time >= 1.5f) {
            PlayerMotion *motion = m_player->m_motion;
            if (motion != 0) {
                boost::weak_ptr<EffectElement> &effect =
                    motion->m_effects[PlayerMotion::EFFECT_SLOT_AWAKE];
                if (!effect.expired()) {
                    effect.lock()->ClearFlags(Effect::System::ELEMENT_ACTIVE);
                }
                effect = fn_800A2854(m_player->m_effect, PlayerMotion::NODE_PLAYER,
                                     s_awakeParams[m_type].field_0x8);
                m_48 = true;
                fn_800A48AC();
            }
            fn_800A481C();
            m_state = 100;
        }
        break;
    case 100:
        m_level += 4.0f * speed;
        if (m_level >= 1.0f) {
            m_level = 1.0f;
            m_state++;
        }
        break;
    case 101:
        break;
    case 500:
        if (!m_player->m_status.Test(Player::PlayerStatus::ChaosBlast) &&
            !m_player->m_status.Test(Player::PlayerStatus::ChaosControl) &&
            !m_player->m_status.Test(Player::PlayerStatus::Slow)) {
            m_state++;
        }
        break;
    case 501:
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
        fn_800A48F8();
    } else {
        fn_800A48AC();
    }
}

void Awake::fn_800A48F8() {
    if (!m_48) {
        m_48 = true;
        if (m_motionBinding != 0 && m_motionBinding->GetClump() != 0) {
            objRpClumpForAllAtomicsToHide(m_motionBinding->GetClump());
        }
    }
}

void Awake::fn_800A48AC() {
    if (m_48) {
        m_48 = false;
        if (m_motionBinding != 0 && m_motionBinding->GetClump() != 0) {
            objRpClumpForAllAtomicsToRender(m_motionBinding->GetClump());
        }
    }
}

void Awake::fn_800A481C() {
    if (m_motionBinding != 0) {
        RpClump *clump = m_motionBinding->GetClump();
        RpWorld *world = LandManager::Instance()->GetWorld(GetWorldIndex(GetClumpWorldParm(clump)));
        if (world != 0) {
            SetClumpWorld(world, clump);
        }
    }
}

void Awake::fn_800A47D0() {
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
    g_gameState.frameTime.characterTimeScale = g_gameState.frameTime.field_0x24 = 1.0f;
    fn_801D3838(2);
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
    g_gameState.frameTime.characterTimeScale = g_gameState.frameTime.field_0x24 = 0.125f * m_level;
    fn_800A43C8();
    StageStatus::Instance()->m_gauges.Add(HeroDarkGauges::HERO, -2000.0f * *m_player->field_0x60);
    if (m_level <= 0.0f) {
        Finish();
    }
}

void Slow::fn_800A43C8() {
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
        int id = fn_800A3F18();
        if (element.get() != 0 && id != element->m_definition->id) {
            element->RequestStop();
            element.reset();
            m_effect.reset();
        }
        if (element.get() == 0 && id >= 0) {
            m_effect = fn_800A27D4(m_player->m_effect, &position, &direction, id);
            element = m_effect.lock();
        }
        if (element.get() != 0) {
            Vector2 angles = fn_8040F664(-direction);
            element->SetBasePosition(position);
            element->SetBaseRotation(Vector3(angles.x, angles.y, 0.0f));
            if (m_player->IsHidden()) {
                element->SetFlags(Effect::System::ELEMENT_FLAG_8);
            } else {
                element->ClearFlags(Effect::System::ELEMENT_FLAG_8);
            }
        }
    } else if (element.get() != 0) {
        element->RequestStop();
        m_effect.reset();
    }
}

int Footmark::fn_800A3F18() {
    return s_effects[m_player->m_ground->kind].field_0x4;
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
                fn_800A39C0(i);
            }
            m_entries[i].m_active = false;
        }
    }
}

void RangeEffect::fn_800A3AA4(const int *index) {
    boost::shared_ptr<EffectElement> element = m_entries[*index].m_effect.lock();
    if (element.get() == 0) {
        m_entries[*index].m_effect = fn_800A2754(m_player->m_effect, s_rangeEffects[*index].id);
        fn_800A39C0(*index);
    }
    m_entries[*index].m_active = true;
}

void RangeEffect::fn_800A39C0(int index) {
    boost::shared_ptr<EffectElement> element = m_entries[index].m_effect.lock();
    if (element.get() != 0) {
        PlayerMotionNode *node = m_player->m_motion->GetNode(s_rangeEffects[index].node);
        element->SetBaseMatrix(*node->matrix);
        if (m_player->IsHidden()) {
            element->SetFlags(Effect::System::ELEMENT_FLAG_8);
        } else {
            element->ClearFlags(Effect::System::ELEMENT_FLAG_8);
        }
    }
}

} // namespace

namespace Player {

EffectImpl::EffectImpl(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player), m_belt(0), m_jet1(0), m_jet0(0), m_grind(0), m_awake(0), m_super(0),
      m_electricCount(0), m_electric(0), m_slow(0), m_footmark(0), m_range(0), m_barrier(0) {}

EffectImpl::~EffectImpl() {
    if (m_jet1 != 0) {
        m_jet1->Finish();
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

void EffectImpl::fn_800A37CC(Effect *effect) {
    new Footmark(effect, m_player, &m_footmark);
    new RangeEffect(effect, m_player, &m_range);
    m_barrier = new Barrier(effect, m_player);
}

Task *EffectImpl::fn_800A3774(Effect *effect, int type) {
    return new CameraDemo(effect, m_player, type);
}

void EffectImpl::fn_800A3708(Effect *effect, float arg1) {
    if (m_belt == 0) {
        m_belt = new Belt(effect, m_player, arg1);
    }
}

void EffectImpl::fn_800A36B4() {
    if (m_belt != 0) {
        m_belt->Stop();
        m_belt = 0;
    }
}

void EffectImpl::fn_800A3640(Effect *effect) {
    if (m_jet1 == 0) {
        new Jet(effect, m_player, &m_jet1, true);
    } else {
        m_jet1->Restart();
    }
}

void EffectImpl::fn_800A361C() {
    if (m_jet1 != 0) {
        m_jet1->End();
    }
}

void EffectImpl::fn_800A35A8(Effect *effect) {
    if (m_jet0 == 0) {
        new Jet(effect, m_player, &m_jet0, false);
    } else {
        m_jet0->Restart();
    }
}

void EffectImpl::fn_800A3584() {
    if (m_jet0 != 0) {
        m_jet0->End();
    }
}

void EffectImpl::fn_800A352C(Effect *effect) {
    if (m_grind == 0) {
        new Grind(effect, m_player, &m_grind);
    }
}

void EffectImpl::fn_800A3500() {
    if (m_grind != 0) {
        m_grind->fn_800A519C();
    }
}

void EffectImpl::fn_800A34D4(bool start) {
    if (m_grind != 0) {
        m_grind->fn_800A5148(start);
    }
}

void EffectImpl::fn_800A3448(Effect *effect) {
    if (m_awake != 0) {
        m_awake->End();
    }
    new Awake(effect, m_player, &m_awake, 0);
}

void EffectImpl::fn_800A33BC(Effect *effect) {
    if (m_awake != 0) {
        m_awake->End();
    }
    new Awake(effect, m_player, &m_awake, 1);
}

/* Enables the screen blur (alpha 0x80, scale 1.05) and starts effect id 0x51 (meaning of 0x51
 * unknown); fn_800A3140 turns the blur off again. */
void EffectImpl::fn_800A332C() {
    ::Effect::RW3::BlurParam parameters;
    parameters.m_enable = 1;
    parameters.m_alpha = 0x80;
    parameters.m_scale = 1.05f;
    EffectManagerPJS::Instance()->SetBlurParam(&parameters);
    m_effect = fn_800A2854(m_player->m_effect, PlayerMotion::NODE_PLAYER, 0x51);
}

void EffectImpl::fn_800A3140() {
    ::Effect::RW3::BlurParam parameters;
    parameters.m_enable = 0;
    parameters.m_alpha = 0x80;
    parameters.m_scale = 1.05f;
    EffectManagerPJS::Instance()->SetBlurParam(&parameters);
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
    fn_801D3838(1);
}

void EffectImpl::fn_800A30E0(Effect *effect) {
    if (m_slow != 0) {
        m_slow->End();
    }
    new Slow(effect, m_player, &m_slow);
}

void EffectImpl::fn_800A30C8() {
    if (m_slow != 0) {
        m_slow->End();
    }
}

void EffectImpl::fn_800A2FC8(int type) {
    if (m_player->m_status.Test(PlayerStatus::OnGround) && !m_player->IsHidden()) {
        GroundRecord *record = m_player->m_ground;
        int sound = -1;
        switch (type) {
        case 4:
        case 5:
            sound = s_effects[record->kind].field_0xC;
            break;
        case 6:
            sound = 0x3001; /* meaning unknown */
            break;
        }
        if (sound >= 0) {
            AudioManager::Instance()->Play(sound, 0, 0);
        }
        if (s_effects[record->kind].field_0x0 >= 0) {
            fn_800A27D4(m_player->m_effect, &record->position, &record->normal,
                        s_effects[record->kind].field_0x0);
        }
    }
}

void EffectImpl::fn_800A2F74(int index, const Vector3 *position, const Vector3 *vector) {
    int id = s_effects[index].field_0x8;
    if (id >= 0) {
        fn_800A27D4(m_player->m_effect, position, vector, id);
    }
}

void EffectImpl::fn_800A2F48(void *payload) {
    if (m_range != 0) {
        m_range->fn_800A3AA4(static_cast<const int *>(payload));
    }
}

Effect::Effect(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_impl(new EffectImpl(player)) {
    m_name = "Effect";
    m_impl->fn_800A37CC(this);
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

} // namespace Player

Task *fn_800A2D7C(Player::Effect *effect, int type) {
    return effect->m_impl->fn_800A3774(effect, type);
}

void fn_800A2D54(Player::Effect *effect, float arg1) {
    effect->m_impl->fn_800A3708(effect, arg1);
}

void fn_800A2D30(Player::Effect *effect) {
    effect->m_impl->fn_800A36B4();
}

void fn_800A2D08(Player::Effect *effect) {
    effect->m_impl->fn_800A3640(effect);
}

void fn_800A2CE4(Player::Effect *effect) {
    effect->m_impl->fn_800A361C();
}

void fn_800A2CBC(Player::Effect *effect) {
    effect->m_impl->fn_800A35A8(effect);
}

void fn_800A2C98(Player::Effect *effect) {
    effect->m_impl->fn_800A3584();
}

void fn_800A2C70(Player::Effect *effect) {
    effect->m_impl->fn_800A352C(effect);
}

void fn_800A2C4C(Player::Effect *effect) {
    effect->m_impl->fn_800A3500();
}

void fn_800A2C28(Player::Effect *effect, bool start) {
    effect->m_impl->fn_800A34D4(start);
}

void fn_800A2C00(Player::Effect *effect) {
    effect->m_impl->fn_800A3448(effect);
}

void fn_800A2BD8(Player::Effect *effect) {
    effect->m_impl->fn_800A33BC(effect);
}

void fn_800A2B78(Player::Effect *effect) {
    effect->m_impl->fn_800A2B78(effect);
}

void fn_800A2B44(Player::Effect *effect) {
    effect->m_impl->fn_800A2B44();
}

void fn_800A2AD8(Player::Effect *effect) {
    effect->m_impl->fn_800A2AD8(effect);
}

void Player::Effect::StopElectric() {
    m_impl->StopElectric();
}

void fn_800A2A54(Player::Effect *effect) {
    effect->m_impl->fn_800A332C();
}

void fn_800A2A30(Player::Effect *effect) {
    effect->m_impl->fn_800A3140();
}

void fn_800A2A08(Player::Effect *effect) {
    effect->m_impl->fn_800A30E0(effect);
}

void fn_800A29E4(Player::Effect *effect) {
    effect->m_impl->fn_800A30C8();
}

void fn_800A29C0(Player::Effect *effect, int arg0) {
    effect->m_impl->fn_800A2FC8(arg0);
}

void fn_800A299C(Player::Effect *effect, int index, const Vector3 *position,
                 const Vector3 *vector) {
    effect->m_impl->fn_800A2F74(index, position, vector);
}

void fn_800A2978(Player::Effect *effect, void *payload) {
    effect->m_impl->fn_800A2F48(payload);
}

void fn_800A2920(Player::Effect *effect, int arg1) {
    effect->m_impl->fn_800A2920(arg1);
}

void fn_800A28EC(Player::Effect *effect) {
    effect->m_impl->fn_800A28EC();
}

void fn_800A28B0(Player::Effect *effect) {
    effect->m_impl->fn_800A28B0();
}

boost::weak_ptr<EffectElement> fn_800A2854(Player::Effect *effect, PlayerMotion::Node node,
                                           int id) {
    return fn_800A2814(effect, effect->m_impl->m_player->m_motion->GetNode(node)->matrix, id);
}

boost::weak_ptr<EffectElement> fn_800A2814(Player::Effect *effect, const Matrix34 *matrix, int id) {
    return fn_801D2C28(0, matrix, id, effect->m_impl->m_player->field_0x60 + 1);
}

boost::weak_ptr<EffectElement> fn_800A27D4(Player::Effect *effect, const Vector3 *position,
                                           const Vector3 *vector, int id) {
    /* position must be non-null (unchecked, inferred precondition): fn_801D2AFC takes it by
     * reference. */
    return fn_801D2AFC(0, *position, vector, id, effect->m_impl->m_player->field_0x60 + 1);
}

boost::weak_ptr<EffectElement> fn_800A2794(Player::Effect *effect, const Vector3 *position,
                                           const UnkRotation3 *rotation, int id) {
    return fn_801D2B38(0, position, rotation, id, effect->m_impl->m_player->field_0x60 + 1);
}

boost::weak_ptr<EffectElement> fn_800A2754(Player::Effect *effect, int id) {
    return fn_801D2BB0(0, id, effect->m_impl->m_player->field_0x60 + 1);
}

void fn_800A2730(int index, s32 value0, s32 value4, s32 value8, s32 valueC) {
    s_effects[index].field_0x0 = value0;
    s_effects[index].field_0x4 = value4;
    s_effects[index].field_0x8 = value8;
    s_effects[index].field_0xC = valueC;
}

void fn_800A26F0(int index) {
    s_effects[index] = s_defaultEffects[index];
}

UnkObject_800A26E0::UnkObject_800A26E0() : field_0x0(0), field_0x4(0) {}

UnkObject_800A26E0::~UnkObject_800A26E0() {}

UnkObject_80079BA4::~UnkObject_80079BA4() {}
