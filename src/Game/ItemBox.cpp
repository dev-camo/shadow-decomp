/* SetItem (class names from RTTI; the gadget's descriptor is "ITEM_BOX"): item boxes. SetItemBoxTask
 * places a box of the type its "item" parameter selects; fn_8010B824 places boxes for other
 * objects, each kept by an ItemBoxTask. A box is an ItemBox: the model 0xD7, the icon of the item
 * it holds and a character info and a Target through which characters use it; for a character
 * that pulls a box in, the item is requested through a VacuumItemBox (behaviour inferred). File
 * name inferred from the class. Method names marked "(name inferred)" in the header are not
 * original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first).
 *
 * The character info's command handler, the draw layer's callback, the model's collision callback
 * and the attack object's callback are boost::function objects built with
 * boost::bind(&ItemBox::method, this, _1); their managers, invokers and copy functions come from the
 * boost headers. */
#include "Game/ItemBox.h"
#include "Game/CharCommandUnit.h"
#include "Game/CharInfo.h"
#include "Game/FrameRotationAxes.h"
#include "Game/GadgetCommand.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerUtility.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkParamCursor_800CBC20.h"
#include "Game/ResourceManager.h"
#include "Game/AudioManager.h"
#include "Game/ResourceRequest.h"
#include "Game/fn_80169BE4.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/TaskManager.h"
#include "Game/ScoreData.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

/* The number of the box's model: ItemBox's and VacuumItemBox's constructors load it and the
 * descriptor's load hook (fn_8010BBC0) adds it to the resource requests (name inferred). */
static const int kItemBoxModelId = 0xD7;

namespace SetItem {

const char *ItemBoxTask::s_name = "ItemBoxTask";

const char *SetItemBoxTask::s_name = "SetItemBoxTask";

} // namespace SetItem

/* fn_8010DE60's first argument to fn_8015F6EC for each item type 0-9 (Ring5, Ring10 and Ring20
 * share 0 and differ in the count; name inferred). */
static const s32 s_getItemIds[] = {0, 0, 0, 1, 2, 3, 4, 9, 6, 5};

/* What each item type 0-9 is worth: fn_8010DE60's argument to AddScore (name inferred). */
static const ScoreId s_scoreIds[] = {
    SCORE_ITEM_BOX_RING_5, SCORE_ITEM_BOX_RING_10, SCORE_ITEM_BOX_RING_20, SCORE_ITEM_BOX_OTHER,
    SCORE_ITEM_BOX_OTHER,  SCORE_ITEM_BOX_OTHER,   SCORE_ITEM_BOX_OTHER,   SCORE_ITEM_BOX_BLANK,
    SCORE_ITEM_BOX_OTHER,  SCORE_ITEM_BOX_OTHER};

/* The context of fn_8010DE60 (placeholder name: the binary does not name it). Its constructor
 * (0x8010B648) clears item and done. */
struct GiveItemContext {
    GiveItemContext() : item(0), done(false) {}

    /* 0x00 */ Vector3 position; /* where the effect 0xA9 starts */
    /* 0x0C */ s32 item;
    /* Set by fn_8010DE60 once it has processed an item request; it does not mean that the
     * character received the item. */
    /* 0x10 */ bool done;
};
CHECK_SIZEOF(GiveItemContext, 0x14);

/* Requests the item for a character info (placeholder name): the callback that fn_8015B004 calls
 * for each qualifying hit in the collision results (see ItemBox::OnCollision), also called directly
 * with a single character info. Unless context's done is set, it passes the item's s_getItemIds
 * entry and a count (5, 10 or 20 for items 0, 1 and 2, 1 for the others) to fn_8015F6EC, the item's
 * s_scoreIds entry to AddScore, the context's position and 0xA9 to fn_8015D794 (an effect) and the
 * sound 0xE01C to AudioManager::Play; then, when the character info's IsPlayerCharacter is true and
 * IsPlayerOnGround is false, it sends it a Player::HomingJumpCommand with a zero vector; then it
 * sets done, whether or not the command's allocation succeeded and whatever the callees did with
 * the request (behaviour inferred). */
static void fn_8010DE60(boost::shared_ptr<CharInfo> hit, void *context) {
    GiveItemContext *give = static_cast<GiveItemContext *>(context);

    if (!give->done) {
        int count = 1;

        if (give->item == 0) {
            count = 5;
        } else if (give->item == 1) {
            count = 10;
        } else if (give->item == 2) {
            count = 20;
        }

        fn_8015F6EC(hit, s_getItemIds[give->item], count, 1);
        AddScore(hit, s_scoreIds[give->item]);
        fn_8015D794(&give->position, 0xA9);
        AudioManager::Instance()->Play(0xE01C, 0, 0);

        if (hit->IsPlayerCharacter() && !IsPlayerOnGround(hit)) {
            Vector3 zero(0.0f, 0.0f, 0.0f);
            hit->ReceiveCommand(new Player::HomingJumpCommand(zero, 4));
        }

        give->done = true;
    }
}

