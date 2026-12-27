/* PadState, PadEntry and PadManager (file name inferred from the classes). They stood in one source
 * file: the E3 2005 prototype (G9SJ8P) expands NormalizeStick and PadState::Reset in
 * PadManager::Update (0x8034BD78) and PadState() in PadEntry() (0x8034C464), and the North American
 * Xbox release does the same (0x310D70 and 0x310C90) without expanding any function of another
 * file. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/PadManager.h"
#include "Game/PeripheralManagerImp.h"
#include <algorithm>
#include <cmath>

namespace Sonicteam {
namespace System {
namespace Peripheral {

/* Inferred name. Remove the dead zone on each axis before limiting the radius. */
static void ClampStick(short *x, short *y, short range, short deadZone) {
    int dx = *x;
    int dy = *y;
    if (-deadZone < dx && dx < deadZone) {
        dx = 0;
    } else if (dx > 0) {
        dx -= deadZone;
    } else {
        dx += deadZone;
    }
    if (-deadZone < dy && dy < deadZone) {
        dy = 0;
    } else if (dy > 0) {
        dy -= deadZone;
    } else {
        dy += deadZone;
    }

    int squared = dx * dx + dy * dy;
    if (range * range < squared) {
        /* Truncate the length before dividing, even just outside the circle. */
        int length = std::sqrt(static_cast<float>(squared));
        dx = dx * range / length;
        dy = dy * range / length;
    }
    *x = dx;
    *y = dy;
}

/* The pad poll supplies signed byte readings widened to short and a positive range. Adjust copies
 * so the raw readings remain available to the input merger. */
void NormalizeStick(PadStick *stick, short deadZone, short range) {
    short x = stick->raw[0];
    short y = stick->raw[1];
    ClampStick(&x, &y, range, deadZone);
    stick->x = static_cast<float>(x) / range;
    stick->y = static_cast<float>(y) / range;
}

PadState::PadState() : held(0), notHeld(0), pressed(0), released(0) {}

void PadState::Reset() {
    held = notHeld = pressed = released = 0;
    stick.Reset();
    substick.Reset();
}

/* Inferred name. The original reads a writable word, separate from the count returned by the
 * installed manager. */
static unsigned int s_padCount = 4;

PadEntry::PadEntry() : status(1) {}

PadManager::PadManager() : m_count(0) {}

PadEntry::~PadEntry() {}

PadManager::~PadManager() {}

unsigned int PadManager::GetCount() const {
    return m_count;
}

PadEntry *PadManager::GetEntry(unsigned int index) {
    return &m_entries[index];
}

/* Requires an installed manager. GetLimits must supply both pairs even though its result is
 * ignored. The GameCube implementation always writes all four. */
void PadManager::Update() {
    PadSample samples[4];
    if (m_manager->Read(samples, m_count)) {
        for (unsigned int i = 0; i < m_count; ++i) {
            PadEntry &entry = m_entries[i];
            PadSample &sample = samples[i];
            int previous = entry.status;
            switch (sample.status) {
            case 0: {
                entry.status = sample.status;
                unsigned int buttons = sample.buttons;
                unsigned int old = entry.state.held;
                entry.state.held = buttons;
                entry.state.notHeld = ~buttons;
                if (previous != 0) {
                    entry.state.pressed = entry.state.released = 0;
                } else {
                    entry.state.pressed = buttons & (old ^ buttons);
                    entry.state.released = old & (old ^ buttons);
                }
                entry.state.stick.raw[0] = sample.stick[0];
                entry.state.stick.raw[1] = sample.stick[1];
                entry.state.substick.raw[0] = sample.substick[0];
                entry.state.substick.raw[1] = sample.substick[1];
                PadLimits limits;
                m_manager->GetLimits(i, &limits);
                NormalizeStick(&entry.state.stick, limits.deadZone[0], limits.range[0]);
                NormalizeStick(&entry.state.substick, limits.deadZone[1], limits.range[1]);
                break;
            }
            case 2:
                /* Reuse the entire state, including the edge masks. */
                entry.status = 0;
                break;
            case 3:
                /* Keep the levels and clear both edge masks. */
                entry.status = sample.status;
                entry.state.pressed = entry.state.released = 0;
                break;
            default:
                /* Read through the array, not the reference: the original loads the status again
                 * here, while cases 0 and 3 store the value the switch compared. */
                entry.status = samples[i].status;
                entry.state.Reset();
                break;
            }
        }
    }
}

/* Installation takes ownership even when replacing an existing manager. */
void PadManager::SetManager(std::auto_ptr<IManagerImp> manager) {
    m_manager = manager;
    if (m_manager.get()) {
        m_count = std::min(m_manager->GetCount(), s_padCount);
    } else {
        m_count = 0;
    }
}

} // namespace Peripheral
} // namespace System
} // namespace Sonicteam
