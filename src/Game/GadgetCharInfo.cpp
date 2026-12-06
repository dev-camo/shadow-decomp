/* GadgetCharInfo (class name from RTTI) and gadget character info helpers. File name inferred from
 * GadgetCharInfo. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/GadgetCharInfo.h"
#include "Game/CharCommand.h"
#include "Game/CharCommandUnit.h"

GadgetCharInfo::GadgetCharInfo(int arg0) : CharInfo(arg0), m_commandUnit() {
    field_0x30 = 2;
    field_0x5C = 4;
}

GadgetCharInfo::~GadgetCharInfo() {}

void GadgetCharInfo::fn_801DC980(CharCommand *command) {
    if (m_commandUnit) {
        fn_801D9C0C(m_commandUnit, command);
    } else {
        delete command;
    }
}

/* Allocates info->m_commandUnit when empty (requires non-null info). */
void fn_8015CF7C(GadgetCharInfo *info) {
    if (!info->m_commandUnit) {
        info->m_commandUnit = boost::shared_ptr<CharCommandUnit>(new CharCommandUnit());
    }
}

/* Builds matrix from info's position and rotation order (requires non-null info when matrix is
 * non-null). */
void fn_8015CEA0(const CharInfo *info, Fn8040Matrix34 *matrix) {
    if (matrix != 0) {
        fn_8040B6F8(matrix);
        fn_8040B59C(matrix, info->m_position);
        switch (info->field_0x30) {
        case 2:
            fn_8040B848(matrix, info->m_rotation.y);
            fn_8040B884(matrix, info->m_rotation.x);
            fn_8040B80C(matrix, info->m_rotation.z);
            break;
        case 0:
            fn_8040B80C(matrix, info->m_rotation.z);
            fn_8040B848(matrix, info->m_rotation.y);
            fn_8040B884(matrix, info->m_rotation.x);
            break;
        case 1:
            fn_8040B80C(matrix, info->m_rotation.z);
            fn_8040B884(matrix, info->m_rotation.x);
            fn_8040B848(matrix, info->m_rotation.y);
            break;
        }
    }
}

boost::shared_ptr<GadgetCharInfo> fn_8015CE20(int arg0) {
    boost::shared_ptr<GadgetCharInfo> info =
        boost::shared_ptr<GadgetCharInfo>(new GadgetCharInfo(arg0));
    return info;
}

boost::shared_ptr<GadgetCharInfo> fn_8015CD90(int arg0, int arg1) {
    boost::shared_ptr<GadgetCharInfo> info =
        boost::shared_ptr<GadgetCharInfo>(new GadgetCharInfo(arg0));
    info->SetField0x5C(arg1);
    return info;
}

boost::shared_ptr<GadgetCharInfo> fn_8015CB88(int arg0, int arg1, const char *name) {
    boost::shared_ptr<GadgetCharInfo> info =
        boost::shared_ptr<GadgetCharInfo>(new GadgetCharInfo(arg0));
    info->SetField0x5C(arg1);
    info->fn_801DC984(name);
    return info;
}
