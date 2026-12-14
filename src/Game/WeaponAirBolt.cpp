/* Weapon::AirBolt::AirBolt (class and namespace names from RTTI, with Weapon::WeaponLockonBase as
 * its direct base). File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/WeaponAirBolt.h"
#include "Game/AngleConversion.h"
#include "Game/DebugDisp.h"
#include "Game/EffectElement.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace {

/* Matching workaround: as in WeaponItem.cpp, an inline helper is inferred for this product.
 * Measured control with a direct fn_8001E044(m_muzzleMatrices[6], fn_8040B138(fn_8000AB90(180.0f)))
 * call (GUPE8P) keeps the 304-byte size and stack layout but swaps the two argument-setup
 * instructions before the m_effectMatrix assignment at +0x80/+0x84 (addi r4, r1, 0x48 before
 * addi r3, r31, 0x40 instead of r3 before r4). Binding a named local also swaps the two temporary
 * stack slots (r1+0x18 and r1+0x48). Revisit when Fn8040Matrix34's original operator* is
 * identified. */
inline Fn8040Matrix34 MultiplyMatrix(const Fn8040Matrix34 &left, const Fn8040Matrix34 &right) {
    return fn_8001E044(left, right);
}

} // namespace

namespace Weapon {
namespace AirBolt {

static UnkDebugColor_802E0E84 s_lockonColor(0, 0, 0, 0);

AirBolt::AirBolt(const boost::weak_ptr<CharInfo> &owner, Fn8040Matrix34 *matrices)
    : WeaponLockonBase(owner, 6, 0x44), m_muzzleMatrices(matrices) {
    fn_8005F830(s_lockonColor);
}

AirBolt::~AirBolt() {
    if (!m_lockonEffect.expired()) {
        m_lockonEffect.lock()->ClearFlags(1);
    }
}

void AirBolt::Update(float dt) {
    WeaponLockonBase::fn_8005FAF0(dt);
    fn_8005F854(&m_muzzleMatrices[6], lbl_8051DD8C.field_0x10);
    fn_8005FACC(dt);
    if (fn_8005F8C8()) {
        const Fn8040Matrix34 &prod =
            MultiplyMatrix(m_muzzleMatrices[6], fn_8040B138(fn_8000AB90(180.0f)));
        m_effectMatrix = prod;
        if (m_lockonEffect.expired()) {
            m_lockonEffect = fn_801D2C28(0, &m_effectMatrix, 0x21B, 0);
        }
    } else if (!m_lockonEffect.expired()) {
        m_lockonEffect.lock()->SetFlags(0x10);
        m_lockonEffect.reset();
    }
}

float AirBolt::fn_80276BE4(const boost::shared_ptr<LockonTarget> &target, int frameIndex) {
    Fn8040Matrix34 *matrix = &m_muzzleMatrices[frameIndex];
    {
        const UnkParams_80051D10 &params = fn_800690E4(this, matrix, target);
        lbl_8051DD8C.create(&params);
    }
    fn_802CCDDC(matrix);
    fn_8005F878(1);
    return 0.25f;
}

void AirBolt::fn_80276BB4() {
    fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x2020, 0, 0);
}

void AirBolt::fn_802CCDDC(Fn8040Matrix34 *matrix) {
    Fn8040Vector3 pos(fn_8040FB08(matrix));
    fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x201E, &pos, 0, 1, 0, 0);
}

boost::shared_ptr<WeaponLockonBase> AirBolt::Create(const boost::weak_ptr<CharInfo> &owner,
                                                    Fn8040Matrix34 *matrices) {
    boost::shared_ptr<WeaponLockonBase> weapon(new AirBolt(owner, matrices));
    return weapon;
}

} // namespace AirBolt
} // namespace Weapon
