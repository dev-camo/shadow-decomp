/* The colour class and ten colours (see ColorARGB.h). File name inferred from the class. */
#include "Game/Math/ColorARGB.h"

ColorARGB::ColorARGB(u8 red_, u8 green_, u8 blue_)
    : alpha(0xFF), red(red_), green(green_), blue(blue_) {}

ColorARGB::ColorARGB(u8 alpha_, u8 red_, u8 green_, u8 blue_)
    : alpha(alpha_), red(red_), green(green_), blue(blue_) {}

void ColorARGB::Subtract(const ColorARGB &amount) {
#if defined(PLATFORM_PS2)
    /* Emotion Engine unsigned saturating packed-byte subtract (SLUS_212.61 0x66CF30). */
    register ColorARGB *destination = this;
    register const ColorARGB *source = &amount;
    // clang-format off
    asm {
        .set noreorder
        lw $6, 0(destination)
        lw $3, 0(source)
        psubub $6, $6, $3
        sw $6, 0(destination)
    }
    // clang-format on
#else
    const int newAlpha = alpha - amount.alpha;
    alpha = newAlpha <= 0 ? 0 : newAlpha;
    const int newRed = red - amount.red;
    red = newRed <= 0 ? 0 : newRed;
    const int newGreen = green - amount.green;
    green = newGreen <= 0 ? 0 : newGreen;
    const int newBlue = blue - amount.blue;
    blue = newBlue <= 0 ? 0 : newBlue;
#endif
}

const ColorARGB g_colorBlack(0x00, 0x00, 0x00);
const ColorARGB g_colorBlue(0x00, 0x00, 0xFF);
const ColorARGB g_colorCyan(0x00, 0xFF, 0xFF);
const ColorARGB g_colorGray(0x80, 0x80, 0x80);
const ColorARGB g_colorGreen(0x00, 0xFF, 0x00);
const ColorARGB g_colorLightGray(0xC8, 0xC8, 0xC8);
const ColorARGB g_colorMagenta(0xFF, 0x00, 0xFF);
const ColorARGB g_colorRed(0xFF, 0x00, 0x00);
const ColorARGB g_colorWhite(0xFF, 0xFF, 0xFF);
const ColorARGB g_colorYellow(0xFF, 0xFF, 0x00);
