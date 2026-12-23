#include "Game/ElecPanel.h"
#include "Game/DebugDisp.h"
#include "Game/CharaColliAttack.h"
#include "Game/CharInfo.h"
#include "Game/GadgetCharCollision.h"
#include "Game/GadgetCharInfo.h"
#include "Game/GadgetModelInfo.h"
#include "Game/PlayerBase.h"
#include "Game/VehicleCharaColliMove.h"
#include "Game/UnkModelAtomicState.h"
#include "Game/UnkWorld_80021B08.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "Game/Singleton.h"
#include "Game/UnkGadgetOwner_800C9CD0.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/fn_8006_resource_list.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkTaskManager_8001C4F8.h"

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;
using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;
using SonicteamUSA::System::CharaColli::CharaColliBase;

typedef Singleton<UnkObject_8025BEEC, CreateStatic<UnkObject_8025BEEC> > ElecPanelDataSingleton;

static const char *s_colourLabels[4] = {"Color : Red", "Color : Yellow", "Color : Green",
                                        "Color : Blue"};
static const char *s_typeLabels[2] = {"Type : switch", "Type : move"};

/* The descriptor's label callback: names the values of the colour (entry 0) and type (entry 1)
 * parameters. */
static const char *fn_802593B0(UnkParamCursor_800CBC20 *cursor) {
    if (cursor->m_index == 0) {
        return s_colourLabels[cursor->m_value];
    } else if (cursor->m_index == 1) {
        return s_typeLabels[cursor->m_value];
    }
    return 0;
}

/* The descriptor's create callback. */
static void fn_802593F8(UnkGadgetOwner_800C9CD0 *owner) {
    new ElecPanel(UnkTaskManager_8001C4F8::Instance()->GetLayer(11), owner);
}

/* The descriptor's release callback: deletes the manager task and empties the panel data. */
static void fn_8025944C(void) {
    ElecPanelManagerTask *manager = ElecPanelDataSingleton::Instance()->field_0x2C;
    delete manager;
    ElecPanelDataSingleton::Instance()->Clear();
}

/* The descriptor's load callback: loads the model file and creates the manager task once. */
static void fn_80259494(void) {
    fn_8006B474("PANEL.BIN", 1);
    ElecPanelDataSingleton::Instance()->fn_8025BE54();
    if (ElecPanelDataSingleton::Instance()->field_0x2C == 0) {
        ElecPanelDataSingleton::Instance()->field_0x2C =
            new ElecPanelManagerTask(UnkTaskManager_8001C4F8::Instance()->GetLayer(15));
    }
}

void ElecPanelManagerTask::Update(float dt) {
    ElecPanelDataSingleton::Instance()->fn_8025B4DC();
}

ElecPanelManagerTask::~ElecPanelManagerTask() {
    ElecPanelDataSingleton::Instance()->field_0x2C = 0;
}

ElecPanelManagerTask::ElecPanelManagerTask(Task *parent) : Task(parent) {}

void UnkObject_8025BEEC::fn_8025B4DC() {
    std::set<int>::iterator group;
    for (group = field_0x20.begin(); group != field_0x20.end(); group++) {
        s32 colour = -1;
        u8 id = *group;
        std::pair<std::multimap<u8, UnkGadgetOwner_800C9CD0 *>::iterator,
                  std::multimap<u8, UnkGadgetOwner_800C9CD0 *>::iterator>
            range = field_0x0.equal_range(id);
        std::multimap<u8, UnkGadgetOwner_800C9CD0 *>::iterator owner;
        for (owner = range.first; owner != range.second; owner++) {
            std::map<UnkGadgetOwner_800C9CD0 *, ElecPanel *>::const_iterator panel =
                field_0x10.find(owner->second);
            if (panel != field_0x10.end()) {
                if (colour == -1) {
                    colour = panel->second->m_colour;
                } else if (colour != panel->second->m_colour) {
                    break;
                }
            }
        }
        if (owner == range.second) {
            fn_801690D0(UnkManager_800CB69C::Instance(), *group, 1);
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0x7236, 0, 0);
        }
    }
    field_0x20.clear();
}

void UnkObject_8025BEEC::fn_8025BE54() {
    for (int id = 1; id < 256; id++) {
        for (UnkGadgetOwner_800C9CD0 *owner = fn_800CB560(UnkOwnerManager_800C9B84::Instance(), id);
             owner != 0; owner = owner->m_next) {
            if (fn_800C9D24(owner) == 0x7D2) {
                field_0x0.insert(std::make_pair(static_cast<u8>(id), owner));
            }
        }
    }
}

