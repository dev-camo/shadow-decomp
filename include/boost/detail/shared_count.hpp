#ifndef BOOST_DETAIL_SHARED_COUNT_HPP
#define BOOST_DETAIL_SHARED_COUNT_HPP

//
//  detail/shared_count.hpp
//
//  Copyright (c) 2001, 2002, 2003 Peter Dimov and Multi Media Ltd.
//
//  Distributed under the Boost Software License, Version 1.0. (See
//  accompanying file LICENSE_1_0.txt or copy at
//  http://www.boost.org/LICENSE_1_0.txt)
//
//  Adapted from Boost 1.32 (the include guard follows this project's naming). The configuration is
//  resolved as in boost/shared_ptr.hpp, which has the details.
//

#include "boost/config.hpp"
#include "boost/checked_delete.hpp"
#include "boost/throw_exception.hpp"
#include <exception>
#include <functional>
#include <new>
#include <typeinfo>
#include "layout_check.h"

namespace boost {

class bad_weak_ptr : public std::exception {
  public:
    virtual char const *what() const throw() {
        return "boost::bad_weak_ptr";
    }
};
CHECK_SIZEOF(boost::bad_weak_ptr, 0x4);

namespace detail {

class sp_counted_base {
  public:
    sp_counted_base() : use_count_(1), weak_count_(1) {}

    virtual ~sp_counted_base() // nothrow
    {}

    // dispose() is called when use_count_ drops to zero, to release
    // the resources managed by *this.

    virtual void dispose() = 0; // nothrow

    // destruct() is called when weak_count_ drops to zero.

    virtual void destruct() // nothrow
    {
        delete this;
    }

    virtual void *get_deleter(std::type_info const &ti) = 0;

    void add_ref_copy() {
        ++use_count_;
    }

    void add_ref_lock() {
        if (use_count_ == 0)
            boost::throw_exception(boost::bad_weak_ptr());
        ++use_count_;
    }

    void release() // nothrow
    {
        // In threaded builds this scope holds the mutex lock.
        {
            long new_use_count = --use_count_;

            if (new_use_count != 0)
                return;
        }

        dispose();
        weak_release();
    }

    void weak_add_ref() // nothrow
    {
        ++weak_count_;
    }

    void weak_release() // nothrow
    {
        long new_weak_count;

        // In threaded builds this scope holds the mutex lock.
        {
            new_weak_count = --weak_count_;
        }

        if (new_weak_count == 0) {
            destruct();
        }
    }

    long use_count() const // nothrow
    {
        return use_count_;
    }

  private:
    sp_counted_base(sp_counted_base const &);
    sp_counted_base &operator=(sp_counted_base const &);

    // long has 64 bits on the PS2, so the counts are at 0x8 and 0x10 there.
    /* 0x4 */ long use_count_;  // #shared
    /* 0x8 */ long weak_count_; // #weak + (#shared != 0)
};
CHECK_SIZEOF_GC(boost::detail::sp_counted_base, 0xC);
CHECK_SIZEOF_PS2(boost::detail::sp_counted_base, 0x18);

template <class P, class D> class sp_counted_base_impl : public sp_counted_base {
  private:
    /* 0xC */ P ptr;  // copy constructor must not throw
    /* 0x10 */ D del; // copy constructor must not throw

    sp_counted_base_impl(sp_counted_base_impl const &);
    sp_counted_base_impl &operator=(sp_counted_base_impl const &);

    typedef sp_counted_base_impl<P, D> this_type;

  public:
    // pre: initial_use_count <= initial_weak_count, d(p) must not throw

    sp_counted_base_impl(P p, D d) : ptr(p), del(d) {}

    virtual void dispose() // nothrow
    {
        del(ptr);
    }

    virtual void *get_deleter(std::type_info const &ti) {
        return ti == typeid(D) ? &del : 0;
    }
};

class weak_count;

class shared_count {
  private:
    /* 0x0 */ sp_counted_base *pi_;

    friend class weak_count;

  public:
    shared_count()
        : pi_(0) // nothrow
    {}

