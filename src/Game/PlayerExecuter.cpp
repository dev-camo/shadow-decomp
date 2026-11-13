/* Player::Executer (class name from RTTI): the task that runs a player's behaviours, and
 * Player::WaitTalkingCommand, the command it sends. The file name is inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PlayerExecuter.h"
#include "Game/CharCommand.h"
#include "Game/CharInfo.h"
#include "Game/HintController.h"
#include "Game/Player.h"
#include "Game/PlayerCommands.h"
#include "Game/PlayerMotion.h"
#include "Game/PlayerOption.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/UnkManager_8006D6A8.h"
#include "Game/UnkManager_8006F754.h"
#include "Game/UnkManager_80079808.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8007A34C.h"
#include "Game/fn_8040_random.h"
#include "Game/fn_8040_vector_types.h"

namespace Player {

/* Player::WaitTalkingCommand (class name from RTTI, with CharCommand and Player::PlayerCommand
 * as its bases): the command with the id 0x132, which fn_800A72E4 sends. It adds no members and
 * overrides no virtual function, and its destructor is the implicit one: the original's
 * (0x800A826C in USA (GUPE8P)) is at the end of this file's code. The constructor is defined in
 * the class: its only copy (0x800A7488) follows fn_800A72E4, its only caller. Player::Executer's
 * command handler answers the command with a call of fn_802F2A9C or fn_802F299C
 * (Game/HintController.h). */
class WaitTalkingCommand : public PlayerCommand {
  public:
    WaitTalkingCommand() : PlayerCommand(0x132, 4) {}
};
CHECK_SIZEOF(WaitTalkingCommand, 0x14);

/* The id that fn_800A7F14 passes to a new behaviour as the previous one when there is no
 * current behaviour, and that the destructor passes to the current behaviour as the next one
 * (name inferred). */
static const int kNoBehavior = 0x25;

Executer::Executer(Task *parent, const boost::shared_ptr<PlayerBase> &player)
    : Task(parent), m_player(player) {
    m_player->field_0x22C = this;
    field_0x48 = 10.0f;
    field_0x4C = 0;
}

Executer::~Executer() {
    if (m_behavior.get() != 0) {
        m_behavior->fn_802EB454(kNoBehavior);
    }
    m_player->field_0x22C = 0;
}

void Executer::fn_800A8078(const boost::shared_ptr<Behavior::Factory> &factory) {
    m_factory = factory;
}

bool Executer::fn_800A7F14(const Behavior::InitializeArgs &args) {
    int previousId;
    if (m_behavior.get() != 0) {
        previousId = m_behavior->m_id;
    } else {
        previousId = kNoBehavior;
    }

    boost::shared_ptr<Behavior::Behavior> behavior = m_factory->Create(args.m_id);
    field_0x48 = 10.0f;
    if (behavior.get() != 0 && behavior->fn_802EB530(previousId, args)) {
        if (m_behavior.get() != 0) {
            m_behavior->fn_802EB454(behavior->m_id);
        }
        m_behavior = behavior;
        if (m_behavior.get() != 0) {
            m_behavior->fn_802EB4B8(previousId, args);
        }
        return true;
    }
    return false;
}

bool Executer::fn_800A7EEC(int id) {
    if (m_behavior.get() != 0 && id == m_behavior->m_id) {
        return true;
    }
    return false;
}

/* Runs one update with the float that the player's pointer at 0x60 refers to: fn_800A72E4, the
 * player's fn_80078F64, fn_800A7700, the normalisation of the player's vector at 0xB8 when its
 * length is greater than 1, the current behaviour's Update, fn_800A750C, and then the player's
 * updates: its record ring (fn_80078D34), the object at 0x248 (fn_80095AD0 while bit 0x43 of the
 * bit set at 0xA8 is set, fn_80095AF4 otherwise, then fn_80095A88), slot 1 of the object at 0x24C
 * and the options at 0x254. It then clears the vectors at 0x24 and 0xB8 and bit 0x1B of the bit
 * set, copies the position to 0xD0 and calls fn_80078E84. */
