#include "Game/fn_8040D8DC.h"
#include "Game/PeripheralManagerImp.h"

using Sonicteam::System::Peripheral::PadLimits;
using Sonicteam::System::Peripheral::PadSample;

/* Requires an installed manager. GetLimits must supply both pairs even though
 * its result is ignored. The GameCube implementation always writes all four. */
void UnkEntryArray_8040DC5C::Update() {
    PadSample samples[4];
    if (m_manager->Read(samples, m_count)) {
        for (unsigned int i = 0; i < m_count; ++i) {
            Fn8040DB6CEntry &entry = m_entries[i];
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
                // Reuse the entire state, including the edge masks.
                entry.status = 0;
                break;
            case 3:
                // Keep the levels and clear both edge masks.
                entry.status = sample.status;
                entry.state.pressed = entry.state.released = 0;
                break;
            default:
                /* Read through the array, not the reference: the original loads the status
                 * again here, while cases 0 and 3 store the value the switch compared. */
                entry.status = samples[i].status;
                entry.state.Reset();
                break;
            }
        }
    }
}
