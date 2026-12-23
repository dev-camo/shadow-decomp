/* EggLastMech::SlotSwitch (Game/EggLastMech.h), the three switches of the boss's slot machine.
 * File name inferred from the class name in RTTI. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first).
 *
 * The callback it hands to the probe's attack object is a boost::function built with
 * boost::bind(&SlotSwitch::fn_8032EC7C, this, _1); its manager, invoker and copy functions come
 * from the boost headers. */
#include "Game/EggLastMech.h"
#include "Game/AngleConversion.h"
#include "Game/CharInfo.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharaColliBase.h"
#include "Game/EffectElement.h"
#include "Game/EffectLauncher.h"
#include "Game/EnemyDispFunc.h"
#include "Game/SharedConstants.h"
#include "Game/Target.h"
#include "Game/EnemyRender.h"
#include "Game/UnkResource_80012700.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_80038E84.h"
#include "Game/fn_801A35AC.h"
#include "Game/fn_801A4430.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace EggLastMech {

/* The parts of a switch's model: frame 13, without a parent frame. */
static const Unk801A35ACEntry s_parts[1] = {{13, -1}};

/* The model data of each switch, by index (files of resource 0x16). */
static const int s_modelFiles[3] = {6, 4, 8};

/* How fast the reel wobbles while it settles (radians a second; name inferred). */
static const float s_wobbleSpeed = 200.0f * lbl_805FAD38;

/* Matching workaround: an inferred inline helper (name inferred). In fn_8032EFE4 the matrix
 * passed to fn_802CD6F0 is computed before field_0x18 is loaded (USA (GUPE8P)
 * 0x8032F1D0-0x8032F1E4), while the next statement loads field_0x18 before its argument's call
 * (0x8032F1EC). The compiler expands an inline call in an argument before the statement's other
 * loads; the same two calls written in place come after the field_0x18 load. EggLastMech's
 * fn_802FB5C0 has the same body but is an ordinary function, called out of line at 0x80336CE4.
 * Revisit when the original declaration of the node lookup is known. */
inline Matrix34 *SlotSwitch::GetNodeMatrix() {
    return m_mech->fn_802FB5F4()->fn_801A46E4(field_0xC);
}

SlotSwitch::SlotSwitch(EggLastMech *mech, int index)
    : m_mech(mech), m_index(index), field_0xC(0x13DA - m_index) {
    field_0x38 = fn_8040EC80(0.0f, 5.0f / 6.0f);
    field_0x3C = true;
    field_0x0 = 0;

    UnkResourceManager_800122D4 *resources = UnkResourceManager_800122D4::Instance();
    unsigned int boneId = resources->GetBoneId(RESOURCE_BOSS, 0x10);
    unsigned int motionId = resources->GetMotionId(RESOURCE_BOSS, 0x19);
    field_0x18 = fn_802CDB08(RESOURCE_BOSS, Unk801A35ACDescriptor(s_parts, 1), boneId, motionId);
    field_0x18->fn_802CD638(1.0f);
    field_0x40 = static_cast<RpClump *>(resources->GetData(RESOURCE_BOSS, s_modelFiles[m_index]));

    field_0x28 = fn_801E72DC(0x400);
    field_0x28->SetFacingLimit(std::cos(fn_8000AB90(80.0f)));
    field_0x28->SetFlags(1);

    field_0x20 = WorldSingleton::Instance()->fn_800C7EA8(lbl_805E07A0, 6.0f, 0, 4, 0, lbl_805EE698,
                                                         Vector3(0.0f, 0.0f, 0.0f));
    if (field_0x20) {
        boost::weak_ptr<CharaColliAttack> attackWeak =
            WorldSingleton::Instance()->fn_800C4374(field_0x20);

        if (boost::shared_ptr<CharaColliAttack> attack = attackWeak.lock()) {
            attack->fn_80096B64(1, AttackCallback(boost::bind(&SlotSwitch::fn_8032EC7C, this, _1)));
        }
    }

    field_0x30 = fn_801D2C28(3, GetNodeMatrix(), 7, m_mech->GetField0x60() + 1);
}

SlotSwitch::~SlotSwitch() {
    if (boost::shared_ptr<Effect::System::EffectElement> effect = field_0x30.lock()) {
        effect->SetMatrixSource(0);
        effect->RequestStop();
        field_0x30.reset();
    }
}