void Executer::fn_800A7D78() {
    float dt = *m_player->field_0x60;

    fn_800A72E4(dt);
    fn_80078F64(m_player.get(), dt);
    fn_800A7700();
    if (fn_8040CF2C(m_player->field_0xB8) > 1.0f) {
        fn_8040CE74(&m_player->field_0xB8);
    }
    if (m_behavior.get() != 0) {
        boost::shared_ptr<Behavior::Behavior> behavior = m_behavior;
        behavior->Update(dt);
    }
    fn_800A750C(dt);

    fn_80078D34(m_player.get());
    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x43)) {
        fn_80095AD0(m_player->field_0x248);
    } else {
        fn_80095AF4(m_player->field_0x248);
    }
    fn_80095A88(m_player->field_0x248);
    m_player->field_0x24C->UnkSlot1();
    m_player->field_0x254->fn_800AAE14();

    fn_8040CE60(&m_player->field_0x24);
    fn_8040CE60(&m_player->field_0xB8);
    fn_80076CC8(m_player->field_0xA8.field_0x0, 0x1B);
    m_player->field_0xD0 = m_player->m_position;
    fn_80078E84(m_player.get());
}

/* Handles the commands that reach the executer. For every command it handles except ids 3 and
 * 0x17 it sets bit 1 of the command's flags:
 * - 1 (AccelerateInputCommand): unless the vector's squared length compares below 1e-4 (so an
 *   unordered value also passes), sets bit 0x1B of the player's bit set at 0xA8 and adds the
 *   vector to the player's vector at 0xB8.
 * - 2 (SetPositionCommand): stores the position at 0xD0, in the position and at 0xDC.
 * - 3 (SetAngleCommand): passes the player to the command's fn_801D9CFC, then sets the player's
 *   rotation to the angles (fn_8040F364) of the directions (0, 0, -1) and (0, 1, 0) turned by
 *   the product (fn_8001E044) of the inverse of the matrix at 0x1E4 and the rotation by the
 *   player's angles about the y, x and z axes.
 * - 5 (SetVelocityCommand): adds the velocity to the player's vector at 0x18, then clears bit 2
 *   of the bit set when that vector points along the vector at 0x1C8 (positive dot product).
 * - 0xB and 0xC: nothing else.
 * - 0x17 (SetTransparentCommand): passes the word at 0x1C and the float to fn_80078F1C.
 * - 0x18 (SetLightCommand): passes the word to fn_800AA638 of the player's motion task, when the
 *   player has one.
 * - 0x1C (ScoreCommand): passes the words at 0x18, 0x1C and 0x14 to fn_8016F5B8 for the
 *   counters 0, 1 and 2 of the entry of fn_80079808's table for the player's word at 0x54 (0 when
 *   it is -1), when there is one, and the words at 0x24 and 0x20 to fn_8016F0CC for the entries
 *   0 and 1 of that object's state at 0x70C, when fn_80079808 returns one.
 * - 0x132 (Player::WaitTalkingCommand): calls fn_802F2A9C when the player's word at 0x5C is 1
 *   and otherwise fn_802F299C with a weak pointer to the player, passing 0.005 to either as the
 *   chance with which it requests message 441 instead of a randomly chosen one. */
