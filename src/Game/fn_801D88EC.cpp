/* Game/fn_801D88EC.cpp (placeholder file name): the sound slots of the audio manager
 * (UnkSound_801D9888). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/CharInfo.h"
#include "Game/PlayerManage.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80009548.h"
#include "Game/UnkSoundData_801D8890.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/UnkSound_801D9888.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

UnkSound_801D9888::UnkSound_801D9888() {
    field_0x1 = -1;
    field_0x2 = -1;
    field_0x3 = 0;
    field_0x4 = 0;
    field_0x6 = 0;
    field_0x5 = 0;
    field_0x7 = 0;
    field_0x8 = 0;
    field_0x9 = 0;
    field_0x14 = 0;
    field_0xA = 0;
    field_0xC = 0;
    field_0xE = 0;
    field_0x10 = 0;
    field_0x12 = 0;
    field_0x18 = 0;
    m_position.x = m_position.y = m_position.z = 0.0f;
    field_0x28 = 0.0f;
    field_0x2C = 0.0f;
    m_entry = 0;
}

void UnkSound_801D9888::fn_801D9888(s8 voice) {
    if (voice >= 0) {
        field_0x0 = voice;
    }
    field_0x1 = -1;
    field_0x2 = -1;
    field_0x3 = 0;
    field_0x4 = 0;
    field_0x6 = 0;
    field_0x5 = 0;
    field_0x7 = 0;
    field_0x8 = 0;
    field_0x9 = 0;
    field_0x14 = 0;
    field_0xA = 0;
    field_0xC = 0;
    field_0xE = 0;
    field_0x10 = 0;
    field_0x12 = 0;
    field_0x18 = 0;
    m_position.x = m_position.y = m_position.z = 0.0f;
    field_0x28 = 0.0f;
    field_0x2C = 0.0f;
    m_entry = 0;
}

/* Matching workaround: auto_inline is switched on for this definition only. The original keeps
 * fn_801D984C's own copy but expands its body in fn_801D88EC, fn_801D898C and fn_801D8FAC. Without
 * the pragma the three call it (31, 384 and 38 words, the original has 40, 392 and 47); with
 * -inline auto for the whole file, fn_801D898C also expands its other callees (546 words).
 * Declaring fn_801D984C inline (the keyword, or a definition in the class) gives the same three
 * callers but no out-of-line copy at all, while the original keeps the copy at its address for the
 * audio manager's three calls. Revisit when the original inline settings of this file, or an inline
 * form of fn_801D984C that also keeps the copy, are found. */
#pragma auto_inline on
void UnkSound_801D9888::fn_801D984C(s8 *high, s8 *low) {
    if (field_0x0 > 0x26) {
        *high = field_0x0 - 0x23;
        *low = 0;
    } else {
        *high = field_0x0 >> 4;
        *low = field_0x0 & 0xF;
    }
}
#pragma auto_inline reset

void UnkSound_801D9888::fn_801D978C(u16 id, UnkSoundEntry_801D852C *entry, u8 arg3) {
    m_entry = entry;
    field_0x1 = m_entry->field_0x8;
    field_0x2 = m_entry->field_0x9;
    field_0x3 = arg3;
    field_0x4 = 0;
    field_0x5 = 0;
    field_0xA = 0;
    field_0x8 = 0;
    field_0x7 = 0;
    field_0x14 = 0;
    if (m_entry->field_0xD != 0) {
        field_0xC = field_0xE = m_entry->field_0xD;
    } else {
        field_0xC = field_0xE = 120;
    }
    field_0x10 = 0;
    field_0x12 = id;
    field_0x18 = 0;
    m_position.x = m_position.y = m_position.z = 0.0f;
    field_0x28 = m_entry->fn_801D9BCC();
    field_0x2C = 0.0f;
}

void UnkSound_801D9888::fn_801D9780() {
    field_0x14 = 0x5;
}

void UnkSound_801D9888::fn_801D9714(u16 flags, s16 time) {
    int count;
    if (time == 0) {
        if (m_entry->field_0xD == 0) {
            count = 120;
        } else {
            count = m_entry->field_0xD;
        }
    } else {
        count = time;
    }

    if (flags & 0x4) {
        field_0xC = count;
        field_0xE = count;
        field_0x14 |= 0x4000;
    } else {
        field_0xC = count;
        if (flags & 0x2) {
            field_0x14 |= 0x2;
        }
    }
}