void SlotSwitch::fn_8032EFE4() {
    int previous = static_cast<int>(field_0x38 / (1.0f / 6.0f));
    field_0x38 += (1.0f + (0.03f * m_index + 0.03f)) * m_mech->fn_8019FFE0();
    if (field_0x38 > 5.0f / 6.0f) {
        field_0x38 -= 5.0f / 6.0f;
    }
    int current = static_cast<int>(field_0x38 / (1.0f / 6.0f));

    switch (field_0x0) {
    case 0:
        field_0x0 = 1;
        break;
    case 2:
        if (current != previous && current == field_0x10) {
            m_mech->GetField0xFC()->fn_80336B1C(0x7F32);
            field_0x14 = 0.2f;
            field_0x0 = 3;
        }
        break;
    case 3:
        if ((field_0x14 -= m_mech->fn_8019FFE0()) < 0.0f) {
            field_0x14 = 0.0f;
            field_0x0 = 4;
        }
        field_0x38 = (1.0f / 6.0f) * field_0x10;
        field_0x38 +=
            (field_0x14 / 0.2f) * ((1.0f / 120.0f) * std::sin(s_wobbleSpeed * field_0x14));
        if (field_0x38 > 5.0f / 6.0f) {
            field_0x38 -= 5.0f / 6.0f;
        }
        break;
    case 4:
        field_0x38 = (1.0f / 6.0f) * field_0x10;
        break;
    }

    fn_80039B94(field_0x40, 0.0f, field_0x38);
    field_0x18->fn_802CD6F0(*GetNodeMatrix());
    field_0x18->fn_802CD824(m_mech->fn_8019FFE0());
    field_0x18->fn_802CD7E8();

    Matrix34 *matrix = field_0x18->fn_802CD560(0x4B0);
    Vector3 position(fn_8040FB08(matrix));
    Vector3 up(matrix->TransformDirection(Vector3(0.0f, 1.0f, 0.0f)));
    Vector3 forward(matrix->TransformDirection(Vector3(0.0f, 0.0f, -1.0f)));
    UnkRotation3 rotation = fn_8040F364(forward, up);
    field_0x20->SetPosition(position);
    field_0x20->SetRotation(rotation);
    if (field_0x28->TestFlags(1)) {
        fn_800CCE38(field_0x28.get(), position);
        fn_801E73B0(field_0x28.get(), forward);
    }
}

void SlotSwitch::fn_8032EEB8(int choice) {
    field_0x3C = false;
    field_0x10 = choice;
    field_0x28->ClearFlags(1);
    field_0x20->UnkSlot2(-1);
    field_0x0 = 2;

    if (boost::shared_ptr<Effect::System::EffectElement> effect = field_0x30.lock()) {
        effect->SetMatrixSource(0);
        effect->RequestStop();
        field_0x30.reset();
        field_0x30 = fn_801D2C28(3, GetNodeMatrix(), 10, m_mech->GetField0x60() + 1);
    }
}

void SlotSwitch::fn_8032ED90() {
    field_0x3C = true;

    if (boost::shared_ptr<Effect::System::EffectElement> effect = field_0x30.lock()) {
        effect->SetMatrixSource(0);
        effect->RequestStop();
        field_0x30.reset();
        field_0x30 = fn_801D2C28(3, GetNodeMatrix(), 7, m_mech->GetField0x60() + 1);
    }

    field_0x28->SetFlags(1);
    field_0x20->UnkSlot1(-1);
    field_0x0 = 0;
}

void SlotSwitch::fn_8032EC7C(AttackCallbackParam &param) {
    boost::shared_ptr<CharaColliAttack> attack = param.field_0x0.lock();
    if ((attack->field_0x40 & 8) == 0) {
        param.field_0x54 = 5;
        return;
    }

    param.field_0x54 = 1;
    field_0x18->fn_802CD68C(0x10, 0.0f);
    m_mech->GetField0xFC()->fn_80336B58(0x7F33);
    m_mech->field_0xEC->fn_80313C98(m_index);
    m_mech->fn_802FB7BC(param);
    if (m_mech->GetField0xEC()->GetField0x54()) {
        /* Alternates between messages 0xB and 0xC, starting with 0xB. */
        static int s_useFirstMessage = 0;
        s_useFirstMessage ^= 1;
        int message = 0xC;
        if (s_useFirstMessage) {
            message = 0xB;
        }
        EggLastMech::fn_802FAB88(message);
    }
}

} // namespace EggLastMech
