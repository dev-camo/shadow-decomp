/* EnemyShieldTask and EnemyShield are named by RTTI. The state names are inferred from
 * the owner's calls and the task's update. The file name is inferred. MWCC emits the
 * out-of-line bodies in reverse definition order here. */
#include "Game/Enemy/EnemyShield.h"
#include "Game/Math/AngleConversion.h"
#include "Game/Collision/CharaColliAttack.h"
#include "Game/Enemy/Enemy.h"
#include "Game/Enemy/EnemyDispFunc.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Math/ToRwMatrix.h"
#include "Game/System/Task.h"
#include "Game/GameState/GameState.h"
#include "Game/Enemy/EnemyModel.h"
#include "Game/Common/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"
#include <cmath>

class EnemyShield::Impl {
  public:
    /* The PS2 release (SLUS-21261) stores the state in one byte at 0xC.
     * See 0x3C35BC, 0x3C339C and 0x3C34D4. The GameCube and Xbox builds use a word. */
    enum State { ATTACHED = 0, DETACHED = 1, FINISHED = 2 };

    explicit Impl(Enemy *owner);
    ~Impl() {
        m_model.Release();
    }

    void CreateModel(const EnemyModelDesc &parts, int frameId);
    void Update(float dt);
    void AbsorbDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param);
    void Detach();
    void Launch();
    bool UpdateFlight(float dt);
    float GetAlpha() const;

    /* Matching workaround: the inline boundary is inferred. In USA (GUPE8P) at 0x801A7478
     * and on PS2 (SLUS-21261) at 0x3C2C10, EnemyShield::Release calls operator-> once before
     * releasing the model. Direct member access drops that call. Revisit if a copy of the
     * original method turns up. */
    void Release() {
        m_model.Release();
        m_state = FINISHED;
        m_owner = 0;
    }
    /* Matching workaround: an inferred inline member (name inferred). In EnemyShield::IsDetached
     * the PS2 release (SLUS-21261) cuts the result of the comparison to a byte and compares it with
     * false again (0x3C2C80), as for the result of a function. Revisit when a release with a copy
     * turns up. */
    bool IsDetached() const {
        return m_state >= DETACHED;
    }

    /* 0x00 */ Enemy *m_owner;
    /* 0x04 */ EnemyModel m_model;
    /* 0x0C */ State m_state;
    /* 0x10 */ float m_hp;
    /* 0x14 */ float m_timeLeft;
    /* 0x18 */ Vector3 m_position;
    /* 0x24 */ Vector3 m_velocity;
    /* 0x30 */ Angle3 m_rotation;
};
CHECK_SIZEOF_GC(EnemyShield::Impl, 0x3C);
CHECK_SIZEOF_PS2(EnemyShield::Impl, 0x50);

class EnemyShieldTask : public Task {
  public:
    EnemyShieldTask(Task *parent, const boost::shared_ptr<EnemyShield> &shield);
    virtual ~EnemyShieldTask();
    virtual void Update(float dt);

    /* 0x28 */ boost::shared_ptr<EnemyShield> m_shield;
};
CHECK_SIZEOF(EnemyShieldTask, 0x30);

EnemyShield::Impl::Impl(Enemy *owner) : m_owner(owner), m_model(), m_state(ATTACHED) {
    m_hp = 4.0f;
    m_timeLeft = 1.5f;
    m_position.Clear();
    m_velocity.Clear();
    m_rotation.Clear();
}

void EnemyShield::Impl::CreateModel(const EnemyModelDesc &parts, int frameId) {
    if (!m_owner) {
        return;
    }

    m_model.Create(m_owner->GetResourceKey(), parts, 0);
    EnemyModel *ownerModel = m_owner->m_display->GetModel();
    if (ownerModel) {
        RwFrame *frame = ownerModel->FindFrame(frameId);
        if (frame) {
            m_model.AttachTo(frame);
        }
    }
}

