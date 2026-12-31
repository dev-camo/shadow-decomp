/* SetItem (class names from RTTI; the gadget's descriptor is "ITEM_BOX"): item boxes.
 * SetItemBoxTask places a box of the type its "item" parameter selects; ItemBoxTask::Create places
 * boxes for the containers, each kept by an ItemBoxTask. A box is an ItemBox: the model of
 * ITEMBOX.BIN, the icon of the item it holds and a character info and a Target through which
 * characters use it; for a character that pulls a box in, the item is requested through a
 * VacuumItemBox (behaviour inferred). File name inferred from the class. Method names marked "(name
 * inferred)" in the header are not original. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first).
 *
 * The character info's command handler, the draw layer's callback, the model's collision callback
 * and the attack object's callback are boost::function objects built with
 * boost::bind(&ItemBox::method, this, _1); their managers, invokers and copy functions come from the
 * boost headers. */
#include "Game/Gadget/Common/ItemBox.h"
#include "Game/Common/CharCommandUnit.h"
#include "Game/Common/CharInfo.h"
#include "Game/Common/CommonEffectId.h"
#include "Game/Gadget/Common/CommonGadgetFile.h"
#include "Game/Math/FrameRotationAxes.h"
#include "Game/Gadget/GadgetCallback.h"
#include "Game/Gadget/GadgetCommand.h"
#include "Game/Gadget/GadgetTypeInfo.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Common/CharCommonCommand.h"
#include "Game/Player/PlayerCommand.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Resource/ResourceManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Resource/ResourceRequest.h"
#include "Game/Gadget/GadgetUtility.h"
#include "Game/Math/Geometry.h"
#include "Game/Common/TaskManager.h"
#include "Game/Common/ScoreData.h"
#include "Game/Sound/SoundId.h"
#include "rw/rpworld.h"
#include "rw/rwcore.h"
#include "boost/bind.hpp"
#include "boost/function.hpp"
#include "boost/weak_ptr.hpp"

using SetItem::ItemBox;
using SonicteamUSA::System::Camera::CameraManager;
using SonicteamUSA::System::CharaColli::AttackCallbackParam;
using SonicteamUSA::System::CharaColli::CharaColliAttack;

namespace SetItem {

const char *ItemBoxTask::s_name = "ItemBoxTask";

const char *SetItemBoxTask::s_name = "SetItemBoxTask";

} // namespace SetItem

/* What each type from TYPE_RING5 to TYPE_RECOVER gives (name inferred): the three ring types differ
 * in the count. */
static const ItemKind s_itemKinds[] = {
    ITEM_RING,           ITEM_RING,     ITEM_RING,  ITEM_BARRIER, ITEM_HEAT_BARRIER,
    ITEM_MAGNET_BARRIER, ITEM_UNBEATEN, ITEM_BLANK, ITEM_1UP,     ITEM_RECOVER};

/* What each type from TYPE_RING5 to TYPE_RECOVER is worth: GiveItem's argument to AddScore (name
 * inferred). */
static const ScoreId s_scoreIds[] = {
    SCORE_ITEM_BOX_RING_5, SCORE_ITEM_BOX_RING_10, SCORE_ITEM_BOX_RING_20, SCORE_ITEM_BOX_OTHER,
    SCORE_ITEM_BOX_OTHER,  SCORE_ITEM_BOX_OTHER,   SCORE_ITEM_BOX_OTHER,   SCORE_ITEM_BOX_BLANK,
    SCORE_ITEM_BOX_OTHER,  SCORE_ITEM_BOX_OTHER};

/* What GiveItem needs (name inferred). Its constructor (0x8010B648) clears item and done. */
struct ItemBoxHitContext {
    ItemBoxHitContext() : item(ItemBox::TYPE_RING5), done(false) {}

    /* 0x00 */ Vector3 position; /* where COMMON_EFFECT_OBJ_CRASH starts */
    /* 0x0C */ ItemBox::Type item;
    /* Set by GiveItem, which then does nothing in later calls. */
    /* 0x10 */ bool done;
};
CHECK_SIZEOF(ItemBoxHitContext, 0x14);

