/* Game/NpcControlRestartFollow.cpp (filename from RTTI
 * "@unnamed@NpcControlRestartFollow_cpp@::NpcRestartFollow"). Teleports an NPC near the followed
 * player when a clear ground position is found and returns control to id 2. */
#include "Game/NpcControlRestartFollow.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharInfo.h"
#include "Game/Npc.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/PlayerController.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/fn_800B8000.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

using Player::PlayerBase;
using Player::Control::ControlBase;
using Player::Control::InitializeArgs;
using Player::Npc::Npc;
using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::CharaColli::CharaColliBaseCharInfo;
using SonicteamUSA::System::Collision::CollisionResult;

namespace {

bool fn_8006DC80(const UnkProbeFilterRecord *record) {
    if (record->flags & 0x40000) {
        return false;
    }
    if (record->target != NULL) {
        CharaColliBaseCharInfo *charColli = dynamic_cast<CharaColliBaseCharInfo *>(record->target);
        if (charColli != NULL) {
            boost::shared_ptr<CharInfo> info = fn_800586EC(charColli).lock();
            if (info) {
                if (info->field_0x5C == 1) {
                    return false;
                }
                if (info->field_0x5C == 2) {
                    return false;
                }
            }
        }
    }
    return (record->flags & 0x1A93) != 0;
}

/* Matching workaround: inline wrapper of fn_80079628 accepting const Fn8040Vector3 & so a
 * temporary offset can be passed portably while preserving the exact temporary stack slots (same
 * pattern as PlayerBehaviorGrind.cpp; revisit if fn_80079628 is migrated to const Fn8040Vector3 &).
 */
inline Fn8040Vector3 TransformLocalOffset(PlayerBase *player, const Fn8040Vector3 &offset) {
    return fn_80079628(player, &offset);
}

Fn8040Vector3 fn_8006DA60(const boost::weak_ptr<PlayerBase> &weakPlayer, int index) {
    RwV3d offsets[4] = {};
    offsets[0].x = 15.0f;
    offsets[0].y = 20.0f;
    offsets[0].z = 20.0f;
    offsets[1].x = -15.0f;
    offsets[1].y = 20.0f;
    offsets[1].z = 20.0f;
    offsets[2].x = 15.0f;
    offsets[2].y = 20.0f;
    offsets[2].z = -20.0f;
    offsets[3].x = -15.0f;
    offsets[3].y = 20.0f;
    offsets[3].z = -20.0f;

    boost::shared_ptr<Npc> npc = boost::dynamic_pointer_cast<Npc>(weakPlayer.lock());
    if (npc) {
        boost::shared_ptr<PlayerBase> target = npc->fn_8007363C().lock();
        if (target) {
            Fn8040Vector3 offset;
            offset = TransformLocalOffset(
                target.get(), Fn8040Vector3(offsets[index].x, offsets[index].y, offsets[index].z));
            return target->m_position + offset;
        }
        return npc->m_position;
    }
    return lbl_805E07A0;
}

class NpcRestartFollow : public ControlBase {
  public:
    NpcRestartFollow(const boost::shared_ptr<PlayerBase> &player);
    virtual ~NpcRestartFollow();
    virtual void fn_8009E1A4(int previousId, const InitializeArgs &args);
    virtual void fn_8009E17C(int nextId);
    virtual void Update(float dt);

    bool fn_8006D3B4(const boost::shared_ptr<PlayerBase> &target, Fn8040Vector3 *outPos);
    void fn_8006D360();
    void fn_8006D2B0();

    /* "NpcRestartFollow", passed to ControlBase (name inferred). */
    static const char *s_name;

    /* 0x14 */ boost::shared_ptr<Npc> m_npc;
};
CHECK_SIZEOF(NpcRestartFollow, 0x1C);

const char *NpcRestartFollow::s_name = "NpcRestartFollow";

NpcRestartFollow::NpcRestartFollow(const boost::shared_ptr<PlayerBase> &player)
    : ControlBase(player, s_name, 4) {
    m_npc = boost::dynamic_pointer_cast<Npc>(m_player);
}

NpcRestartFollow::~NpcRestartFollow() {}

void NpcRestartFollow::fn_8009E1A4(int, const InitializeArgs &) {
    m_npc->fn_80073964();
}

void NpcRestartFollow::fn_8009E17C(int) {}

} // namespace

