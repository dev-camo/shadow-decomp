/* GadgetCharInfo (class name from RTTI) and gadget character info helpers. File name inferred from
 * GadgetCharInfo. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/GadgetCharInfo.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"

GadgetCharInfo::GadgetCharInfo(Id id) : CharInfo(id), m_commandUnit() {
    m_rotateOrder = ROTATE_ORDER_ZXY;
    m_category = CATEGORY_GADGET;
}

GadgetCharInfo::~GadgetCharInfo() {}

void GadgetCharInfo::ReceiveCommand(CharCommand *command) {
    if (m_commandUnit) {
        SendCommand(m_commandUnit, command);
    } else {
        delete command;
    }
}

void GadgetCharInfo::PrepareReceiveCommand() {
    if (!m_commandUnit) {
        m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit());
    }
}

/* Builds matrix from info's position and its rotation, in its rotate order. info must not be null
 * when matrix is not. */
void fn_8015CEA0(const CharInfo *info, Matrix34 *matrix) {
    if (matrix != 0) {
        matrix->SetIdentity();
        matrix->Translate(info->m_position);
        switch (info->m_rotateOrder) {
        case ROTATE_ORDER_ZXY:
            matrix->RotateY(info->m_rotation.y);
            matrix->RotateX(info->m_rotation.x);
            matrix->RotateZ(info->m_rotation.z);
            break;
        case ROTATE_ORDER_XYZ:
            matrix->RotateZ(info->m_rotation.z);
            matrix->RotateY(info->m_rotation.y);
            matrix->RotateX(info->m_rotation.x);
            break;
        case ROTATE_ORDER_YXZ:
            matrix->RotateZ(info->m_rotation.z);
            matrix->RotateX(info->m_rotation.x);
            matrix->RotateY(info->m_rotation.y);
            break;
        }
    }
}

boost::shared_ptr<GadgetCharInfo> CreateGadgetCharInfo(CharInfo::Id id) {
    boost::shared_ptr<GadgetCharInfo> info =
        boost::shared_ptr<GadgetCharInfo>(new GadgetCharInfo(id));
    return info;
}

boost::shared_ptr<GadgetCharInfo> CreateGadgetCharInfo(CharInfo::Id id,
                                                       CharInfo::Category category) {
    boost::shared_ptr<GadgetCharInfo> info =
        boost::shared_ptr<GadgetCharInfo>(new GadgetCharInfo(id));
    info->SetCategory(category);
    return info;
}

boost::shared_ptr<GadgetCharInfo> CreateGadgetCharInfo(CharInfo::Id id, CharInfo::Category category,
                                                       const char *name) {
    boost::shared_ptr<GadgetCharInfo> info =
        boost::shared_ptr<GadgetCharInfo>(new GadgetCharInfo(id));
    info->SetCategory(category);
    info->SetName(name);
    return info;
}
