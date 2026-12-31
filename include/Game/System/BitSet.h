#ifndef GAME_SYSTEM_BITSET_H
#define GAME_SYSTEM_BITSET_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The game's two templates for sets of flag bits. BitSet keeps the bits in one word of type T,
 * BitArray in as many words as N bits need. No bit number is range checked.
 *
 * The name BitSet32 comes from the camera editor in the Xbox releases. Its class
 * PJSCamera::EditBitSet32 edits the BitSet32 of a camera's set data
 * (PJSCamera::SetCameraData::m_setFlag, at 0x16AC72 in the North American release), and
 * PJSCamera::EditBitUint32 edits the word m_modeFlag, a plain u32 (0x16AB87). BitArray and the
 * names of the members are inferred, and so is the meaning of the array's parameter.
 *
 * All members are called in the GameCube and the PS2 release (SLUS-21261), even those of one
 * instruction: they are defined outside the classes and not declared inline, so the compiler
 * creates an instance only after the code of the functions that use it. Its one copy stands behind
 * the ordinary functions of the first file that needs it. The PS2 release shows that every member
 * that changes the bits returns the object. */
template <class T> class BitSet {
  public:
    /* Clears every bit. */
    BitSet();
    /* Starts with the given bits. */
    explicit BitSet(T bits);
    BitSet(const BitSet &other);
    BitSet &operator=(const BitSet &other);

    BitSet &Clear();
    BitSet &Reset(int bit);
    BitSet &Set(int bit);
    /* Sets the bit when value is true and clears it otherwise. */
    BitSet &Set(int bit, bool value);
    BitSet &Flip(int bit);
    bool Test(int bit) const;
    /* The number of bits that are set. */
    u32 Count() const;

    /* 0x0 */ T m_bits;
};

template <class T> BitSet<T>::BitSet() : m_bits(0) {}

template <class T> BitSet<T>::BitSet(T bits) : m_bits(bits) {}

template <class T> BitSet<T>::BitSet(const BitSet &other) : m_bits(other.m_bits) {}

template <class T> BitSet<T> &BitSet<T>::operator=(const BitSet &other) {
    m_bits = other.m_bits;
    return *this;
}

template <class T> BitSet<T> &BitSet<T>::Clear() {
    m_bits = 0;
    return *this;
}

template <class T> BitSet<T> &BitSet<T>::Set(int bit) {
    m_bits |= 1U << bit;
    return *this;
}

template <class T> BitSet<T> &BitSet<T>::Set(int bit, bool value) {
    if (value) {
        m_bits |= 1U << bit;
    } else {
        m_bits &= ~(1U << bit);
    }
    return *this;
}

template <class T> BitSet<T> &BitSet<T>::Reset(int bit) {
    m_bits &= ~(1U << bit);
    return *this;
}

template <class T> BitSet<T> &BitSet<T>::Flip(int bit) {
    m_bits ^= 1U << bit;
    return *this;
}

template <class T> bool BitSet<T>::Test(int bit) const {
    return (m_bits & (1U << bit)) != 0;
}

template <class T> u32 BitSet<T>::Count() const {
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

typedef BitSet<u32> BitSet32;
CHECK_SIZEOF(BitSet32, 0x4);
CHECK_SIZEOF(BitSet<u16>, 0x2);

/* The parameter is taken to be the number of bits, not of words: Any counts up to 512 for the set
 * of sixteen words (0x802BCABC in USA (GUPE8P)), and Boss::Diablon uses an instance with a single
 * word although BitSet exists. The exact number is unknown when it is not a multiple of
 * 32. */
template <int N> class BitArray {
  public:
    /* Clears every bit. */
    BitArray();
    BitArray(const BitArray &other);
    BitArray &operator=(const BitArray &other);

    BitArray &Clear();
    /* Whether any bit is set. */
    bool Any() const;
    bool Test(u32 bit) const;
    BitArray &Set(u32 bit);
    BitArray &Reset(u32 bit);

    enum { WORD_COUNT = (N + 31) / 32 };

    /* 0x0 */ u32 m_words[WORD_COUNT];
};

template <int N> BitArray<N>::BitArray() {
    for (int i = 0; i < WORD_COUNT; i++) {
        m_words[i] = 0;
    }
}

template <int N> BitArray<N>::BitArray(const BitArray &other) {
    for (int i = 0; i < WORD_COUNT; i++) {
        m_words[i] = other.m_words[i];
    }
}

template <int N> BitArray<N> &BitArray<N>::operator=(const BitArray &other) {
    for (int i = 0; i < WORD_COUNT; i++) {
        m_words[i] = other.m_words[i];
    }
    return *this;
}

template <int N> BitArray<N> &BitArray<N>::Clear() {
    for (int i = 0; i < WORD_COUNT; i++) {
        m_words[i] = 0;
    }
    return *this;
}

template <int N> bool BitArray<N>::Any() const {
    for (int i = 0; i < N; i++) {
        if (Test(i)) {
            return true;
        }
    }
    return false;
}

template <int N> bool BitArray<N>::Test(u32 bit) const {
    return (m_words[bit / 32] & (1U << (bit % 32))) != 0;
}

template <int N> BitArray<N> &BitArray<N>::Set(u32 bit) {
    m_words[bit / 32] |= 1U << (bit % 32);
    return *this;
}

template <int N> BitArray<N> &BitArray<N>::Reset(u32 bit) {
    m_words[bit / 32] &= ~(1U << (bit % 32));
    return *this;
}

CHECK_SIZEOF(BitArray<96>, 0xC);
CHECK_SIZEOF(BitArray<256>, 0x20);
CHECK_SIZEOF(BitArray<512>, 0x40);

#endif
