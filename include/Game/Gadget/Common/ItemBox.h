#ifndef GAME_GADGET_COMMON_ITEMBOX_H
#define GAME_GADGET_COMMON_ITEMBOX_H

#include "Game/Collision/CharaColliAttack.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Gadget/GadgetModelInfo.h"
#include "Game/Common/Target.h"
#include "Game/System/Task.h"
#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetCharCollision.h"
#include "Game/System/Render.h"
#include "Game/Common/VacuumObject.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class CharCommand;
struct RpClump;

namespace SetItem {

/* What an item box draws inside itself (placeholder name: the binary does not name it). Its
 * constructor (0x8010DE30) clears every member except m_sphereClump. */
struct ItemBoxIcon {
    ItemBoxIcon()
        : m_clump(0), m_position(0.0f, 0.0f, 0.0f), m_rotation(0.0f, 0.0f, 0.0f), m_item(0),
          m_timer(0.0f) {}

    /* The model of the item shown, or null for none (ItemBox::LoadIcon). */
    /* 0x00 */ RpClump *m_clump;
    /* ITEMBOX00.DFF, the sphere of the box, fetched together with m_clump: ItemBox::OnDraw draws
     * only when both are loaded and does not use this one otherwise. */
    /* 0x04 */ RpClump *m_sphereClump;
    /* 0x08 */ Vector3 m_position;
    /* 0x14 */ Angle3 m_rotation;
    /* 0x20 */ s32 m_item;    /* the item shown, an ItemBox::Type */
    /* 0x24 */ float m_timer; /* the roulette's countdown to the next item (see ItemBox::Update) */
};
CHECK_SIZEOF_GC(SetItem::ItemBoxIcon, 0x28);

/* SetItem::ItemBox (class name from the RTTI of boost's checked_deleter<SetItem::ItemBox>, which
 * owns it through shared pointers): an item box holding one of the items in s_itemNames, with the
 * model of ITEMBOX.BIN, a character info whose command handler reacts to a VacuumCommand, a
 * BindCommand and a ReleaseCommand, a draw layer that draws the item's icon and a Target. A
 * TYPE_ROULETTE box cycles through the items TYPE_RING5 to TYPE_1UP in STATE_ROULETTE (see Update).
 * While FLAG_ENABLED is set and the state is STATE_WAITING or STATE_ROULETTE, GiveItem sends a
 * player or NPC that touches the box, or the owner of an accepted attack on it, a
 * Player::GetItemCommand for the item shown (see OnCollision and OnDamage for the conditions); a
 * VacuumCommand makes a VacuumItemBox for the item instead (see OnCommand). Behaviour inferred;
 * member names and method names are inferred from the code. */
class ItemBox {
  public:
    /* The values of the "item" parameter, named after the descriptor's value labels (s_itemNames):
     * what a box holds. An enumeration in the original too: m_type is a word in the GameCube
     * releases (USA (GUPE8P) 0x8010D898) and a single byte in the PS2 release (SLUS-21261,
     * 0x34C3EC), as the enumerations of the two compilers are. */
    enum Type {
        TYPE_RING5 = 0,
        TYPE_RING10 = 1,
        TYPE_RING20 = 2,
        TYPE_BARRIER = 3,
        TYPE_HEAT_BARRIER = 4,
        TYPE_MAGNET_BARRIER = 5,
        TYPE_UNBEATEN = 6,
        TYPE_BLANK = 7,
        TYPE_1UP = 8,
        TYPE_RECOVER = 9,
        TYPE_ROULETTE = 10,
        TYPE_COUNT = 11
    };

    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0, /* until the first update */
        STATE_WAITING = 1,
        STATE_ROULETTE = 2, /* waits as well, and changes the item shown (see Update) */
        /* OnCollision or OnDamage has requested the item, which does not guarantee that the
         * character got it. */
        STATE_TAKEN = 3,
        STATE_VACUUMED = 4 /* a VacuumCommand has used up the box */
    };

    /* Flag bits (names inferred). */
    enum Flag {
        FLAG_ENABLED = 0, /* touching the box or an attack opens it (see OnCommand) */
        FLAG_TAKEN = 1,   /* the box has been used up */
        FLAG_CALLBACKS_SET = 2
    };

    /* delay goes to m_delay (see Update). */
    ItemBox(Type type, float delay);
    ~ItemBox();

