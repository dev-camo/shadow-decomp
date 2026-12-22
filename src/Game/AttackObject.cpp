/* AttackObject and FlyingObject (classes described in Game/AttackObject.h). File name inferred
 * from the classes. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The callbacks it hands to the probe's attack object are boost::function objects built with
 * boost::bind(&AttackObject::method, this, _1); their manager, invoker and copy functions come
 * from the boost headers. */
/* Matching workaround: nothing here uses CharaColliBaseCharInfo.h's declarations; its stand-in
 * inline function (see that header) emits the CharaColliBase RTTI record, its name and the unused
 * base list that start this unit's .sdata, .rodata and .data (without the include they are
 * missing). Revisit when the original inline function or a real caller is recovered. */
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/AttackObject.h"
#include "Game/CharInfo.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::Collision::CollisionResult;

AttackObject::AttackObject(const AttackObjectParams &params)
    : m_rotation(0.0f, 0.0f, 0.0f), field_0x28(0.0f, 0.0f, 0.0f), m_params(params) {
    if (m_params.field_0x0 < 0.0f) {
        m_params.field_0x0 = 1.0f / 60.0f;
    }
    field_0x6C = 0.0f;
    field_0x70 = false;
    m_position = field_0x10 = m_params.field_0x20;
    m_rotation = field_0x28 = m_params.field_0x2C;
    field_0x71 = 0;
    field_0x72 = 0;
    field_0x74 = 0;

    if (m_params.field_0x4 != 0) {
        m_probe = WorldSingleton::Instance()->fn_800C86A8(m_params.field_0x4, m_position,
                                                          m_rotation, m_params.field_0x8,
                                                          m_params.field_0xC, 0, lbl_805EE698);

        if (m_probe) {
            boost::weak_ptr<CharaColliAttack> attackWeak =
                WorldSingleton::Instance()->fn_800C4374(m_probe);

            if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
                attack->fn_80054DD0(
                    m_params.field_0x14, m_params.field_0x10, m_params.field_0x18,
                    AttackCallback(boost::bind(&AttackObject::fn_80198EB8, this, _1)),
                    AttackCallback(boost::bind(&AttackObject::fn_80198EB4, this, _1)));

                if (m_params.field_0x1C != 6) {
                    attack->fn_80096B64(
                        m_params.field_0x1C,
                        AttackCallback(boost::bind(&AttackObject::fn_80198E80, this, _1)));
                }
            }
        }
    }
}

AttackObject::~AttackObject() {
    fn_80198F24();
}

void AttackObject::fn_80198F24() {
    if (m_probe) {
        WorldSingleton::Instance()->fn_800C78B0(&m_probe);
    }
}

void AttackObject::fn_80198EB8(AttackCallbackParam &param) {
    param.field_0x34 = (param.field_0x18 - m_position).Normalized();
    fn_80190FA0(param);
}

void AttackObject::fn_80198EB4(AttackCallbackParam &param) {}

void AttackObject::fn_80198E80(AttackCallbackParam &param) {
    param.field_0x54 = 5;
    fn_80190FCC(param);
}

int AttackObject::fn_80198DD8() {
    int result = 0;
    UnkWorld_80020D40 *world = ProbeWorldSingleton::Instance();
    Line segment(field_0x10, m_position);
    CollisionResult *node = world->fn_80021E24(&segment, 1, 6, 0, 0);

    if (node != 0) {
        /* The hit is read before GetRangeFlags is called, as in the original (USA (GUPE8P)
         * 0x80198E30). */
        UnkProbeHit_8001E9BC *hit = node->GetHit();

        result = fn_80190FF8(hit, node->GetRangeFlags());
        delete node;
    }
    return result;
}

void AttackObject::fn_80198D84() {
    field_0x6C += lbl_8057D6A0.field_0xC.field_0x14;
    if (field_0x6C > m_params.field_0x0) {
        fn_80198D58();
    }
}

void AttackObject::fn_80198D58() {
    fn_80190F94();
}

void FlyingObject::fn_80198BE0(float dt) {
    fn_80198D84();
    if (field_0x8C.field_0x14 >= 0) {
        fn_80190F88();
    }
    field_0x10 = m_position;

    Vector3 move(0.0f, 0.0f, dt * -fn_80190F8C());
    move = RotateZ(move, m_rotation.z);
    move = RotateX(move, m_rotation.x);
    move = RotateY(move, m_rotation.y);
    m_position += move;

    if (field_0x8C.field_0xC != 0.0f) {
        m_position.y -= field_0x8C.field_0xC * dt;
    }
    if (field_0x8C.field_0x10 & 1) {
        fn_80198DD8();
    }
    if (m_probe) {
        m_probe->SetPosition(m_position);
        m_probe->SetRotation(m_rotation);
    }
}