/* Gives the context's item to a character (name inferred): the callback for the players and NPCs
 * that touch the box, also called directly for the character that attacks it (OnDamage) or draws it
 * in with the vacuum (VacuumItemBox::OnArrived). Unless the context's done is set, sends the
 * character a Player::GetItemCommand with the item's s_itemKinds entry and a count (5, 10 or 20 for
 * TYPE_RING5, TYPE_RING10 and TYPE_RING20, 1 for the others), passes the item's s_scoreIds entry to
 * AddScore, starts COMMON_EFFECT_OBJ_CRASH at the context's position and plays SE_SY28_ITEMBOX. A
 * player that is not on the ground is also sent a Player::HomingJumpCommand with a zero vector.
 * Then sets done. */
static void GiveItem(boost::shared_ptr<CharInfo> hit, void *context) {
    ItemBoxHitContext *give = static_cast<ItemBoxHitContext *>(context);

    if (!give->done) {
        int count = 1;

        if (give->item == ItemBox::TYPE_RING5) {
            count = 5;
        } else if (give->item == ItemBox::TYPE_RING10) {
            count = 10;
        } else if (give->item == ItemBox::TYPE_RING20) {
            count = 20;
        }

        SendGetItemCommand(hit, s_itemKinds[give->item], count, true);
        AddScore(hit, s_scoreIds[give->item]);
        PlayCommonEffect(&give->position, COMMON_EFFECT_OBJ_CRASH);
        AudioManager::Instance()->Play(SE_SY28_ITEMBOX, 0, 0);

        if (hit->IsPlayerCharacter() && !IsPlayerOnGround(hit)) {
            Vector3 zero(0.0f, 0.0f, 0.0f);
            hit->ReceiveCommand(new Player::HomingJumpCommand(zero, 4));
        }

        give->done = true;
    }
}

namespace SetItem {

ItemBox::ItemBox(Type type, float delay) {
    m_type = type;
    m_icon.m_item = m_type;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ITEM_BOX, CharInfo::CATEGORY_GADGET, "ItemBox");
    m_charInfo->PrepareReceiveCommand();
    m_charInfo->m_commandUnit->m_handler =
        CharCommandHandler(boost::bind(&ItemBox::OnCommand, this, _1));

    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, CommonGadgetFile::ITEMBOX_BIN);
    m_model->CreateModel(1000, 0);
    m_model->EnableCollisionSetting("col", boost::weak_ptr<CharInfo>(m_charInfo));

    m_layer = CreateRender(RenderLevelManager::Instance()->GetLevel(RenderLevel_Opeq));
    m_layer->m_drawCallback = RenderDrawCallback(boost::bind(&ItemBox::OnDraw, this, _1));

    LoadIcon();

    m_target = Target::Create(boost::weak_ptr<CharInfo>(m_charInfo),
                              Target::Status::ItemBox | Target::Status::Vacuum |
                                  Target::Status::Homing | Target::Status::Weapon);
    m_target->SetRange(MetersToUnits(5.0f));

    m_state = STATE_START;
    m_delay = delay;
    m_flags.Clear();
    m_flags.Set(FLAG_ENABLED);
}

ItemBox::~ItemBox() {
    Target::Release(m_target);
}