    /* Advances the model by dt (when there is one) and subtracts dt from m_delay. In the first
     * update in which m_delay is below 0 (FLAG_CALLBACKS_SET still clear), it sets the model's
     * collision callback and, when the model has the attack object "col", that object's callback,
     * and sets FLAG_CALLBACKS_SET. Every update, also one before that, then acts on m_state:
     * - STATE_START becomes STATE_WAITING, or STATE_ROULETTE with the item shown set to TYPE_RING5
     *   for a TYPE_ROULETTE box, and the icon is loaded.
     * - STATE_ROULETTE subtracts dt from the icon's timer and, when the result is <= 0, resets the
     *   timer to 0.5, advances the item shown by one (from TYPE_1UP back to TYPE_RING5) and loads
     *   its icon. An update advances the item at most once. With the timer at 0, as UpdateModels
     *   leaves it, the first update in this state already advances the item (unless dt is
     *   negative), so TYPE_RING5 is shown only until then.
     * - STATE_TAKEN and STATE_VACUUMED set FLAG_TAKEN. */
    void Update(float dt);
    /* Returns GadgetUtility::IsFarFromCameras of the character info's position (name inferred):
     * false when the squared distance to the camera, or also to the second one while
     * g_gameState.currentStage.isTwoPlayer is set, is below squaredDistance. */
    bool IsFarFromCameras(float squaredDistance);
    /* Moves the character info and updates the model, the icon and the Target (name inferred).
     * rotation is not const (inferred from the load order): the original loads each of its
     * components only after storing the previous one, as this compiler does when the stores may
     * change the source (with a const pointer the second component is loaded before the first
     * store). */
    void SetTransform(const Vector3 *position, Angle3 *rotation);
    /* Places the model at the character info's matrix (when there is a model), copies the
     * character info's position and rotation to the icon, clears the icon's timer and moves the
     * Target (when there is one) to the position (name inferred). */
    void UpdateModels();
    /* The model's collision callback (name inferred): while FLAG_ENABLED is set and the state is
     * STATE_WAITING or STATE_ROULETTE, passes the players and NPCs that touch the box to GiveItem
     * (ForEachPlayerOrNpcHit), which sends the first of them the command for the item shown, and
     * then enters STATE_TAKEN. */
    void OnCollision(ColliDetectArgs &args);
    /* The damage callback (name inferred). While FLAG_ENABLED is set and the state is STATE_WAITING
     * or STATE_ROULETTE, an attacker that takes items (CharInfo::CanGetItem) is passed to GiveItem,
     * which sends it the command for the item shown, the state becomes STATE_TAKEN and the result
     * is ATTACK_RESULT_DESTROYED. Every other attack is blocked. */
    void OnDamage(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Loads the icon model of the item shown, or clears both icon models when the item has none
     * (name inferred). */
    void LoadIcon();
    /* The draw layer's callback (name inferred): when both icon models are loaded and a sphere of
     * radius 10 at the icon's position is in the current camera's view, turns the icon by the
     * angles of camera unit 0's view, moves it to the icon's position and draws it. */
    void OnDraw(RednerDrawArgs &args);
    /* The character info's command handler (name inferred): a BindCommand clears FLAG_ENABLED and,
     * when it is set, Status::Enabled of the Target; a ReleaseCommand sets FLAG_ENABLED and, when
     * it is clear, Status::Enabled of the Target; a VacuumCommand, unless FLAG_TAKEN is set, makes
     * a VacuumItemBox for the item (the item shown for a TYPE_ROULETTE box) and enters
     * STATE_VACUUMED. */
    void OnCommand(CharCommand &command);

    /* Whether the box has been used up (name inferred). */
    bool IsTaken() const {
        return m_flags.Test(FLAG_TAKEN);
    }

    /* Returns type's entry of s_itemNames, or null when type is below 0 or not below TYPE_COUNT.
     * The label callbacks of the CONTAINER and HRD_CONTAINER gadgets call it as well as this
     * gadget's. */
    static const char *GetItemName(Type type);

    /* The item names, in type order (name inferred). */
    static const char *s_itemNames[TYPE_COUNT];

    /* 0x00 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x08 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x10 */ boost::shared_ptr<Render> m_layer;
    /* 0x18 */ boost::shared_ptr<Target> m_target;
    /* 0x20 */ ItemBoxIcon m_icon;
    /* 0x48 */ Type m_type;
    /* 0x4C */ State m_state;
    /* 0x50 */ float m_delay;    /* seconds until the callbacks are set */
    /* 0x54 */ BitSet32 m_flags; /* Flag bits */
};
CHECK_SIZEOF_GC(SetItem::ItemBox, 0x58);
CHECK_SIZEOF_PS2(SetItem::ItemBox, 0x70);

/* SetItem::VacuumItemBox (class name from RTTI, with VacuumObject as its only base): the box's item
 * while a character pulls it in (inferred from the name). Its constructor passes m_item to
 * CreateModel of the model of ITEMBOX.BIN; Update places the model, when there is one, at the
 * object's position and rotation, and OnArrived requests the item for a character info (behaviour
 * inferred). */
class VacuumItemBox : public VacuumObject {
  public:
    VacuumItemBox(VacuumCommand *command, ItemBox::Type item);
    virtual ~VacuumItemBox();
    /* Advances the base object, then, when the model is not null, places the model at the
     * object's position and rotation and advances it by dt. */
    virtual void Update(float dt);
    /* Locks GetOwner's weak pointer and, when it is not null, passes that character info and a
     * context with the object's position (GetPosition) and m_item to GiveItem. */
    virtual void OnArrived();

