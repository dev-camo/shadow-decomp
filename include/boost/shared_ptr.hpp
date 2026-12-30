#ifndef BOOST_SHARED_PTR_HPP
#define BOOST_SHARED_PTR_HPP

//
//  shared_ptr.hpp
//
//  (C) Copyright Greg Colvin and Beman Dawes 1998, 1999.
//  Copyright (c) 2001, 2002, 2003 Peter Dimov
//
//  Distributed under the Boost Software License, Version 1.0. (See
//  accompanying file LICENSE_1_0.txt or copy at
//  http://www.boost.org/LICENSE_1_0.txt)
//
//  See http://www.boost.org/libs/smart_ptr/shared_ptr.htm for documentation.
//
//  Adapted from Boost 1.32 (the include guard follows this project's naming). Exception support
//  follows boost/config.hpp. Threads, debug hooks and allocator overrides remain disabled
//  (no BOOST_HAS_THREADS, no BOOST_SP_ENABLE_DEBUG_HOOKS, no allocator override);
//  The selected MWCC Boost configuration also defines
//  BOOST_NO_MEMBER_TEMPLATE_FRIENDS. BOOST_ASSERT has its expansion for a build without
//  assertions (boost/assert.hpp). operator-> keeps Boost's check (see the comment there); the
//  checks in reset() and operator* are left out. The workarounds for other compilers are
//  dropped. Left out, because the reconstructed units use none of them: the auto_ptr constructor
//  and assignment, the polymorphic_cast_tag constructor, the deprecated shared_*_cast functions,
//  operator<< and the free get_deleter function. The conversion to bool is the plain operator
//  bool (see the comment there). The bodies stay in the classes as in Boost: the game's inlining
//  depends on them (see cflags_game_cpp in configure.py).
//

#include "boost/config.hpp"
#include "boost/assert.hpp"
#include "boost/checked_delete.hpp"
#include "boost/throw_exception.hpp"
#include "boost/detail/shared_count.hpp"
#include <algorithm> // for std::swap
#include <functional>
#include <typeinfo>