void ItemBox::Update(float dt) {
    if (m_model) {
        m_model->Update(dt);
    }

    m_delay -= dt;

    if (!m_flags.Test(FLAG_CALLBACKS_SET) && m_delay < 0.0f) {
        m_model->m_collisionCallback =
            ColliDetectCallback(boost::bind(&ItemBox::OnCollision, this, _1));

        boost::weak_ptr<CharaColliAttack> attackRef = m_model->CreateAttack("col");

        if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
            attack->m_attackEnabled = false;
            attack->m_damageEnabled = true;
            attack->m_damageCallback = AttackCallback(boost::bind(&ItemBox::OnDamage, this, _1));
        }

        m_flags.Set(FLAG_CALLBACKS_SET);
    }

    switch (m_state) {
    case STATE_START:
        if (m_type == TYPE_ROULETTE) {
            m_icon.m_item = TYPE_RING5;
            m_state = STATE_ROULETTE;
        } else {
            m_state = STATE_WAITING;
        }
        LoadIcon();
        break;
    case STATE_WAITING:
        break;
    case STATE_ROULETTE:
        m_icon.m_timer -= dt;
        if (m_icon.m_timer <= 0.0f) {
            m_icon.m_timer = 0.5f;
            m_icon.m_item++;
            if (m_icon.m_item > TYPE_1UP) {
                m_icon.m_item = TYPE_RING5;
            }
            LoadIcon();
        }
        break;
    /* The last two cases are separate: the original has a copy of the same block for each
     * (0x8010CF2C and 0x8010CF3C); one shared case body gives a single block. */
    case STATE_TAKEN:
        m_flags.Set(FLAG_TAKEN);
        break;
    case STATE_VACUUMED:
        m_flags.Set(FLAG_TAKEN);
        break;
    }
}

bool ItemBox::IsFarFromCameras(float squaredDistance) {
    return GadgetUtility::IsFarFromCameras(&m_charInfo->m_position, squaredDistance);
}

void ItemBox::SetTransform(const Vector3 *position, Angle3 *rotation) {
    m_charInfo->m_position = *position;
    m_charInfo->m_rotation = *rotation;
    UpdateModels();
}

void ItemBox::UpdateModels() {
    if (m_model) {
        Matrix34 matrix;

        m_charInfo->GetMatrix(&matrix);
        m_model->SetMatrix(&matrix);
    }

    m_icon.m_position = m_charInfo->m_position;
    m_icon.m_rotation = m_charInfo->m_rotation;
    m_icon.m_timer = 0.0f;

    if (m_target) {
        m_target->SetPosition(m_charInfo->m_position);
    }
}

void ItemBox::OnCollision(ColliDetectArgs &args) {
    if (m_flags.Test(FLAG_ENABLED) && (m_state == STATE_WAITING || m_state == STATE_ROULETTE)) {
        ItemBoxHitContext context;

        context.position = m_charInfo->m_position;
        context.item = static_cast<Type>(m_icon.m_item);
        ForEachPlayerOrNpcHit(args, GiveItem, &context);

        if (context.done) {
            m_state = STATE_TAKEN;
        }
    }
}

void ItemBox::OnDamage(AttackCallbackParam &param) {
    param.m_result = ATTACK_RESULT_BLOCKED;

    if (m_flags.Test(FLAG_ENABLED) && (m_state == STATE_WAITING || m_state == STATE_ROULETTE)) {
        boost::weak_ptr<CharaColliAttack> attackRef(param.m_attacker);

        if (boost::shared_ptr<CharaColliAttack> attack = attackRef.lock()) {
            if (boost::shared_ptr<CharInfo> attacker = attack->m_owner.lock()) {
                if (attacker->CanGetItem()) {
                    ItemBoxHitContext context;

                    context.position = m_charInfo->m_position;
                    context.item = static_cast<Type>(m_icon.m_item);
                    GiveItem(attacker, &context);
                    m_state = STATE_TAKEN;
                    param.m_result = ATTACK_RESULT_DESTROYED;
                }
            }
        }
    }
}

/* The icon model of each type, -1 for none (name inferred). */
static const s32 s_iconModelIds[] = {
    CommonGadgetFile::ITEMBOXP00_DFF, /* TYPE_RING5 */
    CommonGadgetFile::ITEMBOXP01_DFF, /* TYPE_RING10 */
    CommonGadgetFile::ITEMBOXP02_DFF, /* TYPE_RING20 */
    CommonGadgetFile::ITEMBOXP03_DFF, /* TYPE_BARRIER */
    CommonGadgetFile::ITEMBOXP04_DFF, /* TYPE_HEAT_BARRIER */
    CommonGadgetFile::ITEMBOXP08_DFF, /* TYPE_MAGNET_BARRIER */
    CommonGadgetFile::ITEMBOXP05_DFF, /* TYPE_UNBEATEN */
    CommonGadgetFile::ITEMBOXP06_DFF, /* TYPE_BLANK */
    CommonGadgetFile::ITEMBOXP09_DFF, /* TYPE_1UP */
    CommonGadgetFile::ITEMBOXP07_DFF, /* TYPE_RECOVER */
    -1                                /* TYPE_ROULETTE */
};

