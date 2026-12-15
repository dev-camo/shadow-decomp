#ifndef GAME_UNKBITFLAGS_80014E04_H
#define GAME_UNKBITFLAGS_80014E04_H

#include <dolphin/types.h>
#include "layout_check.h"

/* A word of flag bits addressed by bit number (placeholder name: the original class is unknown).
 * The game calls every member out of line; the copies the linker kept are the default constructor
 * at 0x80014E04, the value constructor at 0x8000AAEC, the assignment at 0x8000B21C, Clear at
 * 0x80014E10, Set at 0x80014E1C, Test at 0x80014E34, Reset at 0x8006127C and the copy constructor
 * at 0x801C7E80. Method names are inferred from what those copies do.
 *
 * Matching workaround: the class template and its word-type parameter are inferred; the game has
 * only the u32 instance, so neither the parameter nor the template's name is recoverable. Every
 * kept copy sits in the file of its member's earliest caller (USA (GUPE8P): ResourceOneFile's
 * constructor for the default constructor, Clear and Set, 0x80014C9C-0x80014CD8; 0x80014A30 for
 * Test; 0x8000AA4C, 0x8000B0C8, 0x8005FA54 and 0x801C80E4 for the value constructor, the
 * assignment, Reset and the copy constructor), which is where the linker keeps weak copies.
 * Under the game's inline settings (noauto, level 1, deferred) MWCC expands in-class members of
 * this size at their calls, while members of a class template defined outside the class stay out
 * of line as weak copies, emitted after the file's own functions in declaration order. The
 * original places the copy constructor before SetCameraDataManager::Clear, just after the
 * UnkCameraModeParams_8000EBB0 copy constructor (not a template). This build emits the flag copy
 * constructor after that file's own functions instead, and does not emit the
 * UnkCameraModeParams_8000EBB0 copy constructor at all: it is declared out of line, so the file
 * calls it externally. Revisit if a file with two different instances, or the original class,
 * turns up. */
template <class T> class UnkBitFlagWord {
  public:
    /* Clears every bit. */
    UnkBitFlagWord();
    /* Starts with the given bits (0x8000AAEC; stores its argument). */
    explicit UnkBitFlagWord(T bits);
    /* Copies the bits (0x801C7E80; the camera set-data entry's copy constructor at 0x801C80A4
     * calls it for the flags at 0x10). */
    UnkBitFlagWord(const UnkBitFlagWord &other);
    void Clear();
    /* Returns the object: the copy at 0x80014E1C leaves its address in r3, and EnemyBaseAI's
     * command handler reads the flags word through the result (0x8019E07C). */
    UnkBitFlagWord &Set(int bit);
    /* Sets the bit at index bit when value is true and clears it otherwise (0x803375E8 in USA
     * (GUPE8P)). The name and the void return are inferred: r3 still holds the object on both
     * paths, and the one caller (fn_80337300) ignores it. */
    void Set(int bit, bool value);
    bool Test(int bit) const;
    void Reset(int bit);
    /* Flips the bit at index bit (0x80082AE4 in USA (GUPE8P); name inferred). */
    void Flip(int bit);
    /* Copies the bits (0x8000B21C; the FireRing gadget assigns a flags object made with the value
     * constructor through it). */
    UnkBitFlagWord &operator=(const UnkBitFlagWord &other);

    /* 0x0 */ T m_bits;
};

template <class T> UnkBitFlagWord<T>::UnkBitFlagWord() : m_bits(0) {}

template <class T> UnkBitFlagWord<T>::UnkBitFlagWord(T bits) : m_bits(bits) {}

template <class T>
UnkBitFlagWord<T>::UnkBitFlagWord(const UnkBitFlagWord &other) : m_bits(other.m_bits) {}

template <class T> void UnkBitFlagWord<T>::Clear() {
    m_bits = 0;
}

template <class T> UnkBitFlagWord<T> &UnkBitFlagWord<T>::Set(int bit) {
    m_bits |= 1U << bit;
    return *this;
}

template <class T> void UnkBitFlagWord<T>::Set(int bit, bool value) {
    if (value) {
        m_bits |= 1U << bit;
    } else {
        m_bits &= ~(1U << bit);
    }
}

template <class T> bool UnkBitFlagWord<T>::Test(int bit) const {
    return (m_bits & (1U << bit)) != 0;
}

template <class T> void UnkBitFlagWord<T>::Reset(int bit) {
    m_bits &= ~(1U << bit);
}

template <class T> void UnkBitFlagWord<T>::Flip(int bit) {
    m_bits ^= 1U << bit;
}

template <class T> UnkBitFlagWord<T> &UnkBitFlagWord<T>::operator=(const UnkBitFlagWord &other) {
    m_bits = other.m_bits;
    return *this;
}

/* The game's only instance, under its earlier placeholder name. */
typedef UnkBitFlagWord<u32> UnkBitFlags_80014E04;
CHECK_SIZEOF(UnkBitFlags_80014E04, 0x4);

#endif
