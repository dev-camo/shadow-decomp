/* The fly-type NPC control. The file name and the class's unnamed namespace come from the RTTI
 * name "@unnamed@NpcControlFlyType_cpp@::NpcFlyType". Method names marked "(name inferred)" are
 * not original. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/NpcControlFlyType.h"
#include "Game/MinMax.h"
#include "Game/Npc.h"
#include "Game/PlayerCommands.h"
#include "Game/fn_8005AE20.h"
#include "Game/fn_801F42C8.h"
#include "Game/fn_802285A0.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"
#include <math.h>

using Player::PlayerBase;
using Player::Control::ControlBase;
using Player::Control::InitializeArgs;
using Player::Npc::Npc;

namespace {

/* NpcFlyType (class name from RTTI, with Player::Control::ControlBase as its only base): the
 * control with id 2, 0x34 bytes. Each update moves a point near the player that the NPC's
 * fn_8007363C refers to (fn_801F34EC) and, while the NPC's fn_80073708 holds, sends the NPC an
 * AccelerateCommand derived from the followed player's movement and an AccelerateInputCommand
 * towards the point (fn_801F32B4). Member names are inferred.
 *
 * The control tests none of the following (addresses are USA (GUPE8P) ones):
 * - The constructor reads the player's character index at 0x64 (0x801F3898, 0x801F38B0,
 *   0x801F38C8) and indexes the 20-record table at 0x804F1834 with it, so the player must be
 *   live and the index must be 0 to 19.
 * - Whenever Update gets past fn_801F42C8, the player must be a Player::Npc::Npc and the NPC's
 *   state at 0x290 must be live: fn_801F34EC calls m_npc's fn_8007363C (0x801F3518), which loads
 *   that state (0x80073648) and copies its weak pointer at 0x1C, without testing m_npc or
 *   fn_80073708;
 *   fn_801F32B4 calls m_npc's fn_80073708 (0x801F32D4), which reads the state (0x80073718).
 * - When fn_801F32B4 sends the AccelerateCommand, the followed player's history at 0x250 must be
 *   live: the pointer is loaded (0x801F33B0) and passed to fn_800A82C8 (0x801F33B4), which returns
 *   a record of the history's array at 0x4, and the vector at 0x24 of that record goes to
 *   fn_8040CD74 (0x801F33CC). */
class NpcFlyType : public ControlBase {
  public:
    NpcFlyType(const boost::shared_ptr<PlayerBase> &player);
    virtual ~NpcFlyType();
    /* Starts the point at the player's position. Neither argument is read. */
    virtual void fn_8009E1A4(int previousId, const InitializeArgs &args);
    /* Empty. */
    virtual void fn_8009E17C(int nextId);
    /* Unless fn_801F42C8 returns true for the player, moves the point and then sends the commands.
     * The argument is not read. */
    virtual void Update(float dt);

    void fn_801F34EC();
    void fn_801F32B4();

    /* "NpcFlyType", which the constructor passes to the base (name inferred). */
    static const char *s_name;

    /* The player as a Player::Npc::Npc (null when it is not one). */
    /* 0x14 */ boost::shared_ptr<Npc> m_npc;
    /* The point that the NPC is steered to (see fn_801F34EC). */
    /* 0x1C */ Fn8040Vector3 m_point;
    /* The three floats at 0xC of the player's record in the character table: the longest distance
     * of the point from the goal, which is also the distance to the followed player below which
     * the steering is slowed; the height of the goal above that player; and the goal's distance
     * to the side (see fn_801F34EC and fn_801F32B4). */
    /* 0x28 */ float m_radius;
    /* 0x2C */ float m_height;
    /* 0x30 */ float m_sideDistance;
};
CHECK_SIZEOF(NpcFlyType, 0x34);

const char *NpcFlyType::s_name = "NpcFlyType";

NpcFlyType::NpcFlyType(const boost::shared_ptr<PlayerBase> &player)
    : ControlBase(player, s_name, 2) {
    m_npc = boost::dynamic_pointer_cast<Npc>(m_player);
    m_radius = lbl_804F1834[m_player->GetCharacter()].field_0xC;
    m_height = lbl_804F1834[m_player->GetCharacter()].field_0x10;
    m_sideDistance = lbl_804F1834[m_player->GetCharacter()].field_0x14;
}

NpcFlyType::~NpcFlyType() {}

