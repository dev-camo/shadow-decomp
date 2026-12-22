/* Game/fn_801D9964.cpp (placeholder file name): the distance from a sound to the players and
 * the distance up to which a sound record is heard. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/CharInfo.h"
#include "Game/PlayerManage.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkSoundData_801D8890.h"
#include "Game/UnkSound_801D9888.h"
#include "Game/fn_8040_vector_types.h"
#include "Game/UnkManager_80074194.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

float UnkSoundEntry_801D852C::fn_801D9BCC() const {
    if (field_0xC == 0) {
        return 400.0f;
    }
    return 100.0f * field_0xC;
}

extern "C" float fn_801D9964(const Fn8040Vector3 *position) {
    if (lbl_8057D6A0.field_0xA8.field_0xA != 0) {
        float distance0 = 9999999.0f;
        float distance1 = distance0;

        {
            boost::weak_ptr<CharInfo> player =
                fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588);
            if (boost::shared_ptr<CharInfo> character = player.lock()) {
                distance0 = fn_8040CF50(character->m_position - *position);
            }
        }
        {
            boost::weak_ptr<CharInfo> player =
                fn_800A8B74(UnkManager_80074194::Instance(), lbl_805E4968);
            if (boost::shared_ptr<CharInfo> character = player.lock()) {
                distance1 = fn_8040CF50(character->m_position - *position);
            }
        }

        return distance0 < distance1 ? distance0 : distance1;
    }

    boost::weak_ptr<CharInfo> player = fn_800A8B74(UnkManager_80074194::Instance(), lbl_805EE588);
    if (boost::shared_ptr<CharInfo> character = player.lock()) {
        return fn_8040CF50(character->m_position - *position);
    }
    return 0.0f;
}
