/* Player::Shadow::Electric: the task that keeps Shadow's electric effect on the player while
 * Player::Effect requests it (file name from the class name; the original file name is unknown). */
#include "Game/PlayerShadowElectric.h"
#include "Game/EffectElement.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerEffect.h"
#include "Game/PlayerMotion.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"

/* The bounds of the effect's fade value (names inferred).
 *
 * Matching workaround: explicit_zero_data keeps the zero lower bound in .sdata, where the original
 * has it (after the upper bound); without it the variable is emitted in .sbss. Revisit when the
 * original declaration is found. */
static float s_maxIntensity = 1.0f;
#pragma explicit_zero_data on
static float s_minIntensity = 0.0f;
#pragma explicit_zero_data reset

namespace Player {
namespace Shadow {

/* The electric effect of one player (placeholder class name; member names inferred). The fade
 * value rises to 1 over 0.3 s while the effect runs and falls to 0 over 0.3 s after
 * Electric::fn_8028D834. */
class UnkElectricObject_8028DDC0 {
  public:
    /* Creates the effect and starts the player's motion blend 0xC over 5 (inferred). The
     * player's motion task (0x230) must be non-null (unchecked). m_slot is left for the owning
     * Electric to set. */
    UnkElectricObject_8028DDC0(const boost::shared_ptr<PlayerBase> &player);
    /* Stops the effect, resets bit 0x26 of the player's bit set and, when the player has a
     * motion task, passes 1 to its fn_800AA58C. */
    ~UnkElectricObject_8028DDC0();

    /* Advances the state: 0 moves to 1; 1 raises the fade value; 2 lowers it and returns
     * fn_8028DBE4's result. In states 0 and 1 bit 0x26 of the player's bit set is set, the
     * effect follows the player's first motion matrix, and the result is true. */
    bool fn_8028DC64(float dt);
    /* Lowers the fade value and returns false once the effect has expired and the value is at
     * or below 0. */
    bool fn_8028DBE4(float dt);
    /* Clears the old effect's ELEMENT_ACTIVE flag and creates effect 0x1D6 through the player's
     * effect task (0x23C). */
    void fn_8028DB58();
    /* Requests the effect to stop when it still exists. */
    void fn_8028DAE8();
    /* Attaches the effect to the matrix of the player's first motion record when the effect,
     * the motion task, the record and its matrix all exist. */
    void fn_8028DA64();

    /* 0x00 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
    /* 0x08 */ Electric **m_slot;
    /* 0x0C */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x14 */ float m_intensity;
    /* 0x18 */ int m_state;
};
CHECK_SIZEOF(UnkElectricObject_8028DDC0, 0x1C);

UnkElectricObject_8028DDC0::UnkElectricObject_8028DDC0(const boost::shared_ptr<PlayerBase> &player)
    : m_player(player) {
    m_intensity = 0.0f;
    fn_8028DB58();
    m_player->field_0x230->fn_8006CB7C(0xC, 5.0f);
    m_state = 0;
}

/* Matching workaround: #pragma auto_inline on keeps
 * boost::checked_delete<UnkElectricObject_8028DDC0> out of line in scoped_ptr::~scoped_ptr under
 * -inline noauto (same pattern as AirWingCamera.cpp). Revisit if a cleaner inline trigger is
 * found. */
#pragma auto_inline on
UnkElectricObject_8028DDC0::~UnkElectricObject_8028DDC0() {
    fn_8028DAE8();
    m_player->field_0xA8.Reset(0x26);
    if (m_player->field_0x230) {
        m_player->field_0x230->fn_800AA58C(1.0f);
    }
}
#pragma auto_inline reset

bool UnkElectricObject_8028DDC0::fn_8028DC64(float dt) {
    if (m_state != 2) {
        m_player->field_0xA8.Set(0x26);
    }

    switch (m_state) {
    case 0:
        m_state = 1;
        break;
    case 1:
        m_intensity += dt / 0.3f;
        m_intensity = fn_800704AC(m_intensity, s_maxIntensity);
        break;
    case 2:
        return fn_8028DBE4(dt);
    }

    fn_8028DA64();
    return true;
}

bool UnkElectricObject_8028DDC0::fn_8028DBE4(float dt) {
    m_intensity -= dt / 0.3f;
    m_intensity = fn_80070494(m_intensity, s_minIntensity);
    if (m_effect.expired() && m_intensity <= 0.0f) {
        return false;
    }
    return true;
}

void UnkElectricObject_8028DDC0::fn_8028DB58() {
    if (!m_effect.expired()) {
        m_effect.lock()->ClearFlags(::Effect::System::ELEMENT_ACTIVE);
    }
    m_effect = fn_800A2754(m_player->field_0x23C, 0x1D6);
}

void UnkElectricObject_8028DDC0::fn_8028DAE8() {
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
    }
}

void UnkElectricObject_8028DDC0::fn_8028DA64() {
    if (!m_effect.expired() && m_player->field_0x230) {
        UnkMotionRecord_800AAB74 *motion = m_player->field_0x230->fn_800AA760(0);
        if (motion && motion->field_0x0) {
            fn_80425E68(m_effect.lock().get(), *motion->field_0x0);
        }
    }
}

Electric::Electric(Task *parent, const boost::shared_ptr<PlayerBase> &player, Electric **slot)
    : Task(parent), field_0x28(new UnkElectricObject_8028DDC0(player)) {
    m_name = "Electric";
    field_0x28->m_slot = slot;
    if (field_0x28->m_slot) {
        *field_0x28->m_slot = this;
    }
}

Electric::~Electric() {
    if (field_0x28->m_slot) {
        *field_0x28->m_slot = 0;
    }
}

void Electric::Update(float dt) {
    if (!field_0x28->fn_8028DC64(dt)) {
        Finish();
    }
}

void Electric::fn_8028D834() {
    if (field_0x28->m_slot) {
        *field_0x28->m_slot = 0;
        field_0x28->m_slot = 0;
    }
    field_0x28->m_player->field_0xA8.Reset(0x26);
    field_0x28->m_state = 2;
    field_0x28->fn_8028DAE8();
}

} // namespace Shadow
} // namespace Player