void UnkSound_801D9888::fn_801D9688(u16 flags, const Fn8040Vector3 *position) {
    if ((flags & 0x1) && position != 0) {
        m_position = *position;
        field_0x14 |= 0x10;
        if (!(m_entry->field_0xE & 0x8)) {
            field_0x14 |= 0x40;
        }
        if (flags & 0x20) {
            field_0x14 |= 0x100;
        }
    }
}

bool UnkSound_801D9888::fn_801D9608() {
    if (m_entry == 0 || !(field_0x14 & 0x10)) {
        return false;
    }

    if (m_entry->field_0xE & 0x10) {
        float range = m_entry->fn_801D9BCC();
        if (fn_801D9964(&m_position) > range) {
            return true;
        }
    }
    return false;
}

void UnkSound_801D9888::fn_801D95A4(u16 flags, s16 time) {
    int count;
    if (time == 0) {
        if (m_entry->field_0xD == 0) {
            count = 120;
        } else {
            count = m_entry->field_0xD;
        }
    } else {
        count = time;
    }

    if (flags & 0x4) {
        field_0xE = count;
        field_0x14 |= 0x4000;
    }
    if (flags & 0x2) {
        field_0xC = count;
        field_0x14 |= 0x2;
    }
}

void UnkSound_801D9888::fn_801D956C(const Fn8040Vector3 *position) {
    if ((field_0x14 & 0x10) && position != 0) {
        m_position = *position;
    }
}

s8 UnkSound_801D9888::fn_801D93FC() {
    float range = field_0x28;
    float distance = fn_801D9964(&m_position);
    if (distance >= range) {
        return -127;
    }

    s16 volume;
    int mode = lbl_8057D6A0.field_0x78;
    s16 floor;
    if (mode == 2) {
        floor = 30;
    } else {
        floor = 0;
    }
    if (distance < 60.0f) {
        volume = 0;
    } else {
        float fraction = (distance - 60.0f) / (field_0x28 - 60.0f);
        float drop = fraction;
        if (fraction < 0.0f) {
            drop = 0.0f;
        }
        drop *= floor + 127;
        volume = floor - drop;
    }

    volume += field_0x7;
    if (volume < -127) {
        volume = -127;
    }

    if (mode == 2) {
        if (volume > field_0x8 + floor) {
            volume = field_0x8 + floor;
        }
        if (volume > 127) {
            volume = 127;
        }
    } else if (volume > field_0x8) {
        volume = field_0x8;
    }
    return volume;
}

s8 UnkSound_801D9888::fn_801D9214(s8 *rear) {
    if (lbl_8057D6A0.field_0x78 == 1) {
        return 0;
    }
    if (lbl_8057D6A0.field_0xA8.field_0xA != 0) {
        return 0;
    }

    Fn8040Vector3 camera;
    Fn8040Vector3 offset(0.0f, 0.0f, 0.0f);
    camera = *fn_80010244(UnkManager_80009548::Instance(), 0);
    float yaw = fn_80109B80(UnkManager_80009548::Instance(), 0).y;
    offset = m_position - camera;
    offset.y = 0.0f;
    float distance = fn_8040CF50(offset);

    if (lbl_8057D6A0.field_0x78 == 2) {
        if (rear != 0) {
            /* Original behaviour: the angle is computed and not used, and the rear value is 0. */
            float angle = fn_80016260(-offset.z, -offset.x);
            float rearValue = 0.0f;
            *rear = rearValue;
        }
        return 0;
    }

    float direction = fn_80016260(offset.z, offset.x);
    float angle = 16384.0f + (direction + yaw);
    float pan = 0.7f * std::sin(angle);
    if (distance < 50.0f) {
        pan = 100.0f * (pan * (distance / 50.0f));
    } else {
        pan = 100.0f * pan;
    }

    if (pan < -127.0f) {
        pan = -127.0f;
    } else if (pan > 127.0f) {
        pan = 127.0f;
    }

    /* Original behaviour: this test is never true, because sound mode 2 returned above. */
    if (lbl_8057D6A0.field_0x78 == 2 && rear != 0) {
        *rear = fn_8000A980(127.0f * std::cos(angle));
    }
    return pan;
}