void Executer::fn_800A78FC(CharCommand *command) {
    switch (command->m_type) {
    case 1: {
        AccelerateInputCommand *input = static_cast<AccelerateInputCommand *>(command);
        if (!(input->m_vector.x * input->m_vector.x + input->m_vector.y * input->m_vector.y +
                  input->m_vector.z * input->m_vector.z <
              1e-4f)) {
            fn_80076CA8(m_player->field_0xA8.field_0x0, 0x1B);
            Fn8040Vector3 vector(input->m_vector);
            AddVector(&m_player->field_0xB8, vector);
        }
        command->m_flags |= 2;
        break;
    }
    case 2: {
        SetPositionCommand *position = static_cast<SetPositionCommand *>(command);
        m_player->field_0xD0 = position->m_position;
        m_player->m_position = position->m_position;
        m_player->field_0xDC = position->m_position;
        command->m_flags |= 2;
        break;
    }
    case 5:
        AddVector(&m_player->field_0x18, static_cast<SetVelocityCommand *>(command)->m_velocity);
        if (fn_8040CF90(m_player->field_0x18, m_player->field_0x1C8) > 0.0f) {
            fn_80076CC8(m_player->field_0xA8.field_0x0, 2);
        }
        command->m_flags |= 2;
        break;
    case 3: {
        command->fn_801D9CFC(m_player);
        Fn8040Matrix34 matrix = lbl_805E0720;
        fn_8040B848(&matrix, m_player->m_rotation.y);
        fn_8040B884(&matrix, m_player->m_rotation.x);
        fn_8040B80C(&matrix, m_player->m_rotation.z);
        Fn8040Matrix34 inverse = fn_8040BEF8(&m_player->field_0x1E4);
        matrix = fn_8001E044(&inverse, &matrix);
        Fn8040Vector3 forward;
        Fn8040Vector3 up;
        forward = matrix * Fn8040Vector3(0.0f, 0.0f, -1.0f);
        up = matrix * Fn8040Vector3(0.0f, 1.0f, 0.0f);
        m_player->m_rotation = fn_8040F364(forward, up);
        break;
    }
    case 0xB:
    case 0xC:
        command->m_flags |= 2;
        break;
    case 0x17: {
        SetTransparentCommand *transparent = static_cast<SetTransparentCommand *>(command);
        fn_80078F1C(m_player.get(), transparent->field_0x1C, transparent->m_alpha);
        break;
    }
    case 0x18:
        if (m_player->field_0x230 != 0) {
            m_player->field_0x230->fn_800AA638(static_cast<SetLightCommand *>(command)->field_0x14);
        }
        command->m_flags |= 2;
        break;
    case 0x1C: {
        ScoreCommand *score = static_cast<ScoreCommand *>(command);
        int index = m_player->field_0x54;
        if (index == -1) {
            index = 0;
        }
        UnkEntry_80178B5C *entry = fn_80178B5C(fn_80079808(), index);
        if (entry != 0) {
            fn_8016F5B8(&entry->field_0x2C, 0, score->field_0x18);
            fn_8016F5B8(&entry->field_0x2C, 1, score->field_0x1C);
            fn_8016F5B8(&entry->field_0x2C, 2, score->field_0x14);
        }
        UnkManager_80079808 *manager = fn_80079808();
        if (manager != 0) {
            fn_8016F0CC(&manager->field_0x70C, 0, score->field_0x24);
            fn_8016F0CC(&manager->field_0x70C, 1, score->field_0x20);
        }
        command->m_flags |= 2;
        break;
    }
    case 0x132:
        if (m_player->field_0x5C == 1) {
            fn_802F2A9C(0.005f);
        } else {
            fn_802F299C(m_player, 0.005f);
        }
        command->m_flags |= 2;
        break;
    }
}

/* Unless bit 0x39 of the player's bit set at 0xA8 is set, sets the player's vector at 0xF4 to
 * the one at 0xE8, or through fn_800932B4 when bit 0x3E is set. It then sets the rotation at
 * 0x10C to the one that turns (0, 1, 0) onto that vector, the matrix at 0x11C to its rotation and
 * the matrix at 0x14C to that matrix's inverse, and clears the vector at 0x100. When bit 0 of the
 * bit set is set, it sets that vector to s times the vector at 0x1C8 (bit 0xD clear and bit 0 of
 * the flags at 0xA0 set) or at 0xF4, where s is -0.0625 (bit 1 set), otherwise -800 (bit 2 set),
 * otherwise -320, and adds it to CharInfo's vector at 0x24. */
void Executer::fn_800A7700() {
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x39)) {
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0x3E)) {
            fn_800932B4(m_player);
        } else {
            m_player->field_0xF4 = m_player->field_0xE8;
        }
    }

    const Fn8040Vector4 &rotation = fn_800934FC(m_player->field_0xF4);
    fn_8007A34C(&m_player->field_0x10C, &rotation);
    Fn8040Matrix34 matrix;
    fn_8040B228(&matrix, &m_player->field_0x10C);
    m_player->field_0x11C = matrix;
    m_player->field_0x14C = fn_8040BEF8(&m_player->field_0x11C);
    fn_8040CE60(&m_player->field_0x100);

    if (fn_8006CD78(m_player->field_0xA8.field_0x0, 0)) {
        float scale;
        if (fn_8006CD78(m_player->field_0xA8.field_0x0, 1)) {
            scale = -0.0625f;
        } else if (fn_8006CD78(m_player->field_0xA8.field_0x0, 2)) {
            scale = -800.0f;
        } else {
            scale = -320.0f;
        }
        if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0xD) && m_player->field_0xA0.Test(0)) {
            m_player->field_0x100 = m_player->field_0x1C8 * scale;
        } else {
            m_player->field_0x100 = m_player->field_0xF4 * scale;
        }
        AddVector(&m_player->field_0x24, m_player->field_0x100);
    }
}