void ItemBox::LoadIcon() {
    if (s_iconModelIds[m_icon.m_item] != -1) {
        m_icon.m_clump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
            RESOURCE_COMMON_GADGET, s_iconModelIds[m_icon.m_item]));
        m_icon.m_sphereClump = static_cast<RpClump *>(ResourceManager::Instance()->GetData(
            RESOURCE_COMMON_GADGET, CommonGadgetFile::ITEMBOX00_DFF));
    } else {
        m_icon.m_clump = 0;
        m_icon.m_sphereClump = 0;
    }
}

void ItemBox::OnDraw(RednerDrawArgs &args) {
    if (!m_icon.m_clump || !m_icon.m_sphereClump) {
        return;
    }

    RwSphere sphere;

    sphere.radius = 10.0f;
    sphere.center.x = m_icon.m_position.x;
    sphere.center.y = m_icon.m_position.y;
    sphere.center.z = m_icon.m_position.z;

    if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, &sphere)) {
        RwFrame *frame = static_cast<RwFrame *>(m_icon.m_clump->object.parent);
        Angle3 angles = CameraManager::Instance()->GetAngles(0);

        RotateZ(frame, rwCOMBINEREPLACE, angles.z);
        RotateX(frame, rwCOMBINEPOSTCONCAT, angles.x);
        RotateY(frame, rwCOMBINEPOSTCONCAT, angles.y);
        RwFrameTranslate(frame, &sphere.center, rwCOMBINEPOSTCONCAT);
        RpClumpRender(m_icon.m_clump);
    }
}

} // namespace SetItem

/* Creates a VacuumItemBox for the item, puts it at position with the given rotation and keeps it
 * with a VacuumObjectTask (name and behaviour inferred). */
static void CreateVacuumItemBox(VacuumCommand *command, ItemBox::Type item, const Vector3 *position,
                                const Angle3 *rotation);

