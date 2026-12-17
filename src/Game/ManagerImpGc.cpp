/* GameCube pad implementation (file and member names inferred). */
#include "Game/PeripheralManagerImp.h"
#include <dolphin/pad.h>

using Sonicteam::System::Peripheral::PadLimits;
using Sonicteam::System::Peripheral::PadSample;

namespace PJSPeripheral {

struct ButtonMapping {
    unsigned short input;
    unsigned short output;
};

CHECK_SIZEOF(ButtonMapping, 0x4);

static const ButtonMapping s_buttons[] = {
    {PAD_BUTTON_A, 0x1},      {PAD_BUTTON_B, 0x2},       {PAD_BUTTON_X, 0x8},
    {PAD_BUTTON_Y, 0x10},     {PAD_BUTTON_UP, 0x40},     {PAD_BUTTON_DOWN, 0x80},
    {PAD_BUTTON_LEFT, 0x100}, {PAD_BUTTON_RIGHT, 0x200}, {PAD_BUTTON_START, 0x400},
    {PAD_TRIGGER_Z, 0x20},    {PAD_TRIGGER_L, 0x1000},   {PAD_TRIGGER_R, 0x2000},
};

static const unsigned int s_channels[] = {
    PAD_CHAN0_BIT,
    PAD_CHAN1_BIT,
    PAD_CHAN2_BIT,
    PAD_CHAN3_BIT,
};

/* Inferred name. Move negative readings one step toward zero, then reverse the Y axes. */
static void ReadSticks(PadSample *sample, const PADStatus *pad) {
    s8 value = pad->stickX;
    sample->stick[0] = static_cast<short>(value < 0 ? value + 1 : value);
    value = pad->stickY;
    sample->stick[1] = -static_cast<short>(value < 0 ? value + 1 : value);
    value = pad->substickX;
    sample->substick[0] = static_cast<short>(value < 0 ? value + 1 : value);
    value = pad->substickY;
    sample->substick[1] = -static_cast<short>(value < 0 ? value + 1 : value);
}

ManagerImpGc::ManagerImpGc() {
    for (int i = 0; i < PAD_MAX_CONTROLLERS; ++i) {
        field_0x4[i] = 0;
        m_lastError[i] = PAD_ERR_NOT_READY;
    }
}

void ManagerImpGc::Recalibrate() {
    PADRecalibrate(0xFFFFFFFF);
}

unsigned int ManagerImpGc::GetCount() {
    return PAD_MAX_CONTROLLERS;
}

/* The caller supplies at most four samples. Only status 0 updates the buttons and
 * sticks. Rotate the port eligible for a reset on each read, across all instances. */
bool ManagerImpGc::Read(PadSample *samples, unsigned int count) {
    static unsigned int resetPort = 0;
    PADStatus pads[PAD_MAX_CONTROLLERS];
    PADRead(pads);
    for (unsigned int i = 0; i < count; ++i) {
        PADStatus &pad = pads[i];
        PadSample &sample = samples[i];
        switch (pad.err) {
        case PAD_ERR_NONE: {
            sample.status = 0;
            unsigned int buttons = 0;
            for (unsigned int j = 0; j < sizeof(s_buttons) / sizeof(s_buttons[0]); ++j) {
                if (pad.button & s_buttons[j].input) {
                    buttons |= s_buttons[j].output;
                }
            }
            sample.buttons = buttons;
            ReadSticks(&sample, &pad);
            m_lastError[i] = pad.err;
            break;
        }
        case PAD_ERR_NO_CONTROLLER:
            // Leave the previous error intact so a missing pad can be retried.
            sample.status = 1;
            if (i == resetPort && m_lastError[i] != PAD_ERR_NO_CONTROLLER) {
                PADReset(s_channels[i]);
            }
            break;
        case PAD_ERR_NOT_READY:
            sample.status = 0;
            sample.buttons = 0;
            sample.stick[0] = 0;
            sample.stick[1] = 0;
            sample.substick[0] = 0;
            sample.substick[1] = 0;
            m_lastError[i] = pad.err;
            break;
        case PAD_ERR_TRANSFER:
        default:
            sample.status = 3;
            m_lastError[i] = pad.err;
            break;
        }
    }
    ++resetPort;
    resetPort = resetPort < count ? resetPort : 0;
    return true;
}

bool ManagerImpGc::GetLimits(unsigned int index, PadLimits *limits) {
    limits->deadZone[0] = 15;
    limits->deadZone[1] = 25;
    limits->range[0] = 57 - limits->deadZone[0];
    limits->range[1] = 64 - limits->deadZone[1];
    return true;
}

ManagerImpGc::~ManagerImpGc() {}

} // namespace PJSPeripheral