namespace SetItem {

ItemBox::ItemBox(int type, float delay) {
    m_type = type;
    m_icon.m_item = m_type;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ITEM_BOX, CharInfo::CATEGORY_GADGET, "ItemBox");
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&ItemBox::OnCommand, this, _1));

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, kItemBoxModelId);
    m_model->CreateModel(1000, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));

    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&ItemBox::OnDraw, this, _1));

    LoadIcon();

    m_target = fn_801E7128(boost::weak_ptr<CharInfo>(m_charInfo), 0xC90);
    m_target->SetRange(MetersToUnits(5.0f));

    m_state = 0;
    m_delay = delay;
    m_flags.Clear();
    m_flags.Set(0);
}

ItemBox::~ItemBox() {
    fn_801E7108(m_target);
}

void ItemBox::Update(float dt) {
    if (m_model.get() != 0) {
        m_model->Update(dt);
    }

    m_delay -= dt;

    if (!m_flags.Test(2) && m_delay < 0.0f) {
        m_model->m_collisionCallback =
            ColliDetectCallback(boost::bind(&ItemBox::OnCollision, this, _1));

        boost::weak_ptr<CharaColliAttack> attackRef = m_model->CreateAttack("col");

        if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
            attack->field_0x54 = 0;
            attack->field_0x55 = 1;
            attack->field_0x1C = AttackCallback(boost::bind(&ItemBox::OnAttack, this, _1));
        }

        m_flags.Set(2);
    }

    switch (m_state) {
    case 0:
        if (m_type == kItemRoulette) {
            m_icon.m_item = 0;
            m_state = 2;
        } else {
            m_state = 1;
        }
        LoadIcon();
        break;
    case 2:
        m_icon.m_timer -= dt;
        if (m_icon.m_timer <= 0.0f) {
            m_icon.m_timer = 0.5f;
            m_icon.m_item++;
            if (m_icon.m_item > 8) {
                m_icon.m_item = 0;
            }
            LoadIcon();
        }
        break;
    /* Cases 3 and 4 are separate: the original has a copy of the same block for each
     * (0x8010CF2C and 0x8010CF3C); one shared case body gives a single block. */
    case 3:
        m_flags.Set(1);
        break;
    case 4:
        m_flags.Set(1);
        break;
    }
}

bool ItemBox::IsFarFromCameras(float squaredDistance) {
    return fn_80169BE4(&m_charInfo->m_position, squaredDistance);
}

void ItemBox::SetTransform(const Vector3 *position, UnkRotation3 *rotation) {
    m_charInfo->m_position = *position;
    m_charInfo->m_rotation = *rotation;
    UpdateModels();
}

void ItemBox::UpdateModels() {
    if (m_model.get() != 0) {
        Matrix34 matrix;

        fn_8015CEA0(m_charInfo.get(), &matrix);
        m_model->SetMatrix(&matrix);
    }

    m_icon.m_position = m_charInfo->m_position;
    m_icon.m_rotation = m_charInfo->m_rotation;
    m_icon.m_timer = 0.0f;

    if (m_target.get() != 0) {
        fn_800CCE38(m_target.get(), m_charInfo->m_position);
    }
}

void ItemBox::OnCollision(ColliDetectArgs &args) {
    if (m_flags.Test(0) && (m_state == 1 || m_state == 2)) {
        GiveItemContext context;

        context.position = m_charInfo->m_position;
        context.item = m_icon.m_item;
        fn_8015B004(&args, fn_8010DE60, &context);

        if (context.done) {
            m_state = 3;
        }
    }
}

void ItemBox::OnAttack(AttackCallbackParam &param) {
    param.field_0x54 = 5;

    if (m_flags.Test(0) && (m_state == 1 || m_state == 2)) {
        boost::weak_ptr<CharaColliAttack> attackRef(param.field_0x0);

        if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
            if (boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock()) {
                if (attacker->CanGetItem()) {
                    GiveItemContext context;

                    context.position = m_charInfo->m_position;
                    context.item = m_icon.m_item;
                    fn_8010DE60(attacker, &context);
                    m_state = 3;
                    param.field_0x54 = 3;
                }
            }
        }
    }
}

/* The icon model of each item, -1 for none (name inferred). */
static const s32 s_iconModelIds[] = {0x6B, 0x6C, 0x6D, 0x6E, 0x6F, 0x73,
                                     0x70, 0x71, 0x74, 0x72, -1};