void NpcFlyType::fn_8009E1A4(int, const InitializeArgs &) {
    m_point = m_player->m_position;
}

void NpcFlyType::fn_8009E17C(int) {}

void NpcFlyType::Update(float) {
    if (!fn_801F42C8(m_player->field_0x260, m_player->m_position)) {
        fn_801F34EC();
        fn_801F32B4();
    }
}

/* Moves the point (name inferred). With the followed player's vectors from fn_80079698 (its up
 * direction, inferred) and fn_800796DC (its forward direction) and the normalised cross product
 * of the second with the first, the goal is the followed player's position plus m_height along
 * the up direction, plus or minus m_sideDistance along the cross product: plus when the NPC is on
 * that side (dot product not below 0). The point's offset from the goal keeps its part along the
 * up direction between 0 and fn_8005AE20(1.0f) (10): a negative part is removed and a larger one
 * cut to that height. When the offset was longer than m_radius before that, it becomes its
 * direction times m_radius. The point becomes the goal plus the offset. */
void NpcFlyType::fn_801F34EC() {
    boost::shared_ptr<PlayerBase> followed = m_npc->fn_8007363C().lock();
    if (followed.get() != 0) {
        Fn8040Vector3 up = fn_80079698(followed.get());
        Fn8040Vector3 forward = fn_800796DC(followed.get());
        Fn8040Vector3 side = fn_8040CEE8(fn_8040CFB8(forward, up));
        Fn8040Vector3 goal = followed->m_position + up * m_height;
        if (fn_8040CF90(side, m_player->m_position - followed->m_position) >= 0.0f) {
            AddVector(&goal, side * m_sideDistance);
        } else {
            SubtractVector(&goal, side * m_sideDistance);
        }

        Fn8040Vector3 offset = m_point - goal;
        float distance = fn_8040CF50(offset);
        float height = fn_8040CF90(offset, up);
        if (height < 0.0f) {
            SubtractVector(&offset, up * height);
        } else if (height > fn_8005AE20(1.0f)) {
            SubtractVector(&offset, up * (height - fn_8005AE20(1.0f)));
        }
        if (distance > m_radius) {
            offset = fn_8040CEE8(offset) * m_radius;
        }
        m_point = goal + offset;
    }
}

/* Sends the commands (name inferred). When the dot product of the followed player's forward
 * direction (fn_800796DC) with the normalised direction from the NPC to that player is above 0.26,
 * it sends an AccelerateCommand with the vector at 0x24 of the followed player's newest history
 * record (fn_800A82C8 with 0) minus the followed player's vector at 0x100, scaled by the fourth
 * root of (dot - 0.26) / 0.74 clamped to [0, 1]. Then it sends an AccelerateInputCommand with the
 * normalised direction from the NPC to the point, scaled by the distance over 20 when the distance
 * is below 20, and by 0.25 when the followed player is nearer to the NPC than m_radius. Both
 * commands are sent with 4 and are null when their allocation fails. */
void NpcFlyType::fn_801F32B4() {
    if (m_npc->fn_80073708()) {
        boost::shared_ptr<PlayerBase> followed = m_npc->fn_8007363C().lock();
        if (followed.get() != 0) {
            Fn8040Vector3 toFollowed = followed->m_position - m_npc->m_position;
            float facing = Dot(fn_800796DC(followed.get()), fn_8040CEE8(toFollowed));
            if (facing > 0.26f) {
                float scale = (facing - 0.26f) / 0.74f;
                scale = Clamp(scale, 0.0f, 1.0f);
                scale = pow(scale, 0.25);
                UnkPlayerRecord_80078CEC *record = followed->field_0x250->fn_800A82C8(0);
                Fn8040Vector3 delta = record->field_0x24 - followed->field_0x100;
                m_player->fn_801DC980(new AccelerateCommand(delta * scale, 4));
            }

            Fn8040Vector3 direction = m_point - m_npc->m_position;
            float distance = fn_8040CF50(direction);
            fn_8040CE74(&direction);
            if (distance < 20.0f) {
                fn_8040CE38(&direction, distance / 20.0f);
            }
            if (fn_8040CF50(toFollowed) < m_radius) {
                fn_8040CE38(&direction, 0.25f);
            }
            m_player->fn_801DC980(new AccelerateInputCommand(direction, 4));
        }
    }
}

} // namespace

ControlBase *fn_801F326C(const boost::shared_ptr<PlayerBase> &player) {
    return new NpcFlyType(player);
}
