#ifndef GAME_CSD_CSDMSUBJECTBASE_H
#define GAME_CSD_CSDMSUBJECTBASE_H

#include <cstddef>
#include <list>

namespace Chao {
namespace CSD {

/* What observers (csdmObserverBase.h) observe: a list of pointers to them, which it does not own.
 * The member names are inferred. */
template <class Observer, class Subject> class SubjectBase {
  public:
    SubjectBase() {}
    virtual ~SubjectBase() = 0;

    /* The object the observers are told about; a subject returns itself. */
    virtual Subject *GetSubject() {
        return NULL;
    }

    /* Calls a member function of every observer with subject. The function must not take its
     * observer out of the list, because the loop goes on from that observer's node. */
    void Notify(void (Observer::*event)(Subject *), Subject *subject) {
        typename std::list<Observer *>::iterator observer;

        for (observer = m_observers.begin(); observer != m_observers.end(); ++observer) {
            ((*observer)->*event)(subject);
        }
    }

    /* Ends the connection with an observer, on both sides. */
    void RemoveObserver(Observer *observer) {
        observer->RemoveSubject(GetSubject());
        m_observers.remove(observer);
    }

    /* Ends the connections with all observers, on both sides.
     * Matching workaround: an inferred member (name inferred), of which no copy is known.
     * csdmScene.cpp's .data holds a pointer to CObserverBase<CScene>::RemoveSubject (USA (GUPE8P)
     * 0x8055FD50) that nothing uses, and that function's copy (0x8036542C) stands before Notify's
     * (0x80365478). GC/2.7 gives that order only when a member of this template takes the
     * function's address; taken in a function of the scene file, the copy comes later. Revisit when
     * a release with a copy turns up. */
    void RemoveObservers() {
        Notify(&Observer::RemoveSubject, GetSubject());
        m_observers.clear();
    }

    size_t GetObserverCount() {
        return m_observers.size();
    }

  protected:
    /* 0x04 */ std::list<Observer *> m_observers;
};

template <class Observer, class Subject> SubjectBase<Observer, Subject>::~SubjectBase() {}

} // namespace CSD
} // namespace Chao

#endif
