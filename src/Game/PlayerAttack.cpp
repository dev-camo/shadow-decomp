/* Player::Attack and Player::AttackImpl (USA (GUPE8P) 0x800778B8..0x80078B2C). Class names from
 * RTTI (Player::Attack at 0x804AF648; Player::AttackImpl from the bound callback RTTI at
 * 0x804AF57C). Method names and AttackParam / AttackCallbackHolder field names are inferred.
 *
 * NonMatching (all three regions): all 56/56 functions have 100.00% matching instructions across
 * USA (GUPE8P), Japan (GUPJ8P) and PAL (GUPP8P). The sole residual is function order: the 8-byte
 * weak copy of boost::scoped_ptr<Player::AttackImpl>::operator->() (USA 0x80077900) sits between
 * fn_800778DC and fn_80077908 in the original, whereas MWCC emits it after fn_80077974 here (the
 * only surviving function that calls operator->() out of line). An unreferenced, linker-stripped
 * Player::Attack method defined between fn_80077908 and fn_800778DC (such as a setter for the
 * otherwise unwritten m_effect member) likely triggered its earlier emission. */
#include "Game/PlayerAttack.h"
#include "Game/CharaColliAttack.h"
#include "Game/UnkAttackList_8005A8C0.h"
#include "Game/CharaColliBase.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharInfo.h"
#include "Game/EffectElement.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerOption.h"
#include "Game/Task.h"
#include "Game/UnkObject_80169BB0.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;

namespace {

/* Parameters for each attack kind (inferred; 12 entries in s_attackParams). */
struct AttackParam {
    /* 0x00 */ int boneIndex;
    /* 0x04 */ float radius;
    /* 0x08 */ int flags;
    /* 0x0C */ float power;
    /* 0x10 */ int optionIndex;
};
CHECK_SIZEOF(AttackParam, 0x14);

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the original startup float
 * initializer expression (unknown) that stores the 12 radii into s_attackParams in __sinit
 * (same pattern as PlayerControlUserInput.cpp and PlayerBarrierHeatEffect.cpp). Revisit when
 * the original initializer is identified. */
static AttackParam s_attackParams[12] = {
    {5, UnkStartupFloat_800E2570(5.0f).value, 1, 1.0f, 0},
    {3, UnkStartupFloat_800E2570(5.0f).value, 1, 1.0f, 0},
    {9, UnkStartupFloat_800E2570(5.0f).value, 1, 1.0f, 0},
    {7, UnkStartupFloat_800E2570(5.0f).value, 1, 1.0f, 0},
    {0, UnkStartupFloat_800E2570(7.0f).value, 2, 2.0f, 0},
    {11, UnkStartupFloat_800E2570(7.0f).value, 4, 2.0f, 0},
    {11, UnkStartupFloat_800E2570(8.0f).value, 4, 2.0f, 0},
    {11, UnkStartupFloat_800E2570(8.0f).value, 8, 2.0f, 0},
    {2, UnkStartupFloat_800E2570(15.0f).value, 1, 1.0f, 0},
    {12, UnkStartupFloat_800E2570(8.0f).value, 1, 1.0f, 0},
    {11, UnkStartupFloat_800E2570(8.0f).value, 16, 12.0f, 1},
    {11, UnkStartupFloat_800E2570(100.0f).value, 512, 2.0f, 1},
};

/* Wrapper around AttackCallback at AttackImpl +0x24 (name and method names inferred). Its
 * constructor, destructor, assignment, Clear, IsSet and Invoke copies are emitted in this TU
 * (distinct from UnkAttackCallback_8005A98C whose copies live in earlier TUs). */
class AttackCallbackHolder {
  public:
    AttackCallbackHolder() {}
    ~AttackCallbackHolder() {}

    AttackCallbackHolder &operator=(const AttackCallback &callback) {
        m_callback = callback;
        return *this;
    }

    AttackCallbackHolder &Clear() {
        m_callback.clear();
        return *this;
    }

    bool HasCallback() const {
        return !m_callback.empty();
    }

    bool IsSet() const {
        return HasCallback();
    }

