#ifndef BOOST_SCOPED_PTR_HPP
#define BOOST_SCOPED_PTR_HPP

//  (C) Copyright Greg Colvin and Beman Dawes 1998, 1999.
//  Copyright (c) 2001, 2002 Peter Dimov
//
//  Distributed under the Boost Software License, Version 1.0. (See
//  accompanying file LICENSE_1_0.txt or copy at
//  http://www.boost.org/LICENSE_1_0.txt)
//
//  http://www.boost.org/libs/smart_ptr/scoped_ptr.htm
//
//  Adapted from Boost 1.32 (boost/scoped_ptr.hpp): the include guard follows this project's
//  naming. The debug hooks, the auto_ptr constructor, the conversion to bool and the free swap
//  and get_pointer functions are left out because the reconstructed units use none of them.
//  BOOST_ASSERT has its expansion for a build without assertions (boost/assert.hpp). operator->
//  keeps Boost's check (see the comment there); the checks in reset() and operator* are left
//  out.

#include "boost/assert.hpp"
#include "boost/checked_delete.hpp"

namespace boost {

//  scoped_ptr mimics a built-in pointer except that it guarantees deletion
//  of the object pointed to, either on destruction of the scoped_ptr or via
//  an explicit reset(). scoped_ptr is a simple solution for simple needs;
//  use shared_ptr or std::auto_ptr if your needs are more complex.

template <class T>
class scoped_ptr // noncopyable
{
  private:
    /* 0x0 */ T *ptr;

    scoped_ptr(scoped_ptr const &);
    scoped_ptr &operator=(scoped_ptr const &);

    typedef scoped_ptr<T> this_type;

  public:
    typedef T element_type;

    explicit scoped_ptr(T *p = 0)
        : ptr(p) // never throws
    {}

    ~scoped_ptr() // never throws
    {
        boost::checked_delete(ptr);
    }

    void reset(T *p = 0) // never throws
    {
        this_type(p).swap(*this);
    }

    T &operator*() const // never throws
    {
        return *ptr;
    }

    T *operator->() const // never throws
    {
        // Boost's check, ((void)0) in this build. The statement still changes the code: with it,
        // PJSCamera::CameraModeFixLook2's constructor loads the state pointer before the float
        // in each of its four copies into the state, and its UnkSlot1 loads the state's floats in
        // the order 0x0, 0x8, 0xC, 0x4, as the original does; without it, the constructor loads
        // each float first and UnkSlot1 loads 0x4 before 0xC (measured).
        BOOST_ASSERT(ptr != 0);
        return ptr;
    }

    T *get() const // never throws
    {
        return ptr;
    }

    bool operator!() const // never throws
    {
        return ptr == 0;
    }

    void swap(scoped_ptr &b) // never throws
    {
        T *tmp = b.ptr;
        b.ptr = ptr;
        ptr = tmp;
    }
};

} // namespace boost

#endif
