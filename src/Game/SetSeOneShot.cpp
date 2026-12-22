/* SetSeOneShot (class name from RTTI; the gadget's descriptor is "SET_SE_ONESHOT"). File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
/* Matching workaround: TNumEdit.h and CharaColliBaseCharInfo.h are included for the RTTI data that
 * their never-called stand-in functions emit (see TNumEdit.h); this file uses neither class.
 * TNumEdit.h comes first, in the order their names appear in the unit's .data, .sdata and .rodata.
 * Revisit when the original inline functions behind that data are found. */
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/SetSeOneShot.h"
#include "Game/CharInfo.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::Collision::CollisionResultList;

const char *SetSeOneShot::s_name = "SetSeOneShot";

SetSeOneShot::SetSeOneShot(Task *parent, UnkGadgetOwner_800C9CD0 *owner) : Gadget(parent, owner) {
    m_name = s_name;
    m_charInfo = fn_8015CD90(0x97, 4);
    ReadOwner(owner);
    CreateCollision();
}

SetSeOneShot::~SetSeOneShot() {}

void SetSeOneShot::Create(UnkGadgetOwner_800C9CD0 *owner) {
    new SetSeOneShot(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), owner);
}

void SetSeOneShot::UpdateBody(float dt) {
    bool active = true;

    if (m_comId != 0 && fn_8016904C(UnkManager_800CB69C::Instance(), m_comId) == 1) {
        active = false;
    }

    if (active) {
        CollisionResultList *hits = m_probe->GetHits();

        if (hits != 0) {
            for (UnkProbeIterator_80027374 iterator(hits->fn_8001EE04());
                 iterator != hits->fn_8001EDEC(); fn_80027374(&iterator, 0)) {
                boost::shared_ptr<CharInfo> charInfo =
                    fn_800C4568(WorldSingleton::Instance(), fn_800587A0(&iterator.node->target))
                        .lock();

                if (charInfo.get() != 0 && charInfo->fn_80078B4C()) {
                    if (m_params.type == 1) {
                        if (!m_played) {
                            fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(),
                                        m_params.seId, &m_charInfo->m_position, 0, 1);
                        }
                        m_played = true;
                        return;
                    } else if (m_params.type == 0) {
                        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), m_params.seId,
                                    &m_charInfo->m_position, 0, 1);
                        fn_800C9B34(m_owner);
                        m_flags |= 1;
                        return;
                    }
                }
            }
        }
    }

    m_played = false;
}

void SetSeOneShot::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    SetSeOneShotParams previous = m_params;

    ReadOwner(owner);
    if (m_params.rangeType != previous.rangeType) {
        CreateCollision();
    } else {
        m_probe->SetSize(m_params.colliParam0, -2, m_params.colliParam1, m_params.colliParam2);
    }
    m_probe->UnkSlot26();
}

void SetSeOneShot::ReadOwner(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9F14(owner, &m_charInfo->m_position);
    fn_800C9ED4(owner, &m_charInfo->m_rotation);
    fn_800C9E50(owner, &m_comId);
    fn_800C9DBC(owner, &m_params, sizeof(m_params));
    m_played = false;
}

void SetSeOneShot::CreateCollision() {
    m_probe.reset();

    switch (m_params.rangeType) {
    case 0:
        m_probe = fn_800C7DEC(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(m_charInfo),
                              m_params.colliParam0, 0x50100, 0x10, 0, &lbl_805E07A0);
        break;
    case 1: {
        /* Named: the original builds the half extents before the weak pointer argument. */
        Fn8040Vector3 halfExtents(m_params.colliParam0, m_params.colliParam1, m_params.colliParam2);

        m_probe = fn_800C7C34(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(m_charInfo),
                              halfExtents, 0x50100, 0x10, 0, &lbl_805E07A0, &lbl_805E07B8, 0);
        break;
    }
    case 2:
        m_probe = fn_800C78D4(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(m_charInfo),
                              0x50100, 0x10, 0, &lbl_805E07A0, lbl_805E07B8, 0,
                              m_params.colliParam2, m_params.colliParam0);
        break;
    case 3:
        m_probe = fn_800C7A84(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(m_charInfo),
                              m_params.colliParam2, m_params.colliParam0, 0x50100, 0x10, 0,
                              &lbl_805E07A0, &lbl_805E07B8, 0);
        break;
    default:
        m_probe.reset();
        break;
    }
}

/* The value labels of "TYPE", "RangeType" and "ColliParam0" to "ColliParam2" (by range type). */
static const char *s_typeLabels[2] = {"Type:OnlyOnce", "Type:CallAgain"};
static const char *s_rangeTypeLabels[4] = {"Range:Sphare", "Range:Box", "Range:Capsule",
                                           "Range:Cylinder"};
static const char *s_colliParam0Labels[4] = {"Radius", "HalfLengthX", "Radius", "Radius"};
static const char *s_colliParam1Labels[4] = {"Not Used", "HalfLengthY", "Not Used", "Not Used"};
static const char *s_colliParam2Labels[4] = {"Not Used", "HalfLengthZ", "HalfLength", "HalfLength"};

/* The label callback of every entry of the descriptor's table: "SEID" for the first entry, the
 * value's label for "TYPE" and "RangeType", and for the "ColliParam" entries the label for the
 * last "RangeType" value that it labelled (behaviour inferred). It also keeps the last "TYPE"
 * value, which no label uses. The values index the label arrays unchecked: only the table's
 * limits (1 and 3) keep them in range. */
static const char *fn_8033CFF8(UnkParamCursor_800CBC20 *cursor) {
    static s32 s_type = 0;
    static s32 s_rangeType = 0;

    if (cursor->m_index == 0) {
        return "SEID";
    } else if (cursor->m_index == 1) {
        s_type = cursor->m_value;
        return s_typeLabels[s_type];
    } else if (cursor->m_index == 2) {
        s_rangeType = cursor->m_value;
        return s_rangeTypeLabels[s_rangeType];
    } else if (cursor->m_index == 3) {
        return s_colliParam0Labels[s_rangeType];
    } else if (cursor->m_index == 4) {
        return s_colliParam1Labels[s_rangeType];
    } else if (cursor->m_index == 5) {
        return s_colliParam2Labels[s_rangeType];
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {3, "SEID", 0, 0, 0xFFFFF, 0.0f, 0.0f, 0.0f, fn_8033CFF8, 0},
    {1, "TYPE", 0, 0, 1, 0.0f, 0.0f, 0.0f, fn_8033CFF8, 0},
    {1, "RangeType", 0, 0, 3, 0.0f, 0.0f, 0.0f, fn_8033CFF8, 0},
    {4, "ColliParam0", 0, 0, 0, 10.0f, 0.0f, 65536.0f, fn_8033CFF8, 0},
    {4, "ColliParam1", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_8033CFF8, 0},
    {4, "ColliParam2", 0, 0, 0, 0.0f, 0.0f, 65536.0f, fn_8033CFF8, 0},
    {0},
};

GadgetTypeInfo lbl_8055DA88 = {
    "SET_SE_ONESHOT", 0, 0, SetSeOneShot::Create, 0, 0, 0x2598, 1, 0, 10, s_paramInfo,
};
