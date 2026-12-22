#ifndef GAME_CSD_CSDMOBSERVERBASE_H
#define GAME_CSD_CSDMOBSERVERBASE_H

#include <list>

namespace Chao {
namespace CSD {

/* The part of an observer that knows the objects it observes, its subjects, which it does not own.
 * That this and SubjectBase are templates is inferred from the game, too: a scene and a node have
 * observers whose functions are the same but for the types, and the Xbox version has them among
 * its template instances. The member names are inferred. */
template <class Subject> class CObserverBase {
  public:
    CObserverBase() {}
    virtual ~CObserverBase() = 0;

    /* Forgets a subject that removes this observer. */
    void RemoveSubject(Subject *subject) {
        m_subjects.remove(subject);
    }

    /* Forgets a subject that is being destroyed (the subjects' destructors report it). */
    void OnSubjectDestroyed(Subject *subject) {
        m_subjects.remove(subject);
    }

  protected:
    /* 0x04 */ std::list<Subject *> m_subjects;
};

template <class Subject> CObserverBase<Subject>::~CObserverBase() {}

} // namespace CSD
} // namespace Chao

#endif
