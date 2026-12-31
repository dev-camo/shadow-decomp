#ifndef GAME_SYSTEM_CALLBACK_H
#define GAME_SYSTEM_CALLBACK_H

#include "boost/function.hpp"

/* Two class templates for a callback that the user of an object can set. Each holds one
 * boost::function1 and calls it only when it is set.
 *
 * The names are inferred: no release names them. That they are templates follows from the copies of
 * their functions, which exist for each type of argument with the same code. That they are two
 * follows from the callbacks with an AttackCallbackParam: USA (GUPE8P) has their assignment twice
 * (0x80054E28 and 0x800786CC), and the linker keeps only one copy of the same function. The
 * function1 is a member and not a base class, since their destructors pass -1 to its destructor.
 *
 * A file that uses std::list or std::vector includes those before this header: the compiler emits
 * the members of class templates in the order in which the templates are defined, and the original
 * has function1's call operator behind the members of the containers (GadgetCharCollision.h). */

/* The callback with the test IsEmpty, for example CharCommandUnit's handler and the callbacks of
 * GadgetCharCollision. */
template <class R, class Arg> class CallbackSlot {
  public:
    typedef boost::function1<R, Arg> Function;

    CallbackSlot() {}
    ~CallbackSlot() {}

    CallbackSlot &operator=(const Function &function) {
        m_function = function;
        return *this;
    }

    void Clear() {
        m_function.clear();
    }

    bool IsEmpty() const {
        return m_function.empty();
    }

    /* Returns R() when no function is set. */
    R operator()(Arg arg) {
        if (m_function.empty()) {
            return R();
        }
        return m_function(arg);
    }

    /* 0x0 */ Function m_function;
};

/* The callback with the test IsValid, for example the event callbacks of Player::PlayerBase. */
template <class R, class Arg> class CallbackHolder {
  public:
    typedef boost::function1<R, Arg> Function;

    CallbackHolder() {}
    ~CallbackHolder() {}

    CallbackHolder &operator=(const Function &function) {
        m_function = function;
        return *this;
    }

    CallbackHolder &Clear() {
        m_function.clear();
        return *this;
    }

    bool IsValid() const {
        return !m_function.empty();
    }

    operator bool() const {
        return IsValid();
    }

    /* Returns R() when no function is set. */
    R operator()(Arg arg) {
        if (m_function.empty()) {
            return R();
        }
        return m_function(arg);
    }

    /* 0x0 */ Function m_function;
};

#endif