    /* 0x08 */ ItemBox::Type m_item;
    /* 0x0C */ boost::shared_ptr<GadgetModelInfo> m_model;
};
CHECK_SIZEOF(SetItem::VacuumItemBox, 0x14);

/* SetItem::ItemBoxTask (class name from RTTI, with Task as its only base): the task that keeps an
 * item box that Create places. Each update, when it has a box, it finishes if the box's
 * IsFarFromCameras(1000000.0f) is true (no camera is closer than 1000 units), otherwise if the box
 * is taken, and otherwise updates the box; without a box it does nothing. Method and member names
 * are inferred from the code. */
class ItemBoxTask : public Task {
  public:
    ItemBoxTask(Task *parent, boost::shared_ptr<ItemBox> box);
    virtual ~ItemBoxTask();
    virtual void Update(float dt);

    /* Places an item box of the type at position with the given rotation, kept by an ItemBoxTask
     * under the Gadget root; the box waits delay seconds before it sets its callbacks. Does nothing
     * when type is below 0 or not below TYPE_COUNT. SpawnContainerContents, which creates the
     * contents of the containers, is the only caller. rotation is passed on to
     * ItemBox::SetTransform (not const, inferred from that function's load order). */
    static void Create(ItemBox::Type type, const Vector3 *position, Angle3 *rotation, float delay);

    static const char *s_name;

    /* 0x28 */ boost::shared_ptr<ItemBox> m_box;
};
CHECK_SIZEOF(SetItem::ItemBoxTask, 0x30);

/* SetItem::SetItemBoxTask (class name from RTTI; the gadget's descriptor is "ITEM_BOX"): the gadget
 * that places an item box of the type its "item" parameter selects. Member names and the names of
 * the non-virtual methods are inferred from the code. */
class SetItemBoxTask : public Gadget {
  public:
    SetItemBoxTask(Task *parent, SetAdapter *owner);
    virtual ~SetItemBoxTask();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* Requests ITEMBOX.BIN (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position and rotation from the owner into the character info, copies the
     * owner's parameter block into m_itemParam when its size is 4 (SetAdapter::GetParams; otherwise
     * m_itemParam keeps its value) and copies m_itemParam to m_item (name inferred). */
    void ReadOwner(SetAdapter *owner);
    /* Moves the box to the character info's position and rotation (name inferred). */
    void UpdateBox();

    static const char *s_name;

    /* 0x30 */ boost::shared_ptr<ItemBox> m_box;
    /* Holds the box's position and rotation (m_position, m_rotation), which ReadOwner fills and
     * UpdateBox passes on. */
    /* 0x38 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x40 */ s32 m_itemParam;      /* the "item" parameter, an ItemBox::Type */
    /* 0x44 */ ItemBox::Type m_item; /* m_itemParam as last read */
};
CHECK_SIZEOF(SetItem::SetItemBoxTask, 0x48);

} // namespace SetItem

#endif