    template <class P, class D> shared_count(P p, D d) : pi_(0) {
#ifndef BOOST_NO_EXCEPTIONS
        try {
            pi_ = new sp_counted_base_impl<P, D>(p, d);
        } catch (...) {
            d(p); // delete p
            throw;
        }
#else
        pi_ = new sp_counted_base_impl<P, D>(p, d);

        if (pi_ == 0) {
            d(p); // delete p
            boost::throw_exception(std::bad_alloc());
        }
#endif
    }

    ~shared_count() // nothrow
    {
        if (pi_ != 0)
            pi_->release();
    }

    shared_count(shared_count const &r)
        : pi_(r.pi_) // nothrow
    {
        if (pi_ != 0)
            pi_->add_ref_copy();
    }

    explicit shared_count(weak_count const &r); // throws bad_weak_ptr when r.use_count() == 0

    shared_count &operator=(shared_count const &r) // nothrow
    {
        sp_counted_base *tmp = r.pi_;

        if (tmp != pi_) {
            if (tmp != 0)
                tmp->add_ref_copy();
            if (pi_ != 0)
                pi_->release();
            pi_ = tmp;
        }

        return *this;
    }

    void swap(shared_count &r) // nothrow
    {
        sp_counted_base *tmp = r.pi_;
        r.pi_ = pi_;
        pi_ = tmp;
    }

    long use_count() const // nothrow
    {
        return pi_ != 0 ? pi_->use_count() : 0;
    }

    bool unique() const // nothrow
    {
        return use_count() == 1;
    }

    friend inline bool operator==(shared_count const &a, shared_count const &b) {
        return a.pi_ == b.pi_;
    }

    friend inline bool operator<(shared_count const &a, shared_count const &b) {
        return std::less<sp_counted_base *>()(a.pi_, b.pi_);
    }

    void *get_deleter(std::type_info const &ti) const {
        return pi_ ? pi_->get_deleter(ti) : 0;
    }
};
CHECK_SIZEOF(boost::detail::shared_count, 0x4);

class weak_count {
  private:
    /* 0x0 */ sp_counted_base *pi_;

    friend class shared_count;

  public:
    weak_count()
        : pi_(0) // nothrow
    {}

    weak_count(shared_count const &r)
        : pi_(r.pi_) // nothrow
    {
        if (pi_ != 0)
            pi_->weak_add_ref();
    }

    weak_count(weak_count const &r)
        : pi_(r.pi_) // nothrow
    {
        if (pi_ != 0)
            pi_->weak_add_ref();
    }

    ~weak_count() // nothrow
    {
        if (pi_ != 0)
            pi_->weak_release();
    }

    weak_count &operator=(shared_count const &r) // nothrow
    {
        sp_counted_base *tmp = r.pi_;
        if (tmp != 0)
            tmp->weak_add_ref();
        if (pi_ != 0)
            pi_->weak_release();
        pi_ = tmp;

        return *this;
    }

    weak_count &operator=(weak_count const &r) // nothrow
    {
        sp_counted_base *tmp = r.pi_;
        if (tmp != 0)
            tmp->weak_add_ref();
        if (pi_ != 0)
            pi_->weak_release();
        pi_ = tmp;

        return *this;
    }

    void swap(weak_count &r) // nothrow
    {
        sp_counted_base *tmp = r.pi_;
        r.pi_ = pi_;
        pi_ = tmp;
    }

    long use_count() const // nothrow
    {
        return pi_ != 0 ? pi_->use_count() : 0;
    }

    friend inline bool operator==(weak_count const &a, weak_count const &b) {
        return a.pi_ == b.pi_;
    }

    friend inline bool operator<(weak_count const &a, weak_count const &b) {
        return std::less<sp_counted_base *>()(a.pi_, b.pi_);
    }
};
CHECK_SIZEOF(boost::detail::weak_count, 0x4);

inline shared_count::shared_count(weak_count const &r) : pi_(r.pi_) {
    if (pi_ != 0) {
        pi_->add_ref_lock();
    } else {
        boost::throw_exception(boost::bad_weak_ptr());
    }
}

} // namespace detail

} // namespace boost

#endif