/* Unless bit 0x38 of the player's bit set at 0xA8 is set, turns the player's rotation towards a
 * target by min(30 * dt, 1) (fn_8040F16C, order 2). The target keeps only the y angle, unless the
 * absolute dot product of the vector at 0xF4 and the direction that fn_800796DC gives for the
 * player is above 0.985: then it is the rotation (fn_8040F364) of the direction that
 * fn_80079698 gives, turned by the inverse of the matrix at 0x11C and negated unless the dot
 * product is negative, with the vector at 0xF4 as the up direction. Then, in every case, wraps
 * the three angles into the range -pi to pi (fn_8040E99C). */
void Executer::fn_800A750C(float dt) {
    if (!fn_8006CD78(m_player->field_0xA8.field_0x0, 0x38)) {
        UnkRotation3 target(0.0f, 0.0f, 0.0f);
        const Fn8040Vector3 &direction = fn_800796DC(m_player.get());
        float dot = fn_8040CF90(m_player->field_0xF4, direction);
        if (fn_8000A980(dot) > 0.985f) {
            Fn8040Matrix34 inverse = fn_8040BEF8(&m_player->field_0x11C);
            Fn8040Vector3 up(m_player->field_0xF4);
            Fn8040Vector3 forward =
                inverse * fn_80079698(m_player.get()) * (dot < 0.0f ? 1.0f : -1.0f);
            target = fn_8040F364(forward, up);
        } else {
            target.x = 0.0f;
            target.y = m_player->m_rotation.y;
            target.z = 0.0f;
        }

        float rate = 30.0f * dt;
        float t = 1.0f;
        if (rate < t) {
            t = rate;
        }
        m_player->m_rotation = fn_8040F16C(&m_player->m_rotation, &target, 2, t);
    }

    m_player->m_rotation.x = fn_8040E99C(m_player->m_rotation.x);
    m_player->m_rotation.y = fn_8040E99C(m_player->m_rotation.y);
    m_player->m_rotation.z = fn_8040E99C(m_player->m_rotation.z);
}

/* While the player's word at 0x54 is not -1: unless bit 9 of the player's flags at 0xA0 is set
 * and the float at 0x84 of the object that fn_8006F8D0 returns for the player is not 0, sets
 * field_0x48 to 20. Otherwise it subtracts dt from field_0x48, and once that is no longer
 * positive it sends a new Player::WaitTalkingCommand, increments field_0x4C and sets field_0x48
 * to 20. The command goes to the player, or, when the word at 0x20 of fn_8006D6A8's manager is 0
 * or 2 and bit 8 of fn_8040EA90(0x7FFF) is clear, to the character that fn_8007488C returns for
 * the id from fn_800747E0 when that character still exists. */
void Executer::fn_800A72E4(float dt) {
    if (m_player->field_0x54 == -1) {
        return;
    }

    if (!m_player->field_0xA0.Test(9) || fn_8006F8D0(m_player.get())->field_0x84 == 0.0f) {
        field_0x48 = 20.0f;
        return;
    }

    field_0x48 -= dt;
    if (field_0x48 <= 0.0f) {
        int mode = fn_8006D6A8()->field_0x20;
        boost::shared_ptr<CharInfo> receiver(m_player);
        switch (mode) {
        case 0:
        case 2:
            if (!(fn_8040EA90(0x7FFF) & 0x100)) {
                UnkManager_8006F754 *manager = fn_8006F754();
                boost::weak_ptr<CharInfo> character = fn_8007488C(manager, fn_800747E0(manager));
                if (!character.expired()) {
                    receiver = character.lock();
                }
            }
            break;
        }
        receiver->fn_801DC980(new WaitTalkingCommand());
        field_0x4C++;
        field_0x48 = 20.0f;
    }
}

} // namespace Player