void ItemBox::LoadIcon() {
    if (s_iconModelIds[m_icon.m_item] != -1) {
        m_icon.m_clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
            RESOURCE_COMMON_GADGET, s_iconModelIds[m_icon.m_item]));
        m_icon.field_0x4 = ResourceManager::Instance()->GetData(RESOURCE_COMMON_GADGET, 0x68);
    } else {
        m_icon.m_clump = 0;
        m_icon.field_0x4 = 0;
    }
}

void ItemBox::OnDraw(RednerDrawArgs &args) {
    if (m_icon.m_clump == 0 || m_icon.field_0x4 == 0) {
        return;
    }

    RwSphere sphere;

    sphere.radius = 10.0f;
    sphere.center.x = m_icon.m_position.x;
    sphere.center.y = m_icon.m_position.y;
    sphere.center.z = m_icon.m_position.z;

    if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
        RwFrame *frame = static_cast<RwFrame *>(m_icon.m_clump->object.parent);
        UnkRotation3 angles = UnkManager_80009548::Instance()->GetAngles(0);

        fn_80109AF8(frame, rwCOMBINEREPLACE, angles.z);
        fn_800E9C64(frame, rwCOMBINEPOSTCONCAT, angles.x);
        fn_800E9CEC(frame, rwCOMBINEPOSTCONCAT, angles.y);
        RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
        RpClumpRender(m_icon.m_clump);
    }
}

} // namespace SetItem

/* Creates a VacuumItemBox for the item, puts it at position with the given rotation and keeps it
 * with a VacuumObjectTask (placeholder name; behaviour inferred). */
static void fn_8010B348(VacuumCommand *command, int item, const Vector3 *position,
                        const UnkRotation3 *rotation);

namespace SetItem {

void ItemBox::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case 0x1A:
        m_flags.Reset(0);
        if (m_target->TestFlags(1)) {
            m_target->ClearFlags(1);
        }
        break;
    case 0x1B:
        m_flags.Set(0);
        if (!m_target->TestFlags(1)) {
            m_target->SetFlags(1);
        }
        break;
    case 0x14:
        if (!IsTaken()) {
            VacuumCommand &vacuum = static_cast<VacuumCommand &>(command);
            int item = m_type;

            if (item == kItemRoulette) {
                item = m_icon.m_item;
            }
            fn_8010B348(&vacuum, item, &m_charInfo->m_position, &m_charInfo->m_rotation);
            m_state = 4;
        }
        break;
    }
}

ItemBoxTask::ItemBoxTask(Task *parent, boost::shared_ptr<ItemBox> box) : Task(parent) {
    m_name = s_name;
    m_box = box;
}

ItemBoxTask::~ItemBoxTask() {}

void ItemBoxTask::Update(float dt) {
    if (m_box.get() != 0) {
        /* The two finishing conditions have separate bodies: the original has a copy of the
         * flag store for each (0x8010BFE8 and 0x8010C014); one condition joined with || gives a
         * single store. SetWeapon's WeaponTask has the same shape. */
        if (m_box->IsFarFromCameras(1000000.0f)) {
            Finish();
        } else if (m_box->IsTaken()) {
            Finish();
        } else {
            m_box->Update(dt);
        }
    }
}

SetItemBoxTask::SetItemBoxTask(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_itemParam(0) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ITEM_BOX, CharInfo::CATEGORY_GADGET, "ItemBox");
    ReadOwner(owner);
    m_box = boost::shared_ptr<ItemBox>(new ItemBox(m_item, 0.0f));
    UpdateBox();
}

SetItemBoxTask::~SetItemBoxTask() {}

void SetItemBoxTask::UpdateBody(float dt) {
    if (m_box.get() != 0) {
        if (m_box->IsTaken()) {
            if (m_owner != 0) {
                m_owner->Deactivate();
            }
            Finish();
        } else {
            m_box->Update(dt);
        }
    }
}

void SetItemBoxTask::ResetFromOwner(SetAdapter *owner) {
    s32 previousItem = m_item;

    ReadOwner(owner);
    UpdateBox();

    if (previousItem != m_item) {
        m_box.reset();
        m_box = boost::shared_ptr<ItemBox>(new ItemBox(m_item, 0.0f));
    }
}

void SetItemBoxTask::ReadOwner(SetAdapter *owner) {
    owner->GetPosition(&m_charInfo->m_position);
    owner->GetRotation(&m_charInfo->m_rotation);
    owner->GetParams(&m_itemParam, sizeof(m_itemParam));
    m_item = m_itemParam;
}

void SetItemBoxTask::UpdateBox() {
    if (m_box.get() != 0) {
        m_box->SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
    }
}

} // namespace SetItem

