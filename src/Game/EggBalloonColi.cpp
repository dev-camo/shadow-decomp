/* The E_B_COLI gadget: a CommandCollision whose callback sends a command to the character info of
 * the EGG_BALLOON gadget's controller, as BKTankColi.cpp does for the BK_TANK gadget's. The file
 * also holds the only copies of GadgetCommand::AttackStartCommand's and AttackEndCommand's inline
 * functions and vtables (see GadgetCommand.h) and defines the Jungle stage's callbacks. File name
 * inferred from the gadget's name. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
/* The RTTI data of TNumEdit.h comes before that of CharaColliBaseCharInfo.h at the start of the
 * unit's .data, .sdata and .rodata, as in BKTankColi.cpp, so TNumEdit.h is included first.
 * Matching workaround: the headers' stand-in inline functions (see TNumEdit.h) emit that RTTI
 * data; revisit when the original inline functions or their real callers are recovered. */
#include "Game/GadgetParamCursor.h"
#include "Game/TNumEdit.h"
#include "Game/CharaColliBaseCharInfo.h"
#include "Game/CharInfo.h"
#include "Game/CharInfoTable.h"
#include "Game/CommandCollision.h"
#include "Game/EggBalloon.h"
#include "Game/GadgetCallback.h"
#include "Game/GadgetCommand.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/CharCommonCommand.h"
#include "Game/StageInfoTable.h"
#include "Game/Geometry.h"
#include "Game/TaskManager.h"
#include "boost/bind.hpp"
#include "boost/shared_ptr.hpp"

/* Parameter "type" values (names from s_typeLabels). */
enum Type {
    TYPE_MOVE = 0,
    TYPE_STOP = 1,
    TYPE_RIGHT_GUN_ATTACK = 2,
    TYPE_BOMB_ATTACK = 3,
    TYPE_FAN_ATTACK = 4,
    TYPE_STOP_ATTACK = 5,
    TYPE_ACCELERATE = 6,
    TYPE_SET_POS = 7,
    TYPE_LEFT_GUN_ATTACK = 8,
    TYPE_COUNT = 9
};

/* The labels of the parameter "type", and those of the two parameters after it, which depend on
 * the type. */
static const char *s_typeLabels[TYPE_COUNT] = {
    "type : Move",       "type : Stop",      "type : RightGun Attack",
    "type : BombAttack", "type : FanAttack", "type : StopAttack",
    "type : Accelerate", "type : SetPos",    "type : LeftGun Attack",
};
static const char *s_timeLabels[3] = {"no timer", "sec", "route"};
static const char *s_valueLabels[3] = {"attack timer", "speed", "rate(0.0 - 1.0)"};

/* The label callback of the descriptor's last three parameters (name inferred): the labels of the
 * two floats follow the value of the last "type" label request. The fifth is "route" for
 * TYPE_SET_POS and otherwise "sec" when its value is above 0 and "no timer" when it is not; the
 * sixth is "speed" for TYPE_ACCELERATE, "rate(0.0 - 1.0)" for TYPE_SET_POS and otherwise "attack
 * timer". */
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
namespace EggBalloonColi {

void Initialize() {}

void Finalize() {}

} // namespace EggBalloonColi

/* The callback of the gadget's CommandCollision (name inferred), as in BKTankColi.cpp. It acts when
 * a player or the balloon (ID_EGG_BALLOON) touches the collision, and every such touch sets
 * CommandCollision::FLAG_TRIGGERED in the CommandCollision's flags. When CharInfoTable also has a
 * character info with ID_EGG_BALLOON_CONTROLLER (that of an EggBalloonController::Controller) and
 * its weak pointer is still live, that character info is sent a command chosen by the parameter
 * "type" (TYPE_MOVE through TYPE_LEFT_GUN_ATTACK; other types send nothing). */
