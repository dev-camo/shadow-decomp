/* The switch counter UnkSwitchCounter_801660A0 (placeholder name) and its per-id records,
 * TrigerCounter (class name from RTTI, in the type names of its smart pointer's counter). File name
 * unknown. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/UnkSwitchCounter_801660A0.h"
#include "Game/UnkManager_800CB69C.h"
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
     * Matching workaround: an inline member, inferred from its call site. fn_80165D4C calls the
     * out-of-line copies of the tree iterator's and the smart pointer's operator-> (USA 0x80165E84
     * and 0x80165E7C) once per counter and uses the one result for both the load and the store;
     * written as an assignment in fn_80165D4C both operators are expanded (0x84 bytes instead of
     * 0x90). Revisit when the original member is identified. */
    void Reset() {
        m_count = m_initialCount;
    }

    /* 0x0 */ int m_count;
    /* 0x4 */ int m_target;
    /* 0x8 */ int m_initialCount;
};
CHECK_SIZEOF(TrigerCounter, 0xC);

UnkSwitchCounter_801660A0::UnkSwitchCounter_801660A0() : field_0x10(0) {}

UnkSwitchCounter_801660A0::~UnkSwitchCounter_801660A0() {}

void UnkSwitchCounter_801660A0::fn_80165F3C() {
    if (field_0x10 == 0) {
        m_counters.clear();
        field_0x10 = 1;
    }
}

void UnkSwitchCounter_801660A0::fn_80165EFC() {
    if (field_0x10 != 0) {
        m_counters.clear();
        field_0x10 = 0;
    }
}

void UnkSwitchCounter_801660A0::fn_80165D4C() {
    if (field_0x10 != 0) {
        for (CounterMap::iterator it = m_counters.begin(); it != m_counters.end(); it++) {
            it->second->Reset();
        }
    }
}

void UnkSwitchCounter_801660A0::fn_80165A08(u8 id, int target, int count) {
    boost::shared_ptr<TrigerCounter> counter(new TrigerCounter(target, count));

    m_counters.insert(std::pair<u8, boost::shared_ptr<TrigerCounter> >(id, counter));
}

bool UnkSwitchCounter_801660A0::fn_80165944(u8 id) const {
    CounterMap::const_iterator it = m_counters.find(id);

    return it != m_counters.end();
}

void UnkSwitchCounter_801660A0::fn_801658AC(u8 id, int delta) {
    boost::shared_ptr<TrigerCounter> counter = fn_80165770(id);

    counter->m_count += delta;
    if (counter->m_count >= counter->m_target) {
        fn_801690D0(UnkManager_800CB69C::Instance(), id, 1);
    }
}

boost::shared_ptr<TrigerCounter> UnkSwitchCounter_801660A0::fn_80165770(u8 id) const {
    return m_counters.find(id)->second;
}