namespace SetItem {

void ItemBox::OnCommand(CharCommand &command) {
    switch (command.m_type) {
    case CharCommand::TYPE_BIND:
        m_flags.Reset(FLAG_ENABLED);
        if (m_target->TestFlags(Target::Status::Enabled)) {
            m_target->ClearFlags(Target::Status::Enabled);
        }
        break;
    case CharCommand::TYPE_RELEASE:
        m_flags.Set(FLAG_ENABLED);
        if (!m_target->TestFlags(Target::Status::Enabled)) {
            m_target->SetFlags(Target::Status::Enabled);
        }
        break;
    case CharCommand::TYPE_VACUUM:
        if (!IsTaken()) {
            VacuumCommand &vacuum = static_cast<VacuumCommand &>(command);
            Type item = m_type;

            if (item == TYPE_ROULETTE) {
                item = static_cast<Type>(m_icon.m_item);
            }
            CreateVacuumItemBox(&vacuum, item, &m_charInfo->m_position, &m_charInfo->m_rotation);
            m_state = STATE_VACUUMED;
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
    if (m_box) {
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
    : Gadget(parent, owner), m_itemParam(ItemBox::TYPE_RING5) {
    m_name = s_name;
    m_charInfo = CreateGadgetCharInfo(CharInfo::ID_ITEM_BOX, CharInfo::CATEGORY_GADGET, "ItemBox");
    ReadOwner(owner);
    m_box = boost::shared_ptr<ItemBox>(new ItemBox(m_item, 0.0f));
    UpdateBox();
}

SetItemBoxTask::~SetItemBoxTask() {}

void SetItemBoxTask::UpdateBody(float dt) {
    if (m_box) {
        if (m_box->IsTaken()) {
            if (m_owner) {
                m_owner->Deactivate();
            }
            Finish();
        } else {
            m_box->Update(dt);
        }
    }
}

void SetItemBoxTask::ResetFromOwner(SetAdapter *owner) {
    ItemBox::Type previousItem = m_item;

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
    m_item = static_cast<ItemBox::Type>(m_itemParam);
}

void SetItemBoxTask::UpdateBox() {
    if (m_box) {
        m_box->SetTransform(&m_charInfo->m_position, &m_charInfo->m_rotation);
    }
}

} // namespace SetItem

void SetItem::SetItemBoxTask::Initialize() {
    RequestResourceByIndex(CommonGadgetFile::ITEMBOX_BIN, REQUEST_BIN);
}

void SetItem::SetItemBoxTask::Finalize() {}

void SetItem::SetItemBoxTask::Create(SetAdapter *owner) {
    new SetItemBoxTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

/* The label callback of the "item" parameter (name inferred): the name of the item type the value
 * selects, or null. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    if (cursor->m_index == 0) {
        return ItemBox::GetItemName(static_cast<ItemBox::Type>(cursor->m_value));
    }

    return 0;
}

namespace SetItem {

void ItemBoxTask::Create(ItemBox::Type type, const Vector3 *position, Angle3 *rotation,
                         float delay) {
    if (type >= 0 && type < ItemBox::TYPE_COUNT) {
        boost::shared_ptr<ItemBox> box = boost::shared_ptr<ItemBox>(new ItemBox(type, delay));

        box->SetTransform(position, rotation);

        /* The parent is looked up before the allocation (as the original does, 0x8010B8A4), so the
         * lookup happens even when the allocation fails: TaskManager::Instance
         * constructs and registers its static object on its first call, and written in the
         * new-expression the lookup would be skipped when the allocation returns null. */
        Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);

        new ItemBoxTask(parent, box);
    }
}

const char *ItemBox::GetItemName(Type type) {
    if (type >= 0 && type < TYPE_COUNT) {
        return s_itemNames[type];
    }
    return 0;
}

VacuumItemBox::VacuumItemBox(VacuumCommand *command, ItemBox::Type item)
    : VacuumObject(SelectAbsorbVacuumKind(command), command), m_item(item) {
    m_model = CreateGadgetModelInfo(RESOURCE_COMMON_GADGET, CommonGadgetFile::ITEMBOX_BIN);
    m_model->CreateModel(m_item, 0);
}

void VacuumItemBox::Update(float dt) {
    VacuumObject::Update(dt);

    Vector3 position = GetPosition();
    Angle3 rotation = GetRotation();

    if (m_model) {
        Matrix34 matrix;

        matrix = g_identityMatrix;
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

    if (charInfo) {
        ItemBoxHitContext context;

        context.position = GetPosition();
        context.item = m_item;
        /* The context's constructor has already cleared done, but the original stores 0 to it
         * again here (0x8010B608); without this store the function is 8 bytes shorter. */
        context.done = false;
        GiveItem(charInfo, &context);
    }
}

} // namespace SetItem

static void CreateVacuumItemBox(VacuumCommand *command, ItemBox::Type item, const Vector3 *position,
                                const Angle3 *rotation) {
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
    {PARAM_SINT32, "item", ItemBox::TYPE_RING5, ItemBox::TYPE_RING5, ItemBox::TYPE_ROULETTE, 0.0f,
     0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_itemBoxGadgetTypeInfo = {
    "ITEM_BOX",
    SetItem::SetItemBoxTask::Initialize,
    SetItem::SetItemBoxTask::Finalize,
    SetItem::SetItemBoxTask::Create,
    0,
    0,
    0x12,
    1,
    0,
    10,
    s_paramInfo,
};

const char *SetItem::ItemBox::s_itemNames[SetItem::ItemBox::TYPE_COUNT] = {
    "Ring5",    "Ring10", "Ring20", "Barrier", "Heatbarrier", "Magnetbarrier",
    "Unbeaten", "Blank",  "1UP",    "Recover", "Roulette",
};
