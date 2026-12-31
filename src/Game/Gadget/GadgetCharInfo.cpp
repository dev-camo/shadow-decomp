/* GadgetCharInfo (class name from RTTI) and gadget character info helpers. File name inferred from
 * GadgetCharInfo. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Gadget/GadgetCharInfo.h"
#include "Game/Common/CharCommand.h"
#include "Game/Common/CharCommandUnit.h"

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

void GadgetCharInfo::GetMatrix(Matrix34 *matrix) const {
    if (matrix) {
        matrix->SetIdentity();
        matrix->Translate(m_position);
        switch (m_rotateOrder) {
        case ROTATE_ORDER_ZXY:
            matrix->RotateY(m_rotation.y);
            matrix->RotateX(m_rotation.x);
            matrix->RotateZ(m_rotation.z);
            break;
        case ROTATE_ORDER_XYZ:
            matrix->RotateZ(m_rotation.z);
            matrix->RotateY(m_rotation.y);
            matrix->RotateX(m_rotation.x);
            break;
        case ROTATE_ORDER_YXZ:
            matrix->RotateZ(m_rotation.z);
            matrix->RotateX(m_rotation.x);
            matrix->RotateY(m_rotation.y);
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