const char *ElecPanel::s_name = "ElecPanel";

ElecPanel::ElecPanel(Task *parent, UnkGadgetOwner_800C9CD0 *owner) : Gadget(parent, owner) {
    m_name = s_name;

    m_charInfo = fn_8015CD90(0x20, 4);
    ReadOwner(owner);

    if (m_type == 0) {
        if (owner->m_adapterState == 0) {
            ElecPanelData *data = new ElecPanelData;
            fn_800C9930(owner, data);
            data->m_colour = m_params.colour;
            m_colour = m_params.colour;
        } else {
            m_colour = dynamic_cast<ElecPanelData *>(m_owner->m_adapterState)->m_colour;
        }
    } else {
        m_colour = m_params.colour;
    }

    m_model = new GadgetModelInfo(RESOURCE_STAGE_GADGET, "PANEL.BIN");
    m_model->fn_80162A68(m_colour, 0);
    m_model->fn_8016239C("mat");
    field_0x8C = 0.0f;
    m_model->fn_80161F08("col", boost::weak_ptr<CharInfo>(m_charInfo));

    boost::weak_ptr<CharaColliAttack> weakAttack = m_model->fn_80161428(0);
    if (boost::shared_ptr<CharaColliAttack> attack = weakAttack.lock()) {
        attack->fn_80096B64(1, AttackCallback(boost::bind(&ElecPanel::OnAttack, this, _1)));
    }

    Fn8040Vector3 size(7.5f, 1.0f, 7.5f);
    Fn8040Vector3 offset(0.0f, -1.0f, 0.0f);
    boost::shared_ptr<CharaColliBase> probe =
        fn_800C7C34(WorldSingleton::Instance(), boost::weak_ptr<CharInfo>(m_charInfo), size,
                    0x40000, 10, 0, &offset, &lbl_805E07B8, 0);
    m_collision = fn_8015B8C4(probe);
    m_collision->field_0x0 =
        GadgetColliDetectCallback(boost::bind(&ElecPanel::OnCollision, this, _1));
    m_collision->field_0x18 =
        GadgetColliDetectCallback(boost::bind(&ElecPanel::OnCollisionEnd, this, _1));
    m_collision->ClearFlags(2);

    UpdateModelMatrix();
    ElecPanelDataSingleton::Instance()->fn_8025BDE0(this);
    field_0x88 = 0.0f;
    //! @bug field_0x90 is never initialised. OnAttack and OnCollision test it before anything
    //! clears it, and for a move panel (m_type 1) the first UpdateBody runs case 1, which does not
    //! clear it either; only UpdateBody's case 0 and the fixed panel's path store 0.
#ifndef SHADOW_MATCHING
    field_0x90 = 0;
#endif
}

void ElecPanel::UpdateModelMatrix() {
    if (m_model != 0) {
        Fn8040Matrix34 matrix;

        fn_8040C148(&matrix, &lbl_805E0720);
        fn_8040B59C(&matrix, m_charInfo->m_position);
        fn_8040B848(&matrix, m_charInfo->m_rotation.y);
        fn_8040B884(&matrix, m_charInfo->m_rotation.x);
        fn_8040B80C(&matrix, m_charInfo->m_rotation.z);
        m_model->fn_801633DC(&matrix);
    }
}

void ElecPanel::ReadOwner(UnkGadgetOwner_800C9CD0 *owner) {
    fn_800C9F14(owner, &m_charInfo->m_position);
    fn_800C9ED4(owner, &m_charInfo->m_rotation);
    fn_800C9DBC(owner, &m_params, sizeof(m_params));
    fn_800C9E60(owner, &m_tag);
    m_type = m_params.type;
    m_moveState = 1;
}

ElecPanel::~ElecPanel() {
    if (m_type == 1) {
        fn_801690D0(UnkManager_800CB69C::Instance(), m_tag, 0);
    }
    if (m_model != 0) {
        delete m_model;
        m_model = 0;
    }
    ElecPanelDataSingleton::Instance()->fn_8025BD5C(this);
    field_0x94.clear();
}

