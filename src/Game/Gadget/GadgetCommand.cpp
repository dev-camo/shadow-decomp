/* GadgetCommand::GadgetCommand's out-of-line members (class name from RTTI). The file name is
 * inferred from the class and the file's place among the Gadget files. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Gadget/GadgetCommand.h"

namespace GadgetCommand {

/* The names of the commands; the table's name is inferred. */
static const struct {
    GadgetCommand::Type type;
    const char *name;
} s_commandNames[] = {
    {GadgetCommand::TYPE_MOVE_START, "MoveStart"},
    {GadgetCommand::TYPE_MOVE_END, "MoveEnd"},
    {GadgetCommand::TYPE_ATTACK_START, "AttackStart"},
    {GadgetCommand::TYPE_ATTACK_END, "AttackEnd"},
};

/* Returns the name of the command's type, or "Unknown GadgetCommand ?" for any other type. */
const char *GadgetCommand::GetName() const {
    for (int i = 0; i < 4; i++) {
        if (m_type == s_commandNames[i].type) {
            return s_commandNames[i].name;
        }
    }
    return "Unknown GadgetCommand ?";
}

GadgetCommand::~GadgetCommand() {}

} // namespace GadgetCommand