    void Invoke(AttackCallbackParam &param) {
        if (!m_callback.empty()) {
            m_callback(param);
        }
    }

    /* 0x0 */ AttackCallback m_callback;
};
CHECK_SIZEOF(AttackCallbackHolder, 0xC);

} // namespace

namespace Player {

/* Player::AttackImpl (class name from bound callback RTTI): owns the active attack probe, weak
 * references to its CharaColliAttack and optional EffectElement, the current attack kind, the
 * hit callback wrapper, and the active power value. */
class AttackImpl {
  public:
    explicit AttackImpl(const boost::shared_ptr<PlayerBase> &player);
    ~AttackImpl();
    void Update();
    void Start(int kind);
    void End();
    void SetRadius(float radius);
    void SetCallback(const AttackCallback &callback);
    void ClearCallback();
    void OnHitBefore(AttackCallbackParam &param);
    void OnHitAfter(AttackCallbackParam &param);
    void UpdateTransform();
    void CreateCollision();
    void DestroyCollision();
    void SetCollisionPosition(const Fn8040Vector3 *position);

    /* Matching workaround: inline setter keeps boost::scoped_ptr<AttackImpl>::operator-> out of
     * line in fn_80077974 (USA (GUPE8P) 0x80077900); a direct member store expands operator-> in
     * place. Accessor name is inferred; revisit when the original interface is identified. */
    void SetPower(float power) {
        m_power = power;
    }