void ElecPanel::ResetFromOwner(UnkGadgetOwner_800C9CD0 *owner) {
    ReadOwner(owner);

    if (m_model != 0) {
        m_model->fn_80162EF4();
        UpdateModelMatrix();

        if (m_params.colour != m_colour) {
            m_colour = m_params.colour;
            m_model->fn_8016232C();
            m_model->fn_80162804();
            m_model->fn_80162A68(m_colour, 0);
            m_model->fn_8016239C("mat");
        }

        /* Draws the move vector from the panel's position as a debug line. */
        Fn8040Vector3 start(m_charInfo->m_position);
        Fn8040Vector3 move(m_params.moveVectorX, m_params.moveVectorY, m_params.moveVectorZ);
        fn_8040CFF8(&move, &start);
        fn_802E0B58(Line(start, move), lbl_805F06D8);
        m_model->fn_8016108C();
    }

    ElecPanelDataSingleton::Instance()->fn_8025BB94(owner);
}

void ElecPanel::OnCollisionEnd(ColliDetectArgs &args) {
    if (fn_8016904C(UnkManager_800CB69C::Instance(), m_tag) != 1) {
        field_0x88 = 0.3333f;
    }
}

void ElecPanel::NextColour() {
    if (++m_colour >= 4) {
        m_colour = 0;
    }
    m_model->fn_8016232C();
    m_model->fn_80162804();
    m_model->fn_80162A68(m_colour, 0);
    m_model->fn_8016239C("mat");
    ElecPanelDataSingleton::Instance()->fn_8025BAA8(m_tag);

    switch (m_colour) {
    case 0:
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7232, &m_charInfo->m_position,
                    0, 1);
        break;
    case 1:
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7233, &m_charInfo->m_position,
                    0, 1);
        break;
    case 2:
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7234, &m_charInfo->m_position,
                    0, 1);
        break;
    case 3:
        fn_801D54F4(UnkSoundManagerSingleton_80053164::Instance(), 0x7235, &m_charInfo->m_position,
                    0, 1);
        break;
    }
}

void ElecPanel::UpdateBody(float dt) {
    if (m_model != 0) {
        m_model->fn_80162FB0(dt);
    }

    if (m_type == 1) {
        switch (m_moveState) {
        case 1: {
            Fn8040Vector3 move(m_params.moveVectorX, m_params.moveVectorY, m_params.moveVectorZ);
            m_moveDistance = fn_8040CF2C(move);
            m_velocity = Fn8040Vector3(0.0f, 0.0f, 0.0f);
            m_acceleration = fn_8040CEE8(move) * m_params.accel;
            m_moveState = 0;
            break;
        }
        case 0:
            if (fn_8016904C(UnkManager_800CB69C::Instance(), m_tag) == 1) {
                m_moveState = 2;
            } else {
                if (field_0x88 == 0.0f) {
                    field_0x94.clear();
                } else {
                    field_0x88 -= dt;
                    if (field_0x88 < 0.0f) {
                        field_0x88 = 0.0f;
                    }
                }
                field_0x90 = 0;
                break;
            }
        case 2: {
            Fn8040Vector3 start;
            fn_800C9F14(m_owner, &start);
            fn_804103E8(&m_charInfo->m_position, &m_velocity, &m_acceleration, 0.0f, dt);
            fn_801D53C4(UnkSoundManagerSingleton_80053164::Instance(), 0x7237,
                        &m_charInfo->m_position, this, 3, 0, 5);
            if (fn_8040CF2C(m_charInfo->m_position - start) >= m_moveDistance) {
                m_charInfo->m_position =
                    start +
                    Fn8040Vector3(m_params.moveVectorX, m_params.moveVectorY, m_params.moveVectorZ);
                m_moveState = 3;
            }
            break;
        }
        case 3:
            break;
        }
    } else {
        if (field_0x88 == 0.0f) {
            field_0x94.clear();
        } else {
            field_0x88 -= dt;
            if (field_0x88 < 0.0f) {
                field_0x88 = 0.0f;
            }
        }
        field_0x90 = 0;
    }

    UpdateModelMatrix();

    u8 tag = m_tag;
    if (tag != 0 && fn_8016904C(UnkManager_800CB69C::Instance(), tag) == 1) {
        if (m_type == 0 && field_0x8C == 0.0f) {
            ElecPanelData *data = dynamic_cast<ElecPanelData *>(m_owner->m_adapterState);
            data->m_colour = m_colour;
        }
        if (field_0x8C < 1.0f) {
            field_0x8C += dt;
            if (field_0x8C > 1.0f) {
                field_0x8C = 1.0f;
            }
            UnkModelAtomicState *state = m_model->fn_801621F0("mat");
            state->color.field_0x0 = static_cast<s32>(255.0f * field_0x8C);
            state->color.field_0x1 = static_cast<s32>(255.0f * field_0x8C);
            state->color.field_0x2 = static_cast<s32>(255.0f * field_0x8C);
            state->color.field_0x3 = static_cast<s32>(255.0f * field_0x8C);
        }
    }

    fn_8015BE9C(m_collision.get(), dt);
}

