#ifndef GAME_CSD_CSDRCOBJECT_H
#define GAME_CSD_CSDRCOBJECT_H

#include "Game/CSD/csdBase.h"

/* The library's reference-counting pointer (class name from the game's RTTI, which names
 * RCPtr<Chao::CSD::CTexList>::RCObject<Chao::CSD::CTexList> and others). This file stands in for
 * the original csdRCObject.h, the file name the game's RCPtr code passes to AllocObject: it has
 * only the members recovered code uses. They are defined in the class because their native copies
 * follow their first user; a member defined outside of it without `inline` emits its instances at
 * the end of the file. The destructor is defined below, with `inline`.
 *
 * What takes a release policy is a member template: the original image holds the holder's
 * constructor for one object type and policy several times (for CTexList and DeleteRelease at
 * 0x8004319C, 0x8035EE4C, 0x8036360C and 0x803642F4 in the USA release). Of the functions defined
 * in a class, GC/2.7 makes only the instances of member templates local, so the linker keeps each.
 *
 * The CBase base is inferred: the game's deleting destructor of RCPtr<unsigned char> (0x8003F224
 * in the USA release) frees the pointer through the current allocator's FreeObject, as CBase's
 * operator delete does. */
namespace Chao {
namespace CSD {

template <class T> class RCPtr : public CBase {
  public:
    /* Selects RELEASE_DELETE (an empty class passed by reference; name inferred). */
    class DeleteRelease {};

    /* Selects RELEASE_FREE: the object is a buffer from Alloc (name inferred). */
    class FreeRelease {};

    /* Selects RELEASE_FUNCTION: the function releases the object when the last pointer to it goes
     * away (class and member names inferred; the Xbox version has the constructors and the accessor
     * as functions of their own). */
    class FunctionRelease {
      public:
        typedef void (*Function)(T *);

        FunctionRelease(Function function) : m_function(function) {}
        FunctionRelease(const FunctionRelease &other) : m_function(other.m_function) {}

        Function GetFunction() const {
            return m_function;
        }

      private:
        /* 0x0 */ Function m_function;
    };

    RCPtr() : m_holder(NULL) {
        Assign(NULL);
    }
    /* Holds object, released with delete (the game's copy for CNode is 0x800425C0 in the USA
     * release; it passes the address of a local policy object). */
    RCPtr(T *object) : m_holder(NULL) {
        DeleteRelease release;
        Assign(object, release);
    }
    ~RCPtr();
    RCPtr &operator=(const RCPtr &other) {
        Assign(other);
        return *this;
    }

    /* The object, or null for a pointer that holds none. */
    T *Get() const {
        if (m_holder != NULL) {
            return m_holder->m_pObject;
        }
        return NULL;
    }
    T *operator->() const {
        if (m_holder != NULL) {
            return m_holder->m_pObject;
        }
        return NULL;
    }

    /* Pointers are equal when they share an object holder or hold the same object. The result is
     * an int: a bool result compiles to different code in RenderState::SetTexture. */
    int operator==(const RCPtr &other) const {
        if (m_holder != NULL && other.m_holder != NULL) {
            return m_holder->m_pObject == other.m_holder->m_pObject;
        }
        return m_holder == other.m_holder;
    }

    /* Signature and comparison inferred from fn_8036C8E0, which reads this pointer's object
     * first and keeps the result as a bool while it destroys the temporary it compared with.
     * Matching workaround: the conditional that returns true or false. With the same two locals
     * and `return object != otherObject;`, or with the comparison in a named bool, GC/2.7 keeps
     * both objects and compares them after the temporary's destructor (fn_8036C8E0 is then 400
     * bytes, the original 412); the conditional, like an if and else that return true and false,
     * gives the bool before the destructor call. Revisit when the form of the original operator
     * is known. */
    bool operator!=(const RCPtr &other) const {
        T *object = m_holder != NULL ? m_holder->m_pObject : NULL;
        T *otherObject = other.m_holder != NULL ? other.m_holder->m_pObject : NULL;

        return object != otherObject ? true : false;
    }

    /* Releases the held object and takes object, returning this pointer (names inferred; the
     * game's copy at 0x8035EC38 in the USA release returns its first argument). The object is
     * released with delete. */
    RCPtr &Reset(T *object) {
        DeleteRelease release;

        Assign(object, release);
        return *this;
    }

    /* Replaces the held object using the explicit release policy (name inferred). Unlike
     * Reset(T *), it returns nothing. */
    template <class Policy> void Reset(T *object, Policy release) {
        Assign(object, release);
    }

    /* How a holder releases its object when the last pointer to it goes away. The switch over
     * the holder's m_eDealloctor in RCPtr<CTexList>'s code has these five cases; the names are
     * inferred from what each does. */
    enum ReleaseMode {
        RELEASE_FREE = 0,     /* Free the object's memory */
        RELEASE_DELETE = 1,   /* delete the object */
        RELEASE_NONE = 2,     /* leave the object alone */
        RELEASE_FUNCTION = 3, /* call a function with the object */
        RELEASE_RELEASER = 4  /* run the holder's functor object */
    };

    /* Holds object, released as the policy selects. */
    template <class Policy> RCPtr(T *object, Policy release) : m_holder(NULL) {
        Assign(object, release);
    }

    /* The holder's name and CBase base come from RTTI. Member names are inferred except
     * m_eDealloctor, named by the library's error text. Native allocations pass csdRCObject.h
     * and line 410 for explicit policies or 428 for the no-policy path. The two CSD_NEW
     * expressions in Assign pass this file's own lines instead, also 18 apart: the original's
     * declarations above them are not recovered. */
    template <class U> class RCObject : public CBase {
      public:
        /* The native no-policy constructor leaves m_eDealloctor uninitialized. */
        explicit RCObject(U *object) : m_pObject(object), m_refCount(0), m_custom() {}

        template <class Policy>
        RCObject(U *object, Policy release)
            : m_pObject(object), m_refCount(0), m_custom(), m_eDealloctor(-1) {
            SetRelease(release);
        }

        /* Selects how the object is released (names inferred). */
        void SetRelease(DeleteRelease release) {
            m_custom.function = NULL;
            m_eDealloctor = RELEASE_DELETE;
        }
        void SetRelease(FreeRelease release) {
            m_custom.function = NULL;
            m_eDealloctor = RELEASE_FREE;
        }
        void SetRelease(FunctionRelease release) {
            m_custom.function = release.GetFunction();
            m_eDealloctor = RELEASE_FUNCTION;
        }

        /* Counts another pointer to the holder (name inferred). */
        void AddRef() {
            m_refCount++;
        }

        /* Drops one reference; the last one releases the object as selected and deletes the holder
         * (name inferred). */
        void ReleaseRef() {
            if (--m_refCount == 0) {
                if (m_pObject != NULL) {
                    switch (m_eDealloctor) {
                    case RELEASE_FREE:
                        if (m_pObject != NULL) {
                            Free(m_pObject);
                            m_pObject = NULL;
                        }
                        break;
                    case RELEASE_DELETE:
                        if (m_pObject != NULL) {
                            delete m_pObject;
                            m_pObject = NULL;
                        }
                        break;
                    case RELEASE_NONE:
                        break;
                    case RELEASE_FUNCTION:
                        m_custom.function(m_pObject);
                        m_custom.function = NULL;
                        break;
                    case RELEASE_RELEASER:
                        if (m_custom.releaser != NULL) {
                            m_custom.releaser->Release(m_pObject);
                        }
                        if (m_custom.releaser != NULL) {
                            delete m_custom.releaser;
                            m_custom.releaser = NULL;
                        }
                        break;
                    default:
                        PrintFatalError("Not inititalized m_eDealloctor\n");
                        break;
                    }
                }
                delete this;
            }
        }

        /* Name and nesting come from the native type-name pool. Association with the holder's
         * +0x0C pointer and CBase inheritance are inferred from that pool's ordering. */
        class CFunctorBase : public CBase {
          public:
            virtual void Release(U *object) = 0; /* Operation name and signature inferred. */
            virtual ~CFunctorBase() {}
        };

        /* 0x0 */ U *m_pObject;
        /* The vptr is at 0x4: the members before the first virtual function come first. */
        virtual ~RCObject() {}
        /* 0x8 */ int m_refCount;
        /* 0xC */ union ReleaseTarget {
            ReleaseTarget() : function(NULL) {}
            void (*function)(U *);
            CFunctorBase *releaser;
        } m_custom;
        /* 0x10 */ int m_eDealloctor;
    };

    /* Shares the other pointer's holder, taking a counted reference (the game's copy constructor
     * of RCPtr<CTexList>, 0x80042270 in the USA release, clears the holder and then takes the
     * reference). */
    RCPtr(const RCPtr &other) : m_holder(NULL) {
        Assign(other);
    }

    /* The held object. Dereferencing a pointer that holds none reports an error and never
     * returns (the text is the library's; name inferred). */
    T &operator*() const {
        if (m_holder != NULL) {
            return *m_holder->m_pObject;
        }
        for (;;) {
            PrintError("CSD Error:Reference to NULL\n");
        }
    }

  private:
    /* Replaces this reference with the source handle's holder (name and signature inferred).
     * When both holders exist, equal held objects leave this handle unchanged. */
    void Assign(const RCPtr &other) {
        RCObject<T> *holder = m_holder;

        if (holder != NULL) {
            if (other.m_holder != NULL && holder->m_pObject == other.m_holder->m_pObject) {
                return;
            }
            holder->ReleaseRef();
            m_holder = NULL;
        }

        /* Read the source holder again after handling the old reference. */
        if (other.m_holder != NULL) {
            m_holder = other.m_holder;
            m_holder->AddRef();
        }
    }

    /* Replaces the held object by object, to be released as release selects (name inferred).
     * Called by Reset and by the constructors that take a release policy. Each policy gets its own
     * instance, as the original's separate copies of this code show. */
    template <class Policy> void Assign(T *object, const Policy &release) {
        RCObject<T> *holder = m_holder;

        if (holder != NULL) {
            if (holder->m_pObject == object) {
                return;
            }
            holder->ReleaseRef();
            m_holder = NULL;
        }

        if (object != NULL) {
            m_holder = CSD_NEW RCObject<T>(object, release);
            m_holder->AddRef();
        }
    }

    /* No-policy assignment used by the default constructor with a null object. */
    void Assign(T *object) {
        RCObject<T> *holder = m_holder;

        if (holder != NULL) {
            if (holder->m_pObject == object) {
                return;
            }
            holder->ReleaseRef();
            m_holder = NULL;
        }

        if (object != NULL) {
            m_holder = CSD_NEW RCObject<T>(object);
            m_holder->AddRef();
        }
    }

    /* 0x0 */ RCObject<T> *m_holder;
};

template <class T> inline RCPtr<T>::~RCPtr() {
    RCObject<T> *holder = m_holder;

    if (holder != NULL) {
        holder->ReleaseRef();
        m_holder = NULL;
    }
}

} // namespace CSD
} // namespace Chao

#endif
