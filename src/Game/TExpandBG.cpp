/* TExpandBG and TExpandNotice: expanding compressed data on a background thread. The functions are
 * defined in reverse address order because the compiler emits them in reverse definition order. */
#include "Game/TExpandBG.h"
#include "Game/UnkManager_80014B90.h"
#include "Game/UnkTaskManager_8001C4F8.h"
#include <cstdint>
#include <dolphin/os/OSThread.h>

TExpandNotice::~TExpandNotice() {}

/* Expands data in the format that is known as PRS from other games of SEGA. Flag bits: 1 copies one
 * literal byte. 01 reads a little-endian word: 0 ends the data, its top 13 bits are a negative
 * offset into the output, and its low 3 bits a length (0: the length is the next byte plus 1,
 * otherwise the bits plus 2). 00 reads a two-bit length (plus 2) from the flags and a one-byte
 * negative offset.
 *
 * match first holds that word, then the negative offset and finally the address of the bytes to
 * copy. It is an integer because the original adds the offset first (`add r5,r5,r4`, USA (GUPE8P)
 * 0x80044070), which the compiler does for integers but not for a pointer. Neither buffer's size is
 * checked.
 *
 * Matching workaround: count holds the word's low byte before it holds the length, and the
 * variables are declared together in front of the code, because the original's registers need both.
 * Revisit if a form with one meaning for each variable gives them. */
int fn_80043FB8(const void *source, void *destination) {
    u32 count;
    std::uintptr_t match;
    u8 *start;
    const u8 *in;
    u32 flags;
    int bitsLeft;
    u32 bit;
    u8 *out;

    in = static_cast<const u8 *>(source);
    out = static_cast<u8 *>(destination);
    flags = *in++;
    bitsLeft = 9;
    start = out;

    for (;;) {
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

        if (bit == 1) {
            count = *in++;
            match = count | (*in++ << 8);
            if (match == 0) {
                return out - start;
            }
            match = (match >> 3) | ~0x1FFF;
            count &= 7;
            if (count == 0) {
                count = *in++ + 1;
            } else {
                count += 2;
            }
            match += reinterpret_cast<std::uintptr_t>(out);
        } else {
            count = 0;
            for (u32 i = 0; i < 2; i++) {
                if (--bitsLeft == 0) {
                    flags = *in++;
                    bitsLeft = 8;
                }
                bit = flags & 1;
                flags >>= 1;
                count = (count << 1) | bit;
            }
            count += 2;
            match = (*in++ | ~0xFF) + reinterpret_cast<std::uintptr_t>(out);
        }

        for (; count != 0; count--) {
            *out = *reinterpret_cast<const u8 *>(match);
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
