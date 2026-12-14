/* Game/Npc.cpp (file name inferred from Player::Npc::Npc RTTI; USA (GUPE8P)
 * 0x800735D0..0x800746E0). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first).
 *
 * NonMatching: 58/64 functions (4,300/4,368 code bytes) match across all three regions. Two
 * residuals remain:
 * 1. Six inherited inline virtuals (PlayerBase::fn_800735F8/FC/3600/3604 +
 *    weak_ptr<PickupCharInfo>() + CharInfo::fn_80073634(), 68 bytes total) are declared without
 *    inline bodies in PlayerBase.h and CharInfo.h, so this file does not emit them; giving them
 *    their bodies there would make every other unit that emits a vtable using them emit its own
 *    weak copies too.
 * 2. .sbss (USA 0x805EE338..0x805EE348): the original holds the init guards of fn_80074470 and
 *    fn_80074194 (0x805EE338, 0x805EE339), fn_80074470's pointer (0x805EE33C),
 *    Singleton<UnkObject_802E4908, CreateStatic<UnkObject_802E4908> >::s_instance (0x805EE340,
 *    from an unrecovered header include), and the dynamic_cast_tag byte (0x805EE344), while
 *    fn_80074194's pointer lives outside this file at USA 0x805EE2E8. This build emits both
 *    function-local pointers first (including fn_80074194's), followed by the two guards and the
 *    tag byte, and omits the UnkObject_802E4908 s_instance. */
#include "Game/Npc.h"
#include "Game/HintController.h"
#include "Game/Mission.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerExecuter.h"
#include "Game/PlayerManage.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkManager_80074470.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>
#include "layout_check.h"

/* Matching workaround: fn_80074470 and fn_80074194 have the Singleton<T, CreateStatic<T> >::Instance
 * shape, but callers across the codebase call them through their extern "C" declarations. Keeping
 * these extern "C" inline definitions here preserves the .bss layout (both registration records
 * and static objects) and avoids migrating all callers at once, at the cost of emitting both
 * function-local s_instance pointers in .sbss before the init guards (whereas a class-template
 * static data member is emitted after them, and fn_80074194's original pointer lives outside this
 * file at USA 0x805EE2E8). Revisit when fn_80074470 and fn_80074194 move to
 * Singleton<T, CreateStatic<T> >::Instance() across their callers. */
extern "C" inline UnkManager_80074470 *fn_80074470(void) {
    static UnkManager_80074470 *s_instance;
    if (s_instance == NULL) {
        s_instance = Sonicteam::System::CreateStatic<UnkManager_80074470>::Create();
    }
    return s_instance;
}

extern "C" inline UnkManager_80074194 *fn_80074194(void) {
    static UnkManager_80074194 *s_instance;
    if (s_instance == NULL) {
        s_instance = Sonicteam::System::CreateStatic<UnkManager_80074194>::Create();
    }
    return s_instance;
}

/* Matching workaround: keeping inline on fn_80074200 and fn_800740E4 keeps them weak and places
 * them at their original positions (USA 0x800740E4 and 0x80074200); without inline they become
 * global and move to the end of .text, reordering 34 pairs of functions. Revisit when their
 * owning classes define them as inline members. */
extern "C" inline boost::shared_ptr<Player::Behavior::Behavior>
fn_80074200(Player::Executer *executer) {
    return executer->m_behavior;
}

extern "C" inline boost::weak_ptr<Mission::Mission> fn_800740E4(UnkManager_8006D6A8 *manager,
                                                                int id) {
    return manager->field_0x8[id];
}

namespace Player {
namespace Npc {

class UnkNpcState_800745C8 {
  public:
    UnkNpcState_800745C8(int arg0);
    ~UnkNpcState_800745C8();

    bool fn_8007435C(const boost::shared_ptr<PlayerBase> &self,
                     const boost::weak_ptr<CharInfo> &other);