namespace boost {

template <class T> class weak_ptr;
template <class T> class enable_shared_from_this;

namespace detail {

struct static_cast_tag {};
struct const_cast_tag {};
struct dynamic_cast_tag {};

template <class T> struct shared_ptr_traits {
    typedef T &reference;
};

template <> struct shared_ptr_traits<void> {
    typedef void reference;
};

template <> struct shared_ptr_traits<void const> {
    typedef void reference;
};

template <> struct shared_ptr_traits<void volatile> {
    typedef void reference;
};

template <> struct shared_ptr_traits<void const volatile> {
    typedef void reference;
};

// enable_shared_from_this support

template <class T, class Y>
void sp_enable_shared_from_this(shared_count const &pn, boost::enable_shared_from_this<T> const *pe,
                                Y const *px) {
    if (pe != 0)
        pe->_internal_weak_this._internal_assign(const_cast<Y *>(px), pn);
}

inline void sp_enable_shared_from_this(shared_count const & /*pn*/, ...) {}

} // namespace detail

//
//  shared_ptr
//
//  An enhanced relative of scoped_ptr with reference counted copy semantics.
//  The object pointed to is deleted when the last shared_ptr pointing to it
//  is destroyed or reset.
//

template <class T> class shared_ptr {
  private:
    typedef shared_ptr<T> this_type;

  public:
    typedef T element_type;
    typedef T value_type;
    typedef T *pointer;
    typedef typename detail::shared_ptr_traits<T>::reference reference;

    shared_ptr()
        : px(0), pn() // never throws in 1.30+
    {}

    template <class Y>
    explicit shared_ptr(Y *p)
        : px(p), pn(p, checked_deleter<Y>()) // Y must be complete
    {
        detail::sp_enable_shared_from_this(pn, p, p);
    }

    //
    // Requirements: D's copy constructor must not throw
    //
    // shared_ptr will release p by calling d(p)
    //

    template <class Y, class D> shared_ptr(Y *p, D d) : px(p), pn(p, d) {
        detail::sp_enable_shared_from_this(pn, p, p);
    }

    //  generated copy constructor, assignment, destructor are fine...

    template <class Y>
    explicit shared_ptr(weak_ptr<Y> const &r)
        : pn(r.pn) // may throw
    {
        // it is now safe to copy r.px, as pn(r.pn) did not throw
        px = r.px;
    }

    template <class Y>
    shared_ptr(shared_ptr<Y> const &r)
        : px(r.px), pn(r.pn) // never throws
    {}

    template <class Y>
    shared_ptr(shared_ptr<Y> const &r, detail::static_cast_tag)
        : px(static_cast<element_type *>(r.px)), pn(r.pn) {}

    template <class Y>
    shared_ptr(shared_ptr<Y> const &r, detail::const_cast_tag)
        : px(const_cast<element_type *>(r.px)), pn(r.pn) {}

    template <class Y>
    shared_ptr(shared_ptr<Y> const &r, detail::dynamic_cast_tag)
        : px(dynamic_cast<element_type *>(r.px)), pn(r.pn) {
        if (px == 0) // need to allocate new counter -- the cast failed
        {
            pn = detail::shared_count();
        }
    }

    template <class Y>
    shared_ptr &operator=(shared_ptr<Y> const &r) // never throws
    {
        px = r.px;
        pn = r.pn; // shared_count::op= doesn't throw
        return *this;
    }

    void reset() // never throws in 1.30+
    {
        this_type().swap(*this);
    }

    template <class Y>
    void reset(Y *p) // Y must be complete
    {
        this_type(p).swap(*this);
    }

    template <class Y, class D> void reset(Y *p, D d) {
        this_type(p, d).swap(*this);
    }

    reference operator*() const // never throws
    {
        return *px;
    }

    T *operator->() const // never throws
    {
        // Boost's check, ((void)0) in this build. The statement still changes the code: with it the
        // constructors of BreakWall and SetSuperComputer load the crash information's pointer
        // before the model's, as the original does; without it they load the model's first.
        BOOST_ASSERT(px != 0);
        return px;
    }

    T *get() const // never throws
    {
        return px;
    }

    // implicit conversion to "bool"
    //
    // The game's code compiles a shared_ptr tested in a condition (for example a pointer declared
    // in an if condition from weak_ptr::lock) to a compare of px with zero, materialised as a bool
    // before the condition's temporaries are destroyed and then tested with clrlwi. Boost 1.32
    // gives Metrowerks compilers a conversion to a member function pointer, which this compiler
    // tests with a __ptmf_test call, and other compilers a conversion to a data member pointer,
    // which this compiler tests with a cmplwi of the pointer instead of the bool (in
    // SuperComputer's attack callback and constructor). The game's form is the plain operator
    // bool, which Boost keeps for old Sun compilers: the North American Xbox release has a copy
    // of it (0x52740) that returns px != 0 as a bool, and so has the PS2 release (SLUS-21261)
    // (0x2E3F50, 0x379E80 and 0x413A60).
    //
    // The game tests its pointers with if (p) and if (!p). The PS2 release shows five tests that
    // compare the pointer with 0 instead, which converts it to a bool first and compares that:
    // Ring::CollectTouchedRings (0x3518DC), ScatteringRing::Update (0x358CA4),
    // EggLastMechFeverRing::Update (0x668034), SavePoint::OnCollision (0x356A4C) and
    // SavePoint::UpdateBody (0x356FEC). The first of them has the conversion on the GameCube, too
    // (USA (GUPE8P) 0x80112B34); for the other four both forms give the same code there.

    operator bool() const // never throws
    {
        return px != 0;
    }

    // operator! is redundant, but some compilers need it. (The North American Xbox release has a
    // copy of it at 0x22BA40.)

    bool operator!() const // never throws
    {
        return px == 0;
    }

    bool unique() const // never throws
    {
        return pn.unique();
    }

    long use_count() const // never throws
    {
        return pn.use_count();
    }

    void swap(shared_ptr<T> &other) // never throws
    {
        std::swap(px, other.px);
        pn.swap(other.pn);
    }

    template <class Y> bool _internal_less(shared_ptr<Y> const &rhs) const {
        return pn < rhs.pn;
    }

    void *_internal_get_deleter(std::type_info const &ti) const {
        return pn.get_deleter(ti);
    }

    // Tasteless as this may seem, making all members public allows member templates
    // to work in the absence of member template friends. (Matthew Langston)
    // MWCC does not support member template friends (BOOST_NO_MEMBER_TEMPLATE_FRIENDS), so
    // this is the form boost selects for it.

    /* 0x0 */ T *px;                   // contained pointer
    /* 0x4 */ detail::shared_count pn; // reference counter

}; // shared_ptr

template <class T, class U> inline bool operator==(shared_ptr<T> const &a, shared_ptr<U> const &b) {
    return a.get() == b.get();
}

template <class T, class U> inline bool operator!=(shared_ptr<T> const &a, shared_ptr<U> const &b) {
    return a.get() != b.get();
}

template <class T, class U> inline bool operator<(shared_ptr<T> const &a, shared_ptr<U> const &b) {
    return a._internal_less(b);
}

template <class T> inline void swap(shared_ptr<T> &a, shared_ptr<T> &b) {
    a.swap(b);
}

template <class T, class U> shared_ptr<T> static_pointer_cast(shared_ptr<U> const &r) {
    return shared_ptr<T>(r, detail::static_cast_tag());
}

template <class T, class U> shared_ptr<T> const_pointer_cast(shared_ptr<U> const &r) {
    return shared_ptr<T>(r, detail::const_cast_tag());
}

template <class T, class U> shared_ptr<T> dynamic_pointer_cast(shared_ptr<U> const &r) {
    return shared_ptr<T>(r, detail::dynamic_cast_tag());
}

// get_pointer() enables boost::mem_fn to recognize shared_ptr

template <class T> inline T *get_pointer(shared_ptr<T> const &p) {
    return p.get();
}

} // namespace boost

#endif