    /* 0x00 */ boost::shared_ptr<PlayerBase> m_player;
    /* 0x08 */ boost::shared_ptr<CharaColliBase> m_colli;
    /* 0x10 */ boost::weak_ptr<CharaColliAttack> m_attack;
    /* 0x18 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
    /* 0x20 */ int m_kind;
    /* 0x24 */ AttackCallbackHolder m_callback;
    /* 0x30 */ float m_power;
};
CHECK_SIZEOF(AttackImpl, 0x34);

AttackImpl::AttackImpl(const boost::shared_ptr<PlayerBase> &player) : m_player(player) {}

/* Matching workaround: pragma auto_inline on around AttackImpl::~AttackImpl keeps
 * boost::checked_delete<AttackImpl> out of line in boost::scoped_ptr<AttackImpl>::~scoped_ptr
 * under -inline noauto (without it, ~scoped_ptr expands checked_delete inline; same pattern as
 * PlayerManage.cpp, PlayerBarrier.cpp and PlayerPath.cpp). */
#pragma auto_inline on
AttackImpl::~AttackImpl() {
    DestroyCollision();
}
#pragma auto_inline reset

void AttackImpl::Update() {
    UpdateTransform();
}

void AttackImpl::Start(int kind) {
    if (!m_colli || m_kind != kind) {
        m_kind = kind;
        CreateCollision();
    }
}

void AttackImpl::End() {
    if (m_colli) {
        DestroyCollision();
    }
}

void AttackImpl::SetRadius(float radius) {
    if (m_colli) {
        m_colli->SetSize(radius, -2, 0.0f, 0.0f);
    }
}

void AttackImpl::SetCallback(const AttackCallback &callback) {
    m_callback = callback;
}

void AttackImpl::ClearCallback() {
    m_callback.Clear();
}

void AttackImpl::OnHitBefore(AttackCallbackParam &param) {
    param.field_0x50 = m_power;
    param.field_0x34 = fn_8040CEE8(param.field_0x18 - m_player->m_position);
}

void AttackImpl::OnHitAfter(AttackCallbackParam &param) {
    if ((param.field_0x54 & 1) != 0) {
        boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();
        if (attack) {
            attack->fn_800532F8(param.field_0x8);
        }
        if (s_attackParams[m_kind].optionIndex == 0) {
            fn_8034DF48(1, m_player->field_0x54);
        }
    }
    if (m_callback.IsSet()) {
        m_callback.Invoke(param);
    }
}

void AttackImpl::UpdateTransform() {
    if (m_colli && m_player->field_0x230 != NULL) {
        UnkMotionRecord_800AAB74 *record =
            m_player->field_0x230->fn_800AA760(s_attackParams[m_kind].boneIndex);
        SetCollisionPosition(&record->field_0x4);
        if (!m_effect.expired() && record->field_0x0 != NULL) {
            fn_80425E68(m_effect.lock().get(), *record->field_0x0);
        }
    }
}

void AttackImpl::CreateCollision() {
    UnkWorld_80021B08 *world = Sonicteam::System::Singleton<
        UnkWorld_80021B08, Sonicteam::System::CreateStatic<UnkWorld_80021B08> >::Instance();
    const AttackParam &param = s_attackParams[m_kind];
    boost::shared_ptr<CharaColliBase> prevColli(m_colli);
    if (m_colli) {
        DestroyCollision();
    }
    m_colli = fn_800C7EA8(world, lbl_805E07A0, param.radius, 0x40000, 3, 0,
                          m_player->field_0x254->fn_800AADA4(param.optionIndex), lbl_805E07A0);
    m_colli->SetField0x2C(1);
    m_attack = fn_800C4374(world, m_colli);
    boost::shared_ptr<CharaColliAttack> attack = m_attack.lock();
    if (attack) {
        if (prevColli) {
            boost::shared_ptr<CharaColliBaseCharInfo> prevCharInfo =
                boost::static_pointer_cast<CharaColliBaseCharInfo>(prevColli);
            attack->fn_80054C6C(fn_8005AFC0(prevCharInfo.get()));
        }
        attack->fn_80054DD0(3, param.power, param.flags,
                            boost::bind(&AttackImpl::OnHitBefore, this, _1),
                            boost::bind(&AttackImpl::OnHitAfter, this, _1));
        m_power = param.power;
        attack->fn_800532F8(fn_800959B0(m_player->field_0x248));
    }
    fn_80095AAC(m_player->field_0x248, true);
    m_player->field_0xA8.Set(0x1C);
    UpdateTransform();
}

void AttackImpl::DestroyCollision() {
    if (m_colli) {
        m_colli.reset();
    }
    if (m_player->field_0x248 != NULL) {
        fn_80095AAC(m_player->field_0x248, false);
    }
    m_player->field_0xA8.Reset(0x1C);
    if (!m_effect.expired()) {
        m_effect.lock()->RequestStop();
        m_effect.reset();
    }
}

/* position must be non-null while a collision exists (it is forwarded by reference). */
void AttackImpl::SetCollisionPosition(const Fn8040Vector3 *position) {
    if (m_colli) {
        m_colli->SetPosition(*position);
    }
}

Attack::Attack(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), field_0x28(new AttackImpl(player)) {
    m_name = "Attack";
    field_0x28->m_player->field_0x234 = this;
}

Attack::~Attack() {
    field_0x28->m_player->field_0x234 = NULL;
}

void Attack::Update(float dt) {
    (void)dt;
    field_0x28->Update();
}

} // namespace Player

extern "C" {

void fn_80077974(Player::Attack *attack, int arg0, int arg1, float arg2) {
    (void)arg1;
    int kind;
    switch (arg0) {
    case 0:
        kind = 0;
        break;
    case 1:
        kind = 1;
        break;
    case 2:
        kind = 2;
        break;
    case 3:
        kind = 3;
        break;
    case 5:
        kind = 8;
        break;
    case 6:
        kind = 9;
        break;
    default:
        kind = 4;
        break;
    }
    attack->field_0x28->Start(kind);
    attack->field_0x28->SetPower(arg2);
}

void fn_80077950(Player::Attack *attack, int arg0) {
    attack->field_0x28->Start(arg0);
}

void fn_8007792C(Player::Attack *attack) {
    attack->field_0x28->End();
}

void fn_80077908(Player::Attack *attack, float arg0) {
    attack->field_0x28->SetRadius(arg0);
}

void fn_800778DC(Player::Attack *attack, const AttackCallback &callback) {
    attack->field_0x28->SetCallback(callback);
}

void fn_800778B8(Player::Attack *attack) {
    attack->field_0x28->ClearCallback();
}

} // extern "C"
