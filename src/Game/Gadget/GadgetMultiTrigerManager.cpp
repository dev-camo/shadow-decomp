/* The switch counter GadgetMultiTrigerManager and its per-id records, TrigerCounter (class name
 * from RTTI, in the type names of its smart pointer's counter). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Gadget/GadgetMultiTrigerManager.h"
#include "Game/Gadget/GadgetSwitchManager.h"
#include "layout_check.h"

/* A count towards a target, kept per id by the switch counter (names inferred from the counter's
 * uses). */
class TrigerCounter {
  public:
    TrigerCounter(int target, int count)
        : m_count(count), m_target(target), m_initialCount(count) {}
    /* Declared: checked_delete<TrigerCounter> (USA 0x80165CF0) tests the pointer for null before
     * operator delete and is emitted out of line; with the implicit destructor the deleter calls
     * operator delete directly. */
    ~TrigerCounter() {}

    /* Puts the count back to its starting value (name inferred).
     * Matching workaround: an inline member, inferred from its call site. The manager's Reset calls
     * the out-of-line copies of the tree iterator's and the smart pointer's operator-> (USA
     * 0x80165E84 and 0x80165E7C) once per counter and uses the one result for both the load and the
     * store; written as an assignment there both operators are expanded (0x84 bytes instead of
     * 0x90). Revisit when the original member is identified. */
    void Reset() {
        m_count = m_initialCount;
    }

    /* 0x0 */ int m_count;
    /* 0x4 */ int m_target;
    /* 0x8 */ int m_initialCount;
};
CHECK_SIZEOF(TrigerCounter, 0xC);

GadgetMultiTrigerManager::GadgetMultiTrigerManager() : m_initialized(false) {}

GadgetMultiTrigerManager::~GadgetMultiTrigerManager() {}

void GadgetMultiTrigerManager::Initialize() {
    if (!m_initialized) {
        m_counters.clear();
        m_initialized = true;
    }
}

void GadgetMultiTrigerManager::Finalize() {
    if (m_initialized) {
        m_counters.clear();
        m_initialized = false;
    }
}

void GadgetMultiTrigerManager::Reset() {
    if (m_initialized) {
        for (CounterMap::iterator it = m_counters.begin(); it != m_counters.end(); it++) {
            it->second->Reset();
        }
    }
}

void GadgetMultiTrigerManager::AddCounter(u8 comunicationId, int target, int count) {
    boost::shared_ptr<TrigerCounter> counter(new TrigerCounter(target, count));

    std::pair<u8, boost::shared_ptr<TrigerCounter> > entry(comunicationId, counter);
    m_counters.insert(entry);
}

bool GadgetMultiTrigerManager::HasCounter(u8 comunicationId) const {
    CounterMap::const_iterator it = m_counters.find(comunicationId);

    return it != m_counters.end();
}

void GadgetMultiTrigerManager::AddCount(u8 comunicationId, int delta) {
    boost::shared_ptr<TrigerCounter> counter = GetCounter(comunicationId);

    counter->m_count += delta;
    if (counter->m_count >= counter->m_target) {
        SwitchManager::Instance()->SetState(comunicationId, 1);
    }
}

/* Matching workaround: stands in for a function that the linker removed. The copy of
 * ~shared_ptr<TrigerCounter> (USA (GUPE8P) 0x8016585C) stands between GetCounter, which does not
 * call it, and AddCount. The compiler puts an inline function's copy behind the first function that
 * calls it, and it generates a file's last function first, so there was a function here that called
 * the destructor. The PS2 release (SLUS-21261) has the copy at the same place (0x43D100), and its
 * AddCount (0x43D170) has the destructor expanded. The E3 2005 prototype (G9SJ8P) has the copy, too
 * (0x801AEA6C), and lacks the function. What else it did is not known. Revisit if a build that
 * keeps the function turns up. */
int UnkDeadStripped_8016585C(const boost::shared_ptr<TrigerCounter> &source) {
    boost::shared_ptr<TrigerCounter> counter(source);
    return counter->m_count;
}

boost::shared_ptr<TrigerCounter> GadgetMultiTrigerManager::GetCounter(u8 comunicationId) const {
    return m_counters.find(comunicationId)->second;
}