void ElecPanel::OnAttack(AttackCallbackParam &param) {
    param.field_0x54 = 5;

    if (fn_8016904C(UnkManager_800CB69C::Instance(), m_tag) != 1) {
        std::set<boost::weak_ptr<CharInfo> >::iterator found;
        bool riddenByPlayer = false;

        /* Whether the nearest player rides a vehicle whose character info is this panel's. */
        boost::shared_ptr<CharInfo> nearest(
            fn_800A8A7C(UnkManager_80074194::Instance(), &m_charInfo->m_position));
        if (nearest) {
            boost::shared_ptr<Player::PlayerBase> player =
                boost::dynamic_pointer_cast<Player::PlayerBase>(nearest);
            if (player) {
                Vehicle::UnkCharaColliMoveRecord_803334A4 *record = fn_80078DA0(player.get());
                if (record != 0 && record->fn_803333E8()) {
                    boost::shared_ptr<CharInfo> vehicle = record->field_0x4.lock();
                    if (vehicle == m_charInfo) {
                        riddenByPlayer = true;
                    }
                }
            }
        }

        if (field_0x88 > 0.0f) {
            return;
        }

        boost::shared_ptr<CharaColliAttack> attack(param.field_0x0);
        if (attack && (attack->field_0x40 & 0xBC0)) {
            boost::shared_ptr<CharInfo> attacker(attack->m_owner);
            if (attacker && attacker->field_0x5C == 1) {
                found = field_0x94.find(boost::weak_ptr<CharInfo>(attacker));
                if (found == field_0x94.end()) {
                    if (!field_0x90 && !riddenByPlayer) {
                        NextColour();
                        field_0x90 = 1;
                    }
                    field_0x94.insert(boost::weak_ptr<CharInfo>(attacker));
                }
            }
        }
    }
}

void ElecPanel::OnCollision(ColliDetectArgs &args) {
    if (fn_8016904C(UnkManager_800CB69C::Instance(), m_tag) != 1) {
        std::set<boost::weak_ptr<CharInfo> >::iterator found;
        std::set<boost::weak_ptr<CharInfo> > touching;

        /* A player still standing on the panel restarts the pause after a colour change. */
        for (found = field_0x94.begin(); found != field_0x94.end(); found++) {
            boost::shared_ptr<CharInfo> info(*found);
            if (info && info->field_0x50 == 1 && info->field_0x5C == 1) {
                field_0x88 = 0.3333f;
            }
        }

        UnkProbeIterator_80027374 hit;
        for (hit = args.m_hits->fn_8001EE04(); hit != args.m_hits->fn_8001EDEC();
             fn_80027374(&hit, 0)) {
            boost::shared_ptr<CharInfo> info(
                fn_800C4568(WorldSingleton::Instance(), fn_800587A0(&hit.node->target)));
            if (info && info->field_0x50 == 1 && info->field_0x5C == 1) {
                if (field_0x88 == 0.0f) {
                    found = field_0x94.find(boost::weak_ptr<CharInfo>(info));
                    if (found == field_0x94.end() && !field_0x90) {
                        NextColour();
                        field_0x90 = 1;
                        field_0x88 = 0.3333f;
                    }
                }
                touching.insert(boost::weak_ptr<CharInfo>(info));
            }
        }

        field_0x94 = touching;
    }
}

void UnkObject_8025BEEC::fn_8025BB94(UnkGadgetOwner_800C9CD0 *owner) {
    std::multimap<u8, UnkGadgetOwner_800C9CD0 *>::iterator entry;
    for (entry = field_0x0.begin(); entry != field_0x0.end(); entry++) {
        if (entry->second == owner) {
            field_0x0.erase(entry);
            return;
        }
    }
}

void UnkObject_8025BEEC::fn_8025BAA8(u8 group) {
    field_0x20.insert(group);
}

void UnkObject_8025BEEC::fn_8025BD5C(ElecPanel *panel) {
    std::map<UnkGadgetOwner_800C9CD0 *, ElecPanel *>::iterator entry;
    if ((entry = field_0x10.find(panel->m_owner)) != field_0x10.end()) {
        field_0x10.erase(entry);
    }
}

void UnkObject_8025BEEC::fn_8025BDE0(ElecPanel *panel) {
    field_0x10.insert(std::make_pair(panel->m_owner, panel));
}
