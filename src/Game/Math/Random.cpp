/* SonicUSA::System::Random (class name from RTTI): a Mersenne Twister (MT19937) random number
 * generator, the global generator that the game draws from, and the free functions that read it.
 * The file is named after the class. Names marked "(name inferred)" are not original. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include <cmath>

#include <dolphin/types.h>
#include "Game/Math/Random.h"
#include "layout_check.h"

namespace SonicUSA {
namespace System {

class Random {
  public:
    Random(u32 seed);
    virtual ~Random();

    /* Fills the state from a seed. It is expanded in the constructor; the North American Xbox
     * release has a copy at 0x003272F0 (name inferred). */
    void SetSeed(u32 seed);
    /* Returns the next float from 0 up to but excluding 1 before rounding to float; NextBits() >=
     * 0xFFFFFF80 rounds to 1.0f (name inferred). */
    float NextFloat();
    /* Returns the next float from 0 up to and including 1 (name inferred). */
    float NextFloatInclusive();
    /* Returns the next float between min and max (name inferred). */
    float NextFloat(float min, float max);
    /* Returns floor(count * NextFloat()), clamped below count outside SHADOW_MATCHING (name
     * inferred). */
    u32 NextInt(u32 count);

  private:
    /* Unsigned: the regeneration loop compares its int counter with them unsigned, as the original
     * does (cmplwi). */
    static const u32 STATE_SIZE = 624;
    static const u32 STATE_SHIFT = 397;

    /* Returns the next 32 random bits, regenerating the whole state when it is used up. Its callers
     * expand it; the PS2 release (SLUS-21261) keeps it at 0x0028D6C0, in front of RandomInt (name
     * inferred). */
    u32 NextBits();

    /* 0x04 */ u32 m_state[STATE_SIZE];
    /* 0x9C4 */ u32 m_index;
};
CHECK_SIZEOF(Random, 0x9C8);

/* The generator's twist matrix: the lowest bit of the mixed state words selects whether to xor in
 * the matrix constant (name inferred). It is not const: the original keeps it in .data. */
static u32 s_twistMatrix[2] = {0, 0x9908B0DF};

} // namespace System
} // namespace SonicUSA

using SonicUSA::System::Random;

void Random::SetSeed(u32 seed) {
    m_state[0] = seed;
    for (m_index = 1; m_index < STATE_SIZE; m_index++) {
        m_state[m_index] =
            1812433253 * (m_state[m_index - 1] ^ (m_state[m_index - 1] >> 30)) + m_index;
    }
}

/* The generator that the free functions below draw from (name inferred). */
static Random s_random(0xBADED9A7);

Random::Random(u32 seed) {
    SetSeed(seed);
}

Random::~Random() {}

float RandomFloat() {
    return s_random.NextFloat();
}

float Random::NextFloatInclusive() {
    return NextBits() * (1.0 / 4294967295.0);
}

float RandomFloatInclusive() {
    return s_random.NextFloatInclusive();
}

float Random::NextFloat(float min, float max) {
    return min + (max - min) * NextFloat();
}

float RandomRange(float min, float max) {
    return s_random.NextFloat(min, max);
}

float Random::NextFloat() {
    return NextBits() * (1.0 / 4294967296.0);
}

u32 Random::NextInt(u32 count) {
    float scaled = std::floor(count * NextFloat());
    //! @bug NextFloat() rounds NextBits() >= 0xFFFFFF80 up to 1.0f (frsp at USA (GUPE8P)
    //! 0x8040EC74, Japan (GUPJ8P) 0x8040F2B4, PAL (GUPP8P) 0x8040FCC4), and the original multiplies
    //! in single precision (fmuls at USA 0x8040EAF0, Japan 0x8040F130, PAL 0x8040FB40), returning
    //! count (or overflowing u32 when float(count) rounds to 2^32 for count >= 0xFFFFFF80). Callers
    //! that index an array with the result then read past the end (for example ChaoHolder.cpp,
    //! EggLastMechSlotManager.cpp, EggShadowAndroidAI.cpp, GunSoldierVoice.cpp, NpcMessage.cpp and
    //! RainEffect.cpp; FleetHolder.cpp passes it to vector::at, which aborts). Builds without
    //! SHADOW_MATCHING keep the single-precision product, return 0 when count is 0, and clamp
    //! values >= double(count) to count - 1 before casting to u32.
#ifndef SHADOW_MATCHING
    if (count == 0) {
        return 0;
    }
    if (scaled >= static_cast<double>(count)) {
        return count - 1;
    }
#endif
    return static_cast<u32>(scaled);
}

u32 RandomInt(u32 count) {
    return s_random.NextInt(count);
}

u32 Random::NextBits() {
    u32 bits;
    int kk;
    if (m_index >= STATE_SIZE) {
        for (kk = 0; kk < STATE_SIZE - STATE_SHIFT; kk++) {
            bits = (m_state[kk] & 0x80000000) | (m_state[kk + 1] & 0x7FFFFFFF);
            m_state[kk] = m_state[kk + STATE_SHIFT] ^ (bits >> 1) ^ s_twistMatrix[bits & 1];
        }
        for (; kk < STATE_SIZE - 1; kk++) {
            bits = (m_state[kk] & 0x80000000) | (m_state[kk + 1] & 0x7FFFFFFF);
            m_state[kk] =
                m_state[kk + STATE_SHIFT - STATE_SIZE] ^ (bits >> 1) ^ s_twistMatrix[bits & 1];
        }
        bits = (m_state[STATE_SIZE - 1] & 0x80000000) | (m_state[0] & 0x7FFFFFFF);
        m_state[STATE_SIZE - 1] = m_state[STATE_SHIFT - 1] ^ (bits >> 1) ^ s_twistMatrix[bits & 1];
        m_index = 0;
    }

    bits = m_state[m_index++];
    bits ^= bits >> 11;
    bits ^= (bits << 7) & 0x9D2C5680;
    bits ^= (bits << 15) & 0xEFC60000;
    bits ^= bits >> 18;
    return bits;
}