    /* 0x00 */ UnkBitFlags_80014E04 field_0x0;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ float field_0x8;
    /* 0x0C */ float field_0xC;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ int field_0x18;
    /* 0x1C */ boost::weak_ptr<PlayerBase> field_0x1C;
};
CHECK_SIZEOF(UnkNpcState_800745C8, 0x24);

UnkNpcState_800745C8::UnkNpcState_800745C8(int arg0) : field_0x0(), field_0x4(arg0), field_0x1C() {
    field_0x8 = 1.0f;
    field_0xC = 400.0f;
    field_0x10 = 100.0f;
    field_0x14 = 0.0f;
    field_0x18 = 0;
}

/* Matching workaround: auto_inline around this destructor keeps
 * boost::checked_delete<UnkNpcState_800745C8> out of line (USA (GUPE8P) 0x800742D8, 0x24 bytes)
 * and keeps ~scoped_ptr<UnkNpcState_800745C8> at 0x4C bytes (0x8007428C); without it
 * checked_delete is inlined into ~scoped_ptr (0x50 bytes). Same pattern as Game/PlayerManage.cpp
 * and Game/NpcHand.cpp. */
#pragma auto_inline on
UnkNpcState_800745C8::~UnkNpcState_800745C8() {}
#pragma auto_inline reset

bool UnkNpcState_800745C8::fn_8007435C(const boost::shared_ptr<PlayerBase> &self,
                                       const boost::weak_ptr<CharInfo> &other) {
    if (other.expired()) {
        return false;
    }
    boost::shared_ptr<CharInfo> target = other.lock();
    if (fn_8040D180(self->m_position, target->m_position) > field_0x10 * field_0x10) {
        return false;
    }
    if (!self->field_0x22C->fn_800A7EEC(0) && !self->field_0x22C->fn_800A7EEC(1)) {
        return false;
    }
    if (fn_80074470()->field_0x8 != 3) {
        return false;
    }
    return true;
}

Npc::Npc(int arg0, int character, const char *name, int arg3)
    : PlayerBase(arg0, character, name), field_0x290(new UnkNpcState_800745C8(arg3)) {}

Npc::~Npc() {}

void Npc::fn_80073AD0() {
    float dt = *field_0x60;
    {
        boost::shared_ptr<Behavior::Behavior> behavior = fn_80074200(field_0x22C);
        if (fn_80073A20()) {
            if (!behavior || behavior->m_id != 0x23) {
                field_0x22C->fn_800A7F14(Behavior::InitializeArgs(0x23));
            }
        } else {
            if (!behavior || behavior->m_id == 0x23) {
                field_0x22C->fn_800A7F14(Behavior::InitializeArgs(0));
            }
        }
    }
    if (fn_80073914()) {
        if (field_0x290->field_0x8 < 1.0f) {
            field_0x290->field_0x8 += dt / 0.1f;
            if (field_0x290->field_0x8 > 1.0f) {
                field_0x290->field_0x8 = 1.0f;
            }
        }
        return;
    }
    if (field_0x290->field_0x8 > 0.0f) {
        field_0x290->field_0x8 -= dt / 0.1f;
        if (field_0x290->field_0x8 < 0.0f) {
            field_0x290->field_0x8 = 0.0f;
        }
    }
    if (!fn_80073708()) {
        boost::weak_ptr<CharInfo> nearest = fn_800A8A7C(fn_80074194(), &m_position);
        if (field_0x290->fn_8007435C(field_0x260.lock(), nearest)) {
            boost::shared_ptr<PlayerBase> player =
                boost::dynamic_pointer_cast<PlayerBase>(nearest.lock());
            fn_80073730(true);
            fn_80073664(player);
            fn_8006D6A8()->fn_8016DE3C(fn_80073A08());
            s32 &metFlag = lbl_8057D6A0.field_0xCC.field_0x8[field_0x64];
            {
                boost::weak_ptr<Mission::Mission> weakMission =
                    fn_800740E4(fn_8006D6A8(), fn_80073A08());
                boost::shared_ptr<Mission::Mission> mission = weakMission.lock();
                if (mission && !mission->Field0xCEquals(2)) {
                    mission->SetField0x14(1);
                }
            }
            fn_802F2C1C(field_0x260);
            if (metFlag == 0) {
                metFlag = 1;
                if (lbl_8057D6A0.field_0xA8.field_0x9 == 0) {
                    field_0x22C->fn_800A7F14(Behavior::InitializeArgs(0x24));
                }
            }
            field_0x290->field_0x18++;
        }
    }
}

void Npc::fn_80073AA8() {
    field_0x290->field_0x0.Reset(1);
}

void Npc::fn_80073A80() {
    field_0x290->field_0x0.Set(1);
}

bool Npc::fn_80073A20() {
    return field_0x290->field_0x0.Test(1) || field_0x290->field_0x8 >= 1.0f;
}

void Npc::fn_80073A14(int value) {
    field_0x290->field_0x4 = value;
}

int Npc::fn_80073A08() {
    return field_0x290->field_0x4;
}

void Npc::fn_800739E0() {
    field_0x290->field_0x0.Set(4);
}

bool Npc::fn_800739B8() {
    return field_0x290->field_0x0.Test(4);
}

void Npc::fn_8007398C() {
    field_0x290->field_0x8 = 1.0f;
    fn_80073964();
}

void Npc::fn_80073964() {
    field_0x290->field_0x0.Set(2);
}

void Npc::fn_8007393C() {
    field_0x290->field_0x0.Reset(2);
}

bool Npc::fn_80073914() {
    return field_0x290->field_0x0.Test(2);
}

float Npc::fn_80073908() {
    return field_0x290->field_0x8;
}

Fn8040Matrix34 Npc::fn_80073844() {
    Fn8040Matrix34 mat = fn_8040B034(m_position);
    float z = 1.5f * field_0x290->field_0x8 + 1.0f;
    float y = 1.0f - std::pow(field_0x290->field_0x8, 0.4f);
    float x = 1.5f * field_0x290->field_0x8 + 1.0f;
    Fn8040Vector3 scale;
    scale.z = z;
    scale.y = y;
    scale.x = x;
    fn_8040B790(&mat, scale);
    fn_8040B59C(&mat, fn_80016284(m_position));
    return mat;
}

void Npc::fn_80073838(float value) {
    field_0x290->field_0xC = value;
}

float Npc::fn_8007382C() {
    return field_0x290->field_0xC;
}

void Npc::fn_80073820(float value) {
    field_0x290->field_0x14 = value;
}

float Npc::fn_80073814() {
    return field_0x290->field_0x14;
}

Fn8040Vector3 Npc::fn_8007378C() {
    Fn8040Matrix34 mat = field_0x198;
    fn_8040B848(&mat, m_rotation.y);
    fn_8040B884(&mat, m_rotation.x);
    fn_8040B80C(&mat, m_rotation.z);
    return mat * Fn8040Vector3(0.0f, -fn_80073814(), 0.0f);
}

void Npc::fn_80073770(float value) {
    if (field_0x64 == 0xD) {
        value = 0.0f;
    }
    field_0x290->field_0x10 = value;
}

void Npc::fn_80073730(bool enable) {
    if (enable) {
        field_0x290->field_0x0.Set(0);
    } else {
        field_0x290->field_0x0.Reset(0);
    }
}

bool Npc::fn_80073708() {
    return field_0x290->field_0x0.Test(0);
}

int Npc::fn_800736FC() {
    return field_0x290->field_0x18;
}

bool Npc::fn_800736E4() {
    return field_0x290->field_0x18 > 0;
}

void Npc::fn_80073664(const boost::weak_ptr<PlayerBase> &target) {
    field_0x290->field_0x1C = target;
    field_0x290->field_0x0.Set(3);
}

boost::weak_ptr<PlayerBase> Npc::fn_8007363C() {
    return field_0x290->field_0x1C;
}

bool Npc::fn_80078B4C() {
    return false;
}

bool Npc::fn_80078B44() {
    return false;
}

bool Npc::fn_80078B3C() {
    return true;
}

bool Npc::fn_80078B34() {
    return true;
}

bool Npc::fn_80078B2C() {
    return true;
}

} // namespace Npc
} // namespace Player