s16 UnkSound_801D9888::fn_801D9068() {
    Fn8040Vector3 listener(0.0f, 0.0f, 0.0f);
    float pitch = field_0xA;
    boost::weak_ptr<CharInfo> player = fn_800A8B74(fn_80074194(), lbl_805EE588);
    if (!player.expired()) {
        boost::shared_ptr<CharInfo> character = player.lock();
        listener = character->m_position;
    }

    Fn8040Vector3 offset;
    offset = listener - m_position;
    float distance = fn_8040CF50(offset);
    if (0.0f == field_0x2C && 0.0f != distance) {
        field_0x2C = distance;
        return 0;
    }
    if (field_0x2C > 800.0f) {
        field_0x2C = distance;
        return pitch;
    }

    pitch = 20.0f * (field_0x2C - distance);
    if (pitch > 6144.0f) {
        pitch = 6144.0f;
    } else if (pitch < -6144.0f) {
        pitch = -6144.0f;
    }
    field_0x2C = distance;
    return pitch;
}

void UnkSound_801D9888::fn_801D8FAC() {
    s8 rear;
    s8 high;
    s8 low;
    fn_801D984C(&high, &low);

    if (lbl_8057D6A0.field_0x78 == 2) {
        rear = field_0x5;
        if (rear != 0) {
            fn_801D5DF0(UnkSoundManagerSingleton_80053164::Instance(), rear, high, low);
        } else {
            fn_801D5E28(UnkSoundManagerSingleton_80053164::Instance(), field_0x4, high, low);
        }
    } else {
        fn_801D5E28(UnkSoundManagerSingleton_80053164::Instance(), field_0x4, high, low);
    }
}