static void OnCollision(CommandCollision::Args &args) {
    ColliDetectArgs *detectArgs = args.m_detectArgs;
    CommandCollision::Params *params = args.m_params;
    BitSet32 *flags = args.m_flags;

    bool hit = IsTouchedByPlayer(*detectArgs);

    if (!hit) {
        hit = IsTouchedBy(*detectArgs, CharInfo::CATEGORY_GADGET, CharInfo::ID_EGG_BALLOON);
    }
    if (hit) {
        CharInfoNode *node =
            CharInfoTableSingleton::Instance()->Find(CharInfo::ID_EGG_BALLOON_CONTROLLER);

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

                case TYPE_RIGHT_GUN_ATTACK:
                    charInfo->ReceiveCommand(new GadgetCommand::AttackStartCommand(
                        GadgetCommand::AttackStartCommand::KIND_RIGHT_GUN, params->field_0x10,
                        params->field_0x14, 4));
                    break;

                case TYPE_LEFT_GUN_ATTACK:
                    charInfo->ReceiveCommand(new GadgetCommand::AttackStartCommand(
                        GadgetCommand::AttackStartCommand::KIND_LEFT_GUN, params->field_0x10,
                        params->field_0x14, 4));
                    break;

                case TYPE_BOMB_ATTACK:
                    charInfo->ReceiveCommand(new GadgetCommand::AttackStartCommand(
                        GadgetCommand::AttackStartCommand::KIND_BOMB, params->field_0x10,
                        params->field_0x14, 4));
                    break;

                case TYPE_FAN_ATTACK:
                    charInfo->ReceiveCommand(new GadgetCommand::AttackStartCommand(
                        GadgetCommand::AttackStartCommand::KIND_FAN, params->field_0x10,
                        params->field_0x14, 4));
                    break;

                case TYPE_STOP_ATTACK:
                    charInfo->ReceiveCommand(new GadgetCommand::AttackEndCommand(0.0f, 4));
                    break;

                case TYPE_ACCELERATE:
                    charInfo->ReceiveCommand(
                        new AccelerateCommand(Vector3(params->field_0x14, 0.0f, 0.0f), 4));
                    break;

                case TYPE_SET_POS: {
                    /* Stored member by member before the allocation, as in BKTankColi.cpp. */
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

namespace EggBalloonColi {

void Create(SetAdapter *owner) {
    Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget);
    CommandCollision::CommandCollision *collision =
        new CommandCollision::CommandCollision(parent, owner, CULLING_GROUP_GADGET);

    collision->m_callback = boost::bind(OnCollision, _1);
}

} // namespace EggBalloonColi

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINGLE, "X", 0, 0, 0, 100.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINGLE, "Y", 0, 0, 0, 100.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINGLE, "Z", 0, 0, 0, 100.0f, 1.0f, 10000.0f, GetParamName, 0},
    {PARAM_SINT32, "type", TYPE_MOVE, TYPE_MOVE, TYPE_LEFT_GUN_ATTACK, 0.0f, 0.0f, 0.0f,
     GetParamLabel, 0},
    {PARAM_SINGLE, "sec", 0, 0, 0, 1.0f, 0.0f, 10000.0f, GetParamLabel, 0},
    {PARAM_SINGLE, "N/A", 0, 0, 0, 0.0f, -65536.0f, 65536.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_eggBalloonColiGadgetTypeInfo = {
    "E_B_COLI",
    EggBalloonColi::Initialize,
    EggBalloonColi::Finalize,
    EggBalloonColi::Create,
    0,
    SetAdapter::FLAG_ALWAYS_IN_RANGE,
    0x1451,
    1,
    0,
    10,
    s_paramInfo,
};

/* The four callbacks of the "Jungle" stage's record (names and return type inferred, matching
 * BASwitch::OnStage*). */
namespace EggBalloon {

bool OnStageInitialize() {
    CreateController();
    return true;
}

bool OnStageResume() {
    ResumeController();
    return true;
}

bool OnStageStartOver() {
    RestartController();
    return true;
}

bool OnStageFinish() {
    DestroyController();
    return true;
}

} // namespace EggBalloon