extern "C" void fn_8010BBC0(void) {
    RequestResourceByIndex(kItemBoxModelId, REQUEST_BIN);
}

extern "C" void fn_8010BBBC(void) {}

void SetItem::SetItemBoxTask::Create(SetAdapter *owner) {
    new SetItemBoxTask(TaskManager::Instance()->GetTaskRoot(11), owner);
}

/* The name of the item type, or null when type is not between 0 and 10 (name inferred).
 * fn_8010B7F8 is a separate function with the same body; fn_8010BB24 has the check expanded
 * (0x8010BB30-0x8010BB5C, measured: calling fn_8010B7F8 there gives 14 words instead of 17). */
static inline const char *GetItemName(int type) {
    if (type >= 0 && type < SetItem::ItemBox::kItemCount) {
        return SetItem::ItemBox::s_itemNames[type];
    }
    return 0;
}

/* The label callback of the "item" parameter: the name of the item type the value selects, or null
 * (behaviour inferred). */
static const char *fn_8010BB24(UnkParamCursor_800CBC20 *cursor) {
    if (cursor->m_index == 0) {
        return GetItemName(cursor->m_value);
    }

    return 0;
}

extern "C" void fn_8010B824(int type, const Vector3 *position, UnkRotation3 *rotation,
                            float delay) {
    if (type >= 0 && type < SetItem::ItemBox::kItemCount) {
        boost::shared_ptr<SetItem::ItemBox> box =
            boost::shared_ptr<SetItem::ItemBox>(new SetItem::ItemBox(type, delay));

        box->SetTransform(position, rotation);

        /* The parent is looked up before the allocation (as the original does, 0x8010B8A4), so the
         * lookup happens even when the allocation fails: TaskManager::Instance
         * constructs and registers its static object on its first call, and written in the
         * new-expression the lookup would be skipped when the allocation returns null. */
        Task *parent = TaskManager::Instance()->GetTaskRoot(11);

        new SetItem::ItemBoxTask(parent, box);
    }
}

extern "C" const char *fn_8010B7F8(int type) {
    return GetItemName(type);
}

namespace SetItem {

VacuumItemBox::VacuumItemBox(VacuumCommand *command, int item)
    : VacuumObject(fn_80237EDC(command), command), m_item(item) {
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, kItemBoxModelId);
    m_model->CreateModel(m_item, 0);
}

void VacuumItemBox::Update(float dt) {
    VacuumObject::Update(dt);

    Vector3 position = GetPosition();
    UnkRotation3 rotation = GetRotation();

    if (m_model.get() != 0) {
        Matrix34 matrix;

        matrix = lbl_805E0720;
        matrix.Translate(position);
        matrix.RotateY(rotation.y);
        matrix.RotateX(rotation.x);
        matrix.RotateZ(rotation.z);
        m_model->SetMatrix(&matrix);
        m_model->Update(dt);
    }
}

void VacuumItemBox::OnArrived() {
    boost::shared_ptr<CharInfo> charInfo = GetOwner().lock();

    if (charInfo.get() != 0) {
        GiveItemContext context;

        context.position = GetPosition();
        context.item = m_item;
        /* The context's constructor has already cleared done, but the original stores 0 to it
         * again here (0x8010B608); without this store the function is 8 bytes shorter. */
        context.done = false;
        fn_8010DE60(charInfo, &context);
    }
}

} // namespace SetItem

static void fn_8010B348(VacuumCommand *command, int item, const Vector3 *position,
                        const UnkRotation3 *rotation) {
    boost::shared_ptr<VacuumObject> object =
        boost::shared_ptr<VacuumObject>(new SetItem::VacuumItemBox(command, item));

    object->SetPosition(position);
    object->SetRotation(rotation);
    new VacuumObjectTask(object);
}

namespace SetItem {

VacuumItemBox::~VacuumItemBox() {}

} // namespace SetItem

static GadgetParamInfo s_paramInfo[] = {
    {1, "item", 0, 0, 10, 0.0f, 0.0f, 0.0f, fn_8010BB24, 0},
    {0},
};

GadgetTypeInfo lbl_805265B0 = {
    "ITEM_BOX", fn_8010BBC0, fn_8010BBBC, SetItem::SetItemBoxTask::Create, 0, 0, 0x12, 1,
    0,          10,          s_paramInfo,
};

const char *SetItem::ItemBox::s_itemNames[SetItem::ItemBox::kItemCount] = {
    "Ring5",    "Ring10", "Ring20", "Barrier", "Heatbarrier", "Magnetbarrier",
    "Unbeaten", "Blank",  "1UP",    "Recover", "Roulette",
};
