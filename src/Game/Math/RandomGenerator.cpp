/* The functions of RandomGenerator (file name inferred from the class; it fits the alphabetical
 * order, see Matrix34.cpp). Definitions are in reverse address order, because deferred inlining
 * emits the last one first. */
#include "Game/Math/RandomGenerator.h"

float RandomGenerator::NextFloat() {
    u32 next = m_state[1];
    next <<= 1;
    if (m_state[0] & 0x80000000) {
        ++next;
    }
    next <<= 1;
    if (m_state[0] & 0x40000000) {
        ++next;
    }

    m_state[3] <<= 1;
    if (m_state[2] & 0x80000000) {
        ++m_state[3];
    }
    next ^= m_state[3];

    m_state[3] = m_state[2];
    m_state[2] = m_state[1];
    m_state[1] = m_state[0];
    m_state[0] = next;
    return (float)(next >> 1) * (1.0f / 2147483648.0f);
}

void RandomGenerator::SetSeed(u32 seed) {
    m_state[0] = seed;
    m_state[1] = seed ^ 0x3CC19185;
    m_state[2] = seed ^ 0x01C9C2D0;
    m_state[3] = seed ^ 0x2E43C13E;
}