void EnemyShield::Impl::Update(float dt) {
    switch (m_state) {
    case ATTACHED:
        break;
    case DETACHED:
        if ((g_gameState.clock.stageFrameCount & 1) != 0) {
            m_model.Show();
        } else {
            m_model.Hide();
        }
        if (UpdateFlight(dt)) {
            m_state = FINISHED;
        }
        break;
    case FINISHED:
        return;
    }
    m_model.SetAlpha(GetAlpha());
    m_model.UpdateFrames();
}

void EnemyShield::Impl::AbsorbDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param) {
    const float previousHp = m_hp;
    if ((m_hp -= param->m_damage) <= 0.0f) {
        m_hp = 0.0f;
        Detach();
    }
    param->m_damage -= previousHp - m_hp;
    if (param->m_damage < 0.0f) {
        param->m_damage = 0.0f;
    }
}

void EnemyShield::Impl::Detach() {
    if (m_state < DETACHED) {
        Launch();
        m_state = DETACHED;
        m_owner = 0;
    }
}

void EnemyShield::Impl::Launch() {
    RwFrame *frame = m_model.GetFrame();
    if (frame) {
        Matrix34 transform = ToMatrix34(frame);
        m_position = GetTranslation(&transform);
        GetRotZXY(&m_rotation, &transform);
    }
    if (m_owner) {
        m_velocity = RotateY(Vector3(0.0f, 50.0f, 5.0f), m_owner->GetRotation().y);
    }
    m_model.Detach();
}

bool EnemyShield::Impl::UpdateFlight(float dt) {
    const Vector3 acceleration(0.0f, -60.0f, 0.0f);
    IntegrateMotion(&m_position, &m_velocity, &acceleration, 0.0f, dt);
    m_rotation.y = NormalizeAngle(m_rotation.y + dt * DegreesToRadians(100.0f));
    m_rotation.z = NormalizeAngle(m_rotation.z + dt * DegreesToRadians(30.0f));
    m_model.SetPose(m_position, m_rotation);
    if ((m_timeLeft -= dt) < 0.0f) {
        m_timeLeft = 0.0f;
        return true;
    }
    return false;
}

float EnemyShield::Impl::GetAlpha() const {
    if (m_state >= DETACHED) {
        return std::cos(0.5f * ((1.0f - m_timeLeft / 1.5f) * g_pi));
    }
    if (m_owner) {
        return m_owner->GetAlpha();
    }
    return 0.0f;
}

EnemyShieldTask::EnemyShieldTask(Task *parent, const boost::shared_ptr<EnemyShield> &shield)
    : Task(parent), m_shield(shield) {
    m_name = "EnemyShield";
}

EnemyShieldTask::~EnemyShieldTask() {}

/* The final update still applies the fade and updates the frames. The task notices
 * FINISHED on the next tick. */
void EnemyShieldTask::Update(float dt) {
    if (!m_shield || m_shield->m_impl->m_state >= EnemyShield::Impl::FINISHED) {
        Finish();
        return;
    }

    m_shield->m_impl->Update(dt);
}

EnemyShield::EnemyShield(Enemy *owner) : m_impl(new Impl(owner)) {}

EnemyShield::~EnemyShield() {}

boost::weak_ptr<EnemyShield> EnemyShield::Create(Enemy *owner, const EnemyModelDesc &parts,
                                                 int frameId) {
    boost::shared_ptr<EnemyShield> shield = boost::shared_ptr<EnemyShield>(new EnemyShield(owner));
    if (shield) {
        shield->m_impl->CreateModel(parts, frameId);
    }
    new EnemyShieldTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Enemy), shield);
    return shield;
}

void EnemyShield::AbsorbDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam *param) {
    m_impl->AbsorbDamage(param);
}

bool EnemyShield::IsDetached() const {
    return m_impl->IsDetached() != false;
}

void EnemyShield::Detach() {
    m_impl->Detach();
}

void EnemyShield::Release() {
    m_impl->Release();
}
