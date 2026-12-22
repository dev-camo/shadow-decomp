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
