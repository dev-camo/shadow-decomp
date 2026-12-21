#include "Game/fn_8040D8DC.h"
#include "Game/PeripheralManagerImp.h"

using Sonicteam::System::Peripheral::PadLimits;
using Sonicteam::System::Peripheral::PadSample;

/* Requires an installed manager. GetLimits must supply both pairs even though
 * its result is ignored. The GameCube implementation always writes all four. */
void UnkEntryArray_8040DC5C::fn_8040D9EC() {
    PadSample samples[4];
    if (m_manager->Read(samples, field_0xB0)) {
        for (unsigned int i = 0; i < field_0xB0; ++i) {
            Fn8040DB6CEntry &entry = m_entries[i];
            PadSample &sample = samples[i];
            int previous = entry.field_0x28;
            switch (sample.status) {
            case 0: {
                entry.field_0x28 = sample.status;
                unsigned int buttons = sample.buttons;
                unsigned int old = entry.state.flags;
                entry.state.flags = buttons;
                entry.state.field_0x4 = ~buttons;
                if (previous != 0) {
                    entry.state.field_0x8 = entry.state.field_0xC = 0;
                } else {
                    entry.state.field_0x8 = buttons & (old ^ buttons);
                    entry.state.field_0xC = old & (old ^ buttons);
                }
                entry.state.field_0x10.raw[0] = sample.stick[0];
                entry.state.field_0x10.raw[1] = sample.stick[1];
                entry.state.field_0x1C.raw[0] = sample.substick[0];
                entry.state.field_0x1C.raw[1] = sample.substick[1];
                PadLimits limits;
                m_manager->GetLimits(i, &limits);
                fn_8040DD60(&entry.state.field_0x10, limits.deadZone[0], limits.range[0]);
                fn_8040DD60(&entry.state.field_0x1C, limits.deadZone[1], limits.range[1]);
                break;
            }
            case 2:
                // Reuse the entire state, including the edge masks.
                entry.field_0x28 = 0;
                break;
            case 3:
                // Keep the levels and clear both edge masks.
                entry.field_0x28 = sample.status;
                entry.state.field_0x8 = entry.state.field_0xC = 0;
                break;
            default:
                /* Read through the array, not the reference: the original loads the status
                 * again here, while cases 0 and 3 store the value the switch compared. */
                entry.field_0x28 = samples[i].status;
                fn_8040DCE8(&entry.state);
                break;
            }
        }
    }
}
