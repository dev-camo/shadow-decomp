/* Player::Shadow::Electric: the task that keeps Shadow's electric effect on the player while
 * Player::Effect requests it (file name from the class name; the original file name is unknown). */
#include "Game/PlayerShadowElectric.h"
#include "Game/EffectElement.h"
#include "Game/MinMax.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerMotion.h"
#include "boost/weak_ptr.hpp"

namespace Player {
namespace Shadow {

/* The electric effect of one player (class and member names inferred). The intensity rises to 1
 * over 0.3 s while the effect runs and falls to 0 over 0.3 s after Electric::End. */
class Electric::Impl {
  public:
    /* Lifecycle states stored in m_state (inferred; kept as int because the PS2 release SLUS-21261
     * loads m_state as a 4-byte word at 0x54FA58). */
    enum State { STATE_INIT = 0, STATE_ACTIVE = 1, STATE_FADE_OUT = 2 };

    /* Creates the effect and starts the player's motion blend 0xC over 5 (inferred). The
     * player's motion task (0x230) must be non-null (unchecked). m_slot is left for the owning
     * Electric to set. */
    Impl(const boost::shared_ptr<PlayerBase> &player);
    /* Stops the effect, resets the status bit Electric and, when the player has a motion task,
     * passes 1 to its fn_800AA58C. */
    ~Impl();

    /* Advances the state: STATE_INIT moves to STATE_ACTIVE; STATE_ACTIVE raises the intensity;
     * STATE_FADE_OUT lowers it and returns FadeOut's result. In STATE_INIT and STATE_ACTIVE the
     * status bit Electric is set, the effect follows the player's first motion matrix, and the
     * result is true. */
    bool Update(float dt);
    /* Lowers the intensity and returns false once the effect has expired and the intensity is at
     * or below 0. */
    bool FadeOut(float dt);
    /* Clears the old effect's ELEMENT_ACTIVE flag and creates effect 0x1D6 through the player's
     * effect task (0x23C). */
    void StartEffect();
    /* Requests the effect to stop when it still exists. */
    void StopEffect();
    /* Attaches the effect to the matrix of the player's first motion record when the effect,
     * the motion task, the record and its matrix all exist. */
    void UpdateEffectMatrix();

    /* 0x00 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
    /* 0x08 */ Electric **m_slot;
    /* 0x0C */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x14 */ float m_intensity;
    /* 0x18 */ int m_state;
};
CHECK_SIZEOF(Electric::Impl, 0x1C);

Electric::Impl::Impl(const boost::shared_ptr<PlayerBase> &player) : m_player(player) {
    m_intensity = 0.0f;
    StartEffect();
    m_player->field_0x230->fn_8006CB7C(0xC, 5.0f);
    m_state = STATE_INIT;
}

Electric::Impl::~Impl() {
    StopEffect();
    m_player->m_status.Reset(PlayerStatus::Electric);
    if (m_player->field_0x230) {
        m_player->field_0x230->fn_800AA58C(1.0f);
    }
}

bool Electric::Impl::Update(float dt) {
    if (m_state != STATE_FADE_OUT) {
        m_player->m_status.Set(PlayerStatus::Electric);
    }

    switch (m_state) {
    case STATE_INIT:
        m_state = STATE_ACTIVE;
        break;
    case STATE_ACTIVE:
        m_intensity += dt / 0.3f;
        m_intensity = Min(m_intensity, 1.0f);
        break;
    case STATE_FADE_OUT:
        return FadeOut(dt);
    }

    UpdateEffectMatrix();
    return true;
}

bool Electric::Impl::FadeOut(float dt) {
    m_intensity -= dt / 0.3f;
    m_intensity = Max(m_intensity, 0.0f);
    if (m_effect.expired() && m_intensity <= 0.0f) {
        return false;
    }
    return true;
}

void Electric::Impl::StartEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
    m_effect = fn_800A2754(m_player->field_0x23C, 0x1D6);
}

void Electric::Impl::StopEffect() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
}

void Electric::Impl::UpdateEffectMatrix() {
    if (!m_effect.expired() && m_player->field_0x230) {
        UnkMotionRecord_800AAB74 *motion = m_player->field_0x230->fn_800AA760(0);
        if (motion && motion->field_0x0) {
            m_effect.lock()->SetBaseMatrix(*motion->field_0x0);
        }
    }
}

Electric::Electric(Task *parent, const boost::shared_ptr<PlayerBase> &player, Electric **slot)
    : Task(parent), m_impl(new Impl(player)) {
    m_name = "Electric";
    m_impl->m_slot = slot;
    if (m_impl->m_slot) {
        *m_impl->m_slot = this;
    }
}

Electric::~Electric() {
    if (m_impl->m_slot) {
        *m_impl->m_slot = 0;
    }
}

void Electric::Update(float dt) {
    if (!m_impl->Update(dt)) {
        Finish();
    }
}

void Electric::End() {
    if (m_impl->m_slot) {
        *m_impl->m_slot = 0;
        m_impl->m_slot = 0;
    }
    m_impl->m_player->m_status.Reset(PlayerStatus::Electric);
    m_impl->m_state = Impl::STATE_FADE_OUT;
    m_impl->StopEffect();
}

} // namespace Shadow
} // namespace Player
