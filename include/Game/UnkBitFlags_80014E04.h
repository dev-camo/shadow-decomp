#ifndef GAME_UNKBITFLAGS_80014E04_H
#define GAME_UNKBITFLAGS_80014E04_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The game's two templates for sets of flag bits (placeholder names; the names of the members and
 * the meaning of the array's parameter are inferred). UnkBitFlagWord keeps the bits in one word of
 * type T, UnkBitFlagArray in as many words as N bits need. No bit number is range checked.
 *
 * All members are called in the GameCube and the PS2 release (SLUS-21261), even those of one
 * instruction: they are defined outside the classes and not declared inline, so the compiler
 * creates an instance only after the code of the functions that use it. Its one copy stands behind
 * the ordinary functions of the first file that needs it. The PS2 release shows that every member
 * that changes the bits returns the object. */
template <class T> class UnkBitFlagWord {
  public:
    /* Clears every bit. */
    UnkBitFlagWord();
    /* Starts with the given bits. */
    explicit UnkBitFlagWord(T bits);
    UnkBitFlagWord(const UnkBitFlagWord &other);
    UnkBitFlagWord &operator=(const UnkBitFlagWord &other);

    UnkBitFlagWord &Clear();
    UnkBitFlagWord &Reset(int bit);
    UnkBitFlagWord &Set(int bit);
    /* Sets the bit when value is true and clears it otherwise. */
    UnkBitFlagWord &Set(int bit, bool value);
    UnkBitFlagWord &Flip(int bit);
    bool Test(int bit) const;
    /* The number of bits that are set. */
    u32 Count() const;

    /* 0x0 */ T m_bits;
};

template <class T> UnkBitFlagWord<T>::UnkBitFlagWord() : m_bits(0) {}

template <class T> UnkBitFlagWord<T>::UnkBitFlagWord(T bits) : m_bits(bits) {}

template <class T>
UnkBitFlagWord<T>::UnkBitFlagWord(const UnkBitFlagWord &other) : m_bits(other.m_bits) {}

template <class T> UnkBitFlagWord<T> &UnkBitFlagWord<T>::operator=(const UnkBitFlagWord &other) {
    m_bits = other.m_bits;
    return *this;
}

template <class T> UnkBitFlagWord<T> &UnkBitFlagWord<T>::Clear() {
    m_bits = 0;
    return *this;
}

template <class T> UnkBitFlagWord<T> &UnkBitFlagWord<T>::Set(int bit) {
    m_bits |= 1U << bit;
    return *this;
}

template <class T> UnkBitFlagWord<T> &UnkBitFlagWord<T>::Set(int bit, bool value) {
    if (value) {
        m_bits |= 1U << bit;
    } else {
        m_bits &= ~(1U << bit);
    }
    return *this;
}

template <class T> UnkBitFlagWord<T> &UnkBitFlagWord<T>::Reset(int bit) {
    m_bits &= ~(1U << bit);
    return *this;
}

template <class T> UnkBitFlagWord<T> &UnkBitFlagWord<T>::Flip(int bit) {
    m_bits ^= 1U << bit;
    return *this;
}

template <class T> bool UnkBitFlagWord<T>::Test(int bit) const {
    return (m_bits & (1U << bit)) != 0;
}

template <class T> u32 UnkBitFlagWord<T>::Count() const {
    T bits = m_bits;
    u32 mask = 1;
    u32 count = 0;
    for (u32 i = 0; i < sizeof(T) * 8; i++) {
        if ((bits & mask) != 0) {
            count++;
        }
        mask <<= 1;
    }
    return count;
}

typedef UnkBitFlagWord<u32> UnkBitFlags_80014E04;
CHECK_SIZEOF(UnkBitFlags_80014E04, 0x4);
CHECK_SIZEOF(UnkBitFlagWord<u16>, 0x2);

/* The parameter is taken to be the number of bits, not of words: Any counts up to 512 for the set
 * of sixteen words (0x802BCABC in USA (GUPE8P)), and Boss::Diablon uses an instance with a single
 * word although UnkBitFlagWord exists. The exact number is unknown when it is not a multiple of
 * 32. */
template <int N> class UnkBitFlagArray {
  public:
    /* Clears every bit. */
    UnkBitFlagArray();
    UnkBitFlagArray(const UnkBitFlagArray &other);
    UnkBitFlagArray &operator=(const UnkBitFlagArray &other);

    UnkBitFlagArray &Clear();
    /* Whether any bit is set. */
    bool Any() const;
    bool Test(u32 bit) const;
    UnkBitFlagArray &Set(u32 bit);
    UnkBitFlagArray &Reset(u32 bit);

    enum { WORD_COUNT = (N + 31) / 32 };

    /* 0x0 */ u32 m_words[WORD_COUNT];
};

template <int N> UnkBitFlagArray<N>::UnkBitFlagArray() {
    for (int i = 0; i < WORD_COUNT; i++) {
        m_words[i] = 0;
    }
}

template <int N> UnkBitFlagArray<N>::UnkBitFlagArray(const UnkBitFlagArray &other) {
    for (int i = 0; i < WORD_COUNT; i++) {
        m_words[i] = other.m_words[i];
    }
}

template <int N> UnkBitFlagArray<N> &UnkBitFlagArray<N>::operator=(const UnkBitFlagArray &other) {
    for (int i = 0; i < WORD_COUNT; i++) {
        m_words[i] = other.m_words[i];
    }
    return *this;
}

template <int N> UnkBitFlagArray<N> &UnkBitFlagArray<N>::Clear() {
    for (int i = 0; i < WORD_COUNT; i++) {
        m_words[i] = 0;
    }
    return *this;
}

template <int N> bool UnkBitFlagArray<N>::Any() const {
    for (int i = 0; i < N; i++) {
        if (Test(i)) {
            return true;
        }
    }
    return false;
}

template <int N> bool UnkBitFlagArray<N>::Test(u32 bit) const {
    return (m_words[bit / 32] & (1U << (bit % 32))) != 0;
}

template <int N> UnkBitFlagArray<N> &UnkBitFlagArray<N>::Set(u32 bit) {
    m_words[bit / 32] |= 1U << (bit % 32);
    return *this;
}

template <int N> UnkBitFlagArray<N> &UnkBitFlagArray<N>::Reset(u32 bit) {
    m_words[bit / 32] &= ~(1U << (bit % 32));
    return *this;
}

CHECK_SIZEOF(UnkBitFlagArray<96>, 0xC);
CHECK_SIZEOF(UnkBitFlagArray<256>, 0x20);
CHECK_SIZEOF(UnkBitFlagArray<512>, 0x40);

#endif
