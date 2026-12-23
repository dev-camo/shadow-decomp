/* TExpandBG and TExpandNotice: expanding compressed data on a background thread. The functions are
 * defined in reverse address order because the compiler emits them in reverse definition order. */
#include "Game/TExpandBG.h"
#include "Game/UnkManager_80014B90.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include <dolphin/os/OSThread.h>

TExpandNotice::~TExpandNotice() {}

/* Flag bits: 1 copies one literal byte. 01 reads a little-endian word: 0 ends the data, its top 13
 * bits are a negative offset into the output, and its low 3 bits a length (0: the length is the
 * next byte plus 1, otherwise the bits plus 2). 00 reads a two-bit length (plus 2) from the flags
 * and a one-byte negative offset.
 *
 * Not matching: the instructions are identical but the registers differ. The original keeps the
 * copy source in the register that held the offset and adds the offset first (`add r5,r5,r4`),
 * the operand order of an integer addition; adding an integer to a pointer put the pointer first
 * in every form tried (`out + offset`, `offset + out`, `&out[offset]`). Forming the address as an
 * integer with casts still leaves count, start, in, flags and bitsLeft in different registers, so
 * the pointer form is kept. */
int fn_80043FB8(const void *source, void *destination) {
    const u8 *in = static_cast<const u8 *>(source);
    u8 *out = static_cast<u8 *>(destination);
    u32 flags = *in++;
    int bitsLeft = 9;
    u8 *start = out;

    for (;;) {
        u32 bit;
        do {
            if (--bitsLeft == 0) {
                flags = *in++;
                bitsLeft = 8;
            }
            bit = flags & 1;
            flags >>= 1;
            if (bit == 1) {
                *out++ = *in++;
            }
        } while (bit == 1);

        if (--bitsLeft == 0) {
            flags = *in++;
            bitsLeft = 8;
        }
        bit = flags & 1;
        flags >>= 1;

        u8 *match;
        u32 count;
        if (bit == 1) {
            u32 low = *in++;
            u32 word = low | (*in++ << 8);
            if (word == 0) {
                return out - start;
            }
            int offset = (word >> 3) | 0xFFFFE000;
            count = low & 7;
            if (count == 0) {
                count = *in++ + 1;
            } else {
                count += 2;
            }
            match = out + offset;
        } else {
            count = 0;
            for (int i = 0; i < 2; i++) {
                if (--bitsLeft == 0) {
                    flags = *in++;
                    bitsLeft = 8;
                }
                bit = flags & 1;
                flags >>= 1;
                count = (count << 1) | bit;
            }
            count += 2;
            int offset = *in++ | 0xFFFFFF00;
            match = out + offset;
        }

        for (; count != 0; count--) {
            *out = *match;
            match++;
            out++;
        }
    }
}

/* The name the task gives itself (variable name inferred). */
static const char *s_noticeName = "TExpandNotice";

TExpandNotice::TExpandNotice(TExpandBG *thread, Task *parent, ExpandCallback callback, int size,
                             void *arg)
    : Task(parent) {
    m_name = s_noticeName;
    SetUpdateWhilePaused();
    m_callback = callback;
    m_arg = arg;
    m_size = size;
    m_thread = thread;
    m_flags |= 0x8000;
}

void TExpandNotice::Update(float dt) {
    if (m_flags & 0x8000) {
        if (m_thread != NULL) {
            m_thread = NULL;
        }
        m_callback(m_size, m_arg);
        Finish();
    }
}

TExpandBG::TExpandBG(const u8 *source, u8 *destination, ExpandCallback callback, void *arg)
    : Thread(0) {
    m_source = source;
    m_destination = destination;
    m_callback = callback;
    m_arg = arg;
    m_size = 0;
    fn_8025D1C4(UnkManagerSingleton_80014B90::Instance(), this, 1, "Expanding");
}

TExpandBG::~TExpandBG() {
    fn_8025D144(UnkManagerSingleton_80014B90::Instance(), this);
}

void TExpandBG::PostNotice() {
    new TExpandNotice(this, UnkTaskManager_8001C4F8::Instance()->GetLayer(0), m_callback, m_size,
                      m_arg);
}

bool TExpandBG::Step() {
    OSThreadQueue *queue = fn_8032BAE0();
    if (queue != NULL) {
        OSSleepThread(queue);
    }
    m_size = fn_80043FB8(m_source, m_destination);
    PostNotice();
    return false;
}