/* Matching workaround: fn_8006D6A8 has the Singleton<UnkManager_8006D6A8,
 * CreateStatic<UnkManager_8006D6A8>>::Instance() shape, kept as extern "C" inline here so the
 * existing callers of UnkActor_800740E4.h are not migrated in this PR. Calling
 * CreateStatic<UnkManager_8006D6A8>::Create() instead of the inline helper (name inferred) keeps
 * both functions' instructions, but reorders .sbss (s_instance before the guard byte) and .bss
 * (the manager object moves after both destructor records, instead of record, object, record at
 * USA (GUPE8P) 0x80575EF0, 0x80575EFC, 0x80575F3C). Revisit when fn_8006D6A8 is migrated to
 * Singleton<UnkManager_8006D6A8, CreateStatic<UnkManager_8006D6A8>>::Instance() across all callers.
 */
static inline UnkManager_8006D6A8 *CreateUnkManager_8006D6A8() {
    static UnkManager_8006D6A8 instance;
    return &instance;
}

extern "C" inline UnkManager_8006D6A8 *fn_8006D6A8(void) {
    static UnkManager_8006D6A8 *s_instance;
    if (s_instance == NULL) {
        s_instance = CreateUnkManager_8006D6A8();
    }
    return s_instance;
}

namespace {

void NpcRestartFollow::Update(float) {
    if (m_npc->fn_80073908() >= 1.0f) {
        boost::shared_ptr<PlayerBase> target = m_npc->fn_8007363C().lock();
        if (!target) {
            fn_8006D360();
            return;
        }
        int missionSlot = fn_8006D6A8()->field_0x20;
        if (missionSlot != m_npc->fn_80073A08()) {
            fn_8006D360();
            return;
        }
        Fn8040Vector3 pos;
        if (fn_8006D3B4(target, &pos)) {
            fn_800B8000(boost::weak_ptr<CharInfo>(m_player->field_0x260), pos, target->m_rotation);
            m_npc->field_0xE8 = target->field_0xE8;
            fn_8006D2B0();
        }
    }
}

bool NpcRestartFollow::fn_8006D3B4(const boost::shared_ptr<PlayerBase> &target,
                                   Fn8040Vector3 *outPos) {
    if (!fn_8006CD78(target->field_0xA8.field_0x0, 2)) {
        return false;
    }
    if (fn_8006CD78(target->field_0xA8.field_0x0, 0x31)) {
        return false;
    }
    if (fn_8006CD78(target->field_0xA8.field_0x0, 0x10)) {
        return false;
    }
    for (int i = 0; i < 4; i++) {
        Fn8040Vector3 cand = fn_8006DA60(m_player->field_0x260, i);
        UnkPlayerRecord_800A2FC8 rec;
        fn_800935B4(&rec, cand, m_npc->field_0xE8 * -50.0f, NULL);
        if (rec.field_0x24 != 0) {
            UnkSegment_80020A20 seg(target->m_position, cand);
            CollisionResult *hit =
                fn_80021E24(ProbeWorldSingleton::Instance(), &seg, 3, 2, fn_8006DC80, NULL);
            if (hit != NULL) {
                delete hit;
            } else {
                *outPos = cand;
                return true;
            }
        }
    }
    return false;
}

void NpcRestartFollow::fn_8006D360() {
    m_npc->field_0x224->fn_8009EBA4(InitializeArgs(2));
}

void NpcRestartFollow::fn_8006D2B0() {
    m_npc->fn_8007393C();
    m_npc->field_0x224->fn_8009EBA4(InitializeArgs(2));
}

} // namespace

ControlBase *fn_8006D268(const boost::shared_ptr<PlayerBase> &player) {
    return new NpcRestartFollow(player);
}
