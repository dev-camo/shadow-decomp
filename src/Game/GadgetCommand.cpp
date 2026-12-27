/* GadgetCommand::GadgetCommand's out-of-line members (class name from RTTI) and three effect
 * helpers. The file name is inferred from the class and the file's place among the Gadget files.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/GadgetCommand.h"
#include "Game/EffectElement.h"
#include "Game/EffectLauncher.h"
#include "Game/fn_8040_vector_types.h"

boost::weak_ptr<Effect::System::EffectElement> PlayCommonEffect(const Vector3 *position,
                                                                const Vector3 *direction, int id) {
    /* position must be non-null (unchecked, inferred precondition): LaunchEffectAtDirection takes
     * it by reference. */
    return LaunchEffectAtDirection(EFFECT_LAUNCHER_COMMON, *position, direction, id, 0);
}

boost::weak_ptr<Effect::System::EffectElement> PlayCommonEffect(const Vector3 *position, int id) {
    Vector3 up(0.0f, 1.0f, 0.0f);
    return PlayCommonEffect(position, &up, id);
}

boost::weak_ptr<Effect::System::EffectElement> PlayCommonEffect(const Matrix34 *matrix, int id) {
    return LaunchEffectAtMatrix(EFFECT_LAUNCHER_COMMON, matrix, id, 0);
}

namespace GadgetCommand {

/* The names of the commands, by id (0x301 to 0x304); the table's name is inferred. */
static const struct {
    int id;
    const char *name;
} s_commandNames[] = {
    {0x301, "MoveStart"},
    {0x302, "MoveEnd"},
    {0x303, "AttackStart"},
    {0x304, "AttackEnd"},
};

/* Returns the name of the command's id, or "Unknown GadgetCommand ?" for any other id. */
const char *GadgetCommand::fn_801D9CA8() const {
    int type = m_type;
    for (int i = 0; i < 4; i++) {
        if (type == s_commandNames[i].id) {
            return s_commandNames[i].name;
        }
    }
    return "Unknown GadgetCommand ?";
}

GadgetCommand::~GadgetCommand() {}

} // namespace GadgetCommand
