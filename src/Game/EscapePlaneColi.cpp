/* The E_P_COLI gadget: a CommandCollision whose callback sends a command to the character info
 * of the ESCAPE_PLANE gadget's controller, as the BK_TANK_COLI gadget does for the BK_TANK one
 * (BKTankColi.cpp). File name inferred from the gadget's name, matching EggBalloonColi.cpp and
 * BKTankColi.cpp. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, so TNumEdit.h is included before CharaColliBaseCharInfo.h.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharInfo.h"
#include "Game/CharInfoTable.h"
#include "Game/CommandCollision.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetCommand.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/CharCommonCommand.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"

/* Parameter "type" values (names from s_typeLabels). */
enum Type { TYPE_MOVE = 0, TYPE_STOP = 1, TYPE_ACCELERATE = 2, TYPE_SET_POS = 3, TYPE_COUNT = 4 };

/* The labels of the parameter "type", and those of the two parameters after it, which depend on
 * the type. */
static const char *s_typeLabels[TYPE_COUNT] = {"type : Move", "type : Stop", "type : Accelerate",
                                               "type : SetPos"};
static const char *s_timeLabels[3] = {"no timer", "sec", "route"};
static const char *s_valueLabels[3] = {"Not in Use", "speed", "rate(0.0 - 1.0)"};

/* The label callback of the descriptor's last three parameters (name inferred): the labels of the
 * two floats follow the value of the last "type" label request. The fifth is "route" for
 * TYPE_SET_POS and otherwise "sec" when its value is above 0 and "no timer" when it is not; the
 * sixth is "speed" for TYPE_ACCELERATE, "rate(0.0 - 1.0)" for TYPE_SET_POS and otherwise "Not in
 * Use". */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static s32 s_type = TYPE_MOVE;

    if (cursor->m_index == 3) {
        s_type = cursor->m_value;
        return s_typeLabels[cursor->m_value];
    } else if (cursor->m_index == 4) {
        if (s_type == TYPE_SET_POS) {
            return s_timeLabels[2];
        }
        if (cursor->m_floatValue > 0.0f) {
            return s_timeLabels[1];
        }
        return s_timeLabels[0];
    } else if (cursor->m_index == 5) {
        if (s_type == TYPE_ACCELERATE) {
            return s_valueLabels[1];
        }
        if (s_type == TYPE_SET_POS) {
            return s_valueLabels[2];
        }
        return s_valueLabels[0];
    }

    return 0;
}

/* Descriptor hooks (names inferred): Initialize and Finalize are empty; Create spawns a
 * CommandCollision under the Gadget root and installs OnCollision. */
namespace EscapePlaneColi {

void Initialize() {}

void Finalize() {}

} // namespace EscapePlaneColi

/* The callback of the gadget's CommandCollision (name inferred). When a player or the plane
 * (ID_ESCAPE_PLANE) touches the collision, it looks up the first character info in CharInfoTable
 * with ID_ESCAPE_PLANE_CONTROLLER (that of an EscapePlaneController::Controller). When there is
 * such an entry and its character info still exists, it sends that one a command chosen by the
 * parameter "type": TYPE_MOVE a GadgetCommand::MoveStartCommand and TYPE_STOP a
 * GadgetCommand::MoveEndCommand with the fifth parameter, TYPE_ACCELERATE an AccelerateCommand with
 * the vector (sixth parameter, 0, 0) and TYPE_SET_POS a SetPositionCommand with the vector (fifth
 * parameter, sixth parameter, 0); other types send nothing. Whether or not a command was sent, it
 * then sets CommandCollision::FLAG_TRIGGERED in the CommandCollision's flags, and the
 * CommandCollision does not call it while that bit is set. Without such a touch it does nothing. */
static void OnCollision(CommandCollision::Args &args) {
    ColliDetectArgs *detectArgs = args.m_detectArgs;
    CommandCollision::Params *params = args.m_params;
    BitSet32 *flags = args.m_flags;

    /* The second test is made only when the first fails, and one comparison then tests the result
     * of whichever call was last (0x8025E534-0x8025E554). */
    bool hit = IsTouchedByPlayer(*detectArgs);

    if (!hit) {
        hit = IsTouchedBy(*detectArgs, CharInfo::CATEGORY_GADGET, CharInfo::ID_ESCAPE_PLANE);
    }
    if (hit) {
        CharInfoNode *node =
            CharInfoTableSingleton::Instance()->Find(CharInfo::ID_ESCAPE_PLANE_CONTROLLER);

        if (node != 0) {
            if (boost::shared_ptr<CharInfo> charInfo = node->charInfo.lock()) {
                switch (params->m_type) {
                case TYPE_MOVE:
                    charInfo->ReceiveCommand(
                        new GadgetCommand::MoveStartCommand(params->field_0x10, 4));
                    break;

                case TYPE_STOP:
                    charInfo->ReceiveCommand(
                        new GadgetCommand::MoveEndCommand(params->field_0x10, 4));
                    break;

                case TYPE_ACCELERATE:
                    charInfo->ReceiveCommand(
                        new AccelerateCommand(Vector3(params->field_0x14, 0.0f, 0.0f), 4));
                    break;

                case TYPE_SET_POS: {
                    /* Stored member by member: the original stores x before it reads the sixth
                     * parameter (0x8025E68C-0x8025E6A4). */
                    Vector3 position;

                    position.x = params->field_0x10;
                    position.y = params->field_0x14;
                    position.z = 0.0f;

                    charInfo->ReceiveCommand(new SetPositionCommand(position, 4));
                    break;
                }
                }
            }
        }
        flags->Set(CommandCollision::FLAG_TRIGGERED);
    }
}

namespace EscapePlaneColi {

void Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    CommandCollision::CommandCollision *collision =
        new CommandCollision::CommandCollision(parent, owner, CULLING_GROUP_8);

    collision->m_callback = boost::bind(OnCollision, _1);
}

} // namespace EscapePlaneColi

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "X", 0, 0, 0, 100.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINGLE, "Y", 0, 0, 0, 100.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINGLE, "Z", 0, 0, 0, 100.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINT32, "type", TYPE_MOVE, TYPE_MOVE, TYPE_SET_POS, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "sec", 0, 0, 0, 1.0f, 0.0f, 10000.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "Not in Use", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_escapePlaneColiGadgetTypeInfo = {
    "E_P_COLI",
    EscapePlaneColi::Initialize,
    EscapePlaneColi::Finalize,
    EscapePlaneColi::Create,
    0,
    SetAdapter::FLAG_ALWAYS_IN_RANGE,
    0x13F2,
    1,
    0,
    10,
    s_paramInfo,
};
