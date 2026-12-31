/* GameCube pad implementation (file and member names inferred). */
#include "Game/Peripheral/PeripheralManagerImp.h"
#include "Game/Peripheral/PadState.h"
#include <dolphin/pad.h>

using Sonicteam::System::Peripheral::PadLimits;
using Sonicteam::System::Peripheral::PadSample;
using Sonicteam::System::Peripheral::PadState;
using Sonicteam::System::Peripheral::SAMPLE_STATUS_DISCONNECTED;
using Sonicteam::System::Peripheral::SAMPLE_STATUS_ERROR;
using Sonicteam::System::Peripheral::SAMPLE_STATUS_OK;

namespace PJSPeripheral {

struct ButtonMapping {
    unsigned short input;
    unsigned short output;
};

CHECK_SIZEOF(ButtonMapping, 0x4);

static const ButtonMapping s_buttons[] = {
    {PAD_BUTTON_A, PadState::BUTTON_A},         {PAD_BUTTON_B, PadState::BUTTON_B},
    {PAD_BUTTON_X, PadState::BUTTON_X},         {PAD_BUTTON_Y, PadState::BUTTON_Y},
    {PAD_BUTTON_UP, PadState::BUTTON_UP},       {PAD_BUTTON_DOWN, PadState::BUTTON_DOWN},
    {PAD_BUTTON_LEFT, PadState::BUTTON_LEFT},   {PAD_BUTTON_RIGHT, PadState::BUTTON_RIGHT},
    {PAD_BUTTON_START, PadState::BUTTON_START}, {PAD_TRIGGER_Z, PadState::BUTTON_Z},
    {PAD_TRIGGER_L, PadState::BUTTON_L},        {PAD_TRIGGER_R, PadState::BUTTON_R},
};

static const unsigned int s_channels[] = {
    PAD_CHAN0_BIT,
    PAD_CHAN1_BIT,
    PAD_CHAN2_BIT,
    PAD_CHAN3_BIT,
};

/* Moves a negative reading one step toward zero, so that both directions end at 127.
 * Matching workaround: an inferred inline function (name inferred), of which no copy is known.
 * ReadSticks stays a call in Read, which the compiler does only to a function that contains a call
 * that could be expanded as well, and it extends the sign of the sum again before it negates it
 * (USA (GUPE8P) 0x80358B8C and 0x80358BB8), as for the result of a short function. Revisit when a
 * release with a copy turns up. */
static inline short MakeSymmetric(s8 value) {
    return value < 0 ? value + 1 : value;
}

/* Inferred name. The Y axes are reversed. */
static void ReadSticks(PadSample *sample, const PADStatus *pad) {
    sample->stick[0] = MakeSymmetric(pad->stickX);
    sample->stick[1] = -MakeSymmetric(pad->stickY);
    sample->substick[0] = MakeSymmetric(pad->substickX);
    sample->substick[1] = -MakeSymmetric(pad->substickY);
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

/* The caller supplies at most four samples. Only SAMPLE_STATUS_OK updates the buttons and sticks.
 * Rotate the port eligible for a reset on each read, across all instances. */
bool ManagerImpGc::Read(PadSample *samples, unsigned int count) {
    static unsigned int resetPort = 0;
    PADStatus pads[PAD_MAX_CONTROLLERS];
    PADRead(pads);
    for (unsigned int i = 0; i < count; ++i) {
        PADStatus &pad = pads[i];
        PadSample &sample = samples[i];
        switch (pad.err) {
        case PAD_ERR_NONE: {
            sample.status = SAMPLE_STATUS_OK;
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
            sample.status = SAMPLE_STATUS_DISCONNECTED;
            if (i == resetPort && m_lastError[i] != PAD_ERR_NO_CONTROLLER) {
                PADReset(s_channels[i]);
            }
            break;
        case PAD_ERR_NOT_READY:
            sample.status = SAMPLE_STATUS_OK;
            sample.buttons = 0;
            sample.stick[0] = 0;
            sample.stick[1] = 0;
            sample.substick[0] = 0;
            sample.substick[1] = 0;
            m_lastError[i] = pad.err;
            break;
        case PAD_ERR_TRANSFER:
        default:
            sample.status = SAMPLE_STATUS_ERROR;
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
