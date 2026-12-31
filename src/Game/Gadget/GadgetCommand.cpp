/* GadgetCommand::GadgetCommand's out-of-line members (class name from RTTI) and three effect
 * helpers. The file name is inferred from the class and the file's place among the Gadget files.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Gadget/GadgetCommand.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectLauncher.h"
#include "Game/Math/Geometry.h"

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