void UnkSound_801D9888::fn_801D898C() {
    s8 high;
    s8 low;
    s8 adjusted;
    fn_801D984C(&high, &low);

    if (field_0x14 & 0x1) {
        field_0x2C = 0.0f;
        if (field_0x0 < 0x26) {
            fn_801D5D10(UnkSoundManagerSingleton_80053164::Instance(), high, low, field_0x1,
                        field_0x2);
        }

        if (field_0x14 & 0x10) {
            field_0x6 = fn_801D93FC();
            if (field_0x14 & 0x400) {
                field_0x14 &= ~0x10;
                field_0x14 &= ~0x400;
            }
        } else if (field_0x14 & 0x20) {
            field_0x6 = field_0x7;
            field_0x14 &= ~0x20;
        } else {
            field_0x6 = field_0x7;
        }

        s8 volume = field_0x6;
        if (m_entry->field_0xA == 0) {
            adjusted = volume;
        } else {
            float value = 127.0f * (0.01f * m_entry->field_0xA) + volume;
            if (value < -127.0f) {
                value = -127.0f;
            } else if (value >= 127.0f) {
                value = 127.0f;
            }
            adjusted = value;
        }
        fn_801D5DB8(UnkSoundManagerSingleton_80053164::Instance(), adjusted, high, low);

        if (field_0x14 & 0x40) {
            field_0x4 = fn_801D9214(&field_0x5);
            fn_801D8FAC();
        }
        if (field_0x14 & 0x80) {
            field_0x14 &= ~0x80;
            fn_801D8FAC();
        }
        if (field_0x14 & 0x100) {
            field_0xA = fn_801D9068();
        }
        if (field_0x14 & 0x200) {
            field_0x14 &= ~0x200;
        }
        fn_801D5D80(UnkSoundManagerSingleton_80053164::Instance(), field_0xA, high, low);
        fn_801D5E98(UnkSoundManagerSingleton_80053164::Instance(), field_0x1, field_0x2, field_0x3,
                    high, low, field_0x28);

        field_0x14 &= ~0x1;
        field_0x9 |= s_lbl_805F5E08;
        field_0x10++;
        return;
    }

    if (field_0xC != 0) {
        if (field_0x14 & 0x10) {
            s8 volume = fn_801D93FC();
            if (field_0x6 != volume) {
                if (m_entry->field_0xA == 0) {
                    adjusted = volume;
                } else {
                    float value = 127.0f * (0.01f * m_entry->field_0xA) + volume;
                    if (value < -127.0f) {
                        value = -127.0f;
                    } else if (value >= 127.0f) {
                        value = 127.0f;
                    }
                    adjusted = value;
                }
                fn_801D5DB8(UnkSoundManagerSingleton_80053164::Instance(), adjusted, high, low);
                field_0x6 = volume;
            }

            if ((m_entry->field_0xE & 0x10) && field_0x6 < -110) {
                field_0xC = 1;
            }
        }

        if (field_0x14 & 0x20) {
            s8 volume = field_0x7;
            if (field_0x6 != volume) {
                if (m_entry->field_0xA == 0) {
                    adjusted = volume;
                } else {
                    float value = 127.0f * (0.01f * m_entry->field_0xA) + volume;
                    if (value < -127.0f) {
                        value = -127.0f;
                    } else if (value >= 127.0f) {
                        value = 127.0f;
                    }
                    adjusted = value;
                }
                fn_801D5DB8(UnkSoundManagerSingleton_80053164::Instance(), adjusted, high, low);
                field_0x6 = volume;
            }
            field_0x14 &= ~0x20;
        }

        if (field_0x14 & 0x40) {
            s8 rear = 0;
            s8 pan = fn_801D9214(&rear);
            if (field_0x4 != pan || field_0x5 != rear) {
                fn_801D8FAC();
                field_0x4 = pan;
                field_0x5 = rear;
            }
        }

        if (field_0x14 & 0x80) {
            fn_801D5E28(UnkSoundManagerSingleton_80053164::Instance(), field_0x4, high, low);
            field_0x14 &= ~0x80;
        }

        if (field_0x14 & 0x100) {
            s16 pitch = fn_801D9068();
            s16 previous = field_0xA;
            if (previous != pitch) {
                /* Original behaviour: the previous pitch is passed on, not the new one. */
                fn_801D5D80(UnkSoundManagerSingleton_80053164::Instance(), previous, high, low);
                field_0xA = pitch;
            }
        }

        if (field_0x14 & 0x200) {
            fn_801D5D80(UnkSoundManagerSingleton_80053164::Instance(), field_0xA, high, low);
            field_0x14 &= ~0x200;
        }

        field_0xC--;
        field_0x10++;
    }

    if (field_0xC == 0) {
        if (field_0x14 & 0x4000) {
            field_0x14 |= 0x1;
            field_0xC = field_0xE;
            field_0x9 = 0x1F;
            field_0x14 &= ~0x4000;
            field_0x14 |= 0x4;
        } else if (field_0x14 & 0x4) {
            if (field_0x4 != 0 || field_0x5 != 0) {
                fn_801D5D48(UnkSoundManagerSingleton_80053164::Instance(), high, low);
                field_0x4 = 0;
                field_0x5 = 0;
            }
            if (field_0xA != 0) {
                fn_801D5D80(UnkSoundManagerSingleton_80053164::Instance(), 0, high, low);
                field_0xA = 0;
            }
            fn_801D5E60(UnkSoundManagerSingleton_80053164::Instance(), high, low);
            field_0x18 = 0;
            field_0x12 = 0;
            field_0xC = 0;
            field_0x14 = 0;
            field_0x10 = 0;
            m_entry = 0;
        }
    }
}

void UnkSound_801D9888::fn_801D88EC() {
    s8 high;
    s8 low;
    fn_801D984C(&high, &low);

    fn_801D5D48(UnkSoundManagerSingleton_80053164::Instance(), high, low);
    field_0x4 = 0;
    field_0x5 = 0;
    fn_801D5E60(UnkSoundManagerSingleton_80053164::Instance(), high, low);
    field_0x18 = 0;
    field_0x12 = 0;
    field_0xC = 0;
    field_0x14 = 0;
    field_0x10 = 0;
    m_entry = 0;
}

const u32 UnkSound_801D9888::s_lbl_805F5E08 = 0x80;
