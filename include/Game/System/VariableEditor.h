#ifndef GAME_SYSTEM_VARIABLEEDITOR_H
#define GAME_SYSTEM_VARIABLEEDITOR_H

/* The game's debug editor for tuned values: a file registers a value under a name, with its limits
 * and the size of a step.
 *
 * The linker removed the editor from the released game. All that is left of it is in
 * TVehicleCarMove.cpp: the type names of VariableBasic<float> and its bases (USA (GUPE8P)
 * 0x804CE738), their lists of base classes and the space of a virtual table. The E3 2005 prototype
 * (G9SJ8P) has the editor complete, so the classes here follow its code, and the addresses below
 * are the prototype's. The class names are original (RTTI); the names of the functions and members
 * are inferred from what they do.
 *
 * Two things are known from the released game:
 * - The callback is a pointer to a function in the prototype. It has become a boost::function,
 *   because the messages of an empty boost::function follow the type names (0x804CE7D0).
 * - VariableBasic's members are defined outside the class. Members defined in the class would put
 *   the type names in front of the car's last two (0x804CE6E0). */
#include <string>
#include "boost/function.hpp"
#include "layout_check.h"

namespace Sonicteam {
namespace Gindows {

/* A node in the tree of windows and their contents (0x80343BBC). */
class Object {
  public:
    Object();
    virtual ~Object();

  private:
    /* 0x4 */ Object *m_parent;
    /* 0x8 */ Object *m_firstChild;
    /* 0xC */ Object *m_nextSibling;
};
CHECK_SIZEOF(Object, 0x10);

namespace Utility {
namespace VariableEditor {

class VariableGroup;
/* What the functions that draw a line get: a canvas and the line's rectangle (placeholder name). */
struct UnkDrawArgs_80347B54;

/* A line of the editor (0x80347CD8; virtual table 0x804732FC). */
class Variable : public Object {
  public:
    Variable();
    virtual ~Variable();
    /* Change the value by a number of steps. */
    virtual void Increase(float steps);
    virtual void Decrease(float steps);
    /* Does nothing (0x80347BC8). */
    virtual void UnkSlot0x14();
    virtual void DrawType(const UnkDrawArgs_80347B54 &args) = 0;
    virtual void DrawName(const UnkDrawArgs_80347B54 &args);
    virtual void DrawValue(const UnkDrawArgs_80347B54 &args);
    /* Returns 0 (0x8003B390; what it stands for is unknown). */
    virtual int UnkSlot0x24();

    void SetName(const char *name);

  private:
    /* 0x10 */ VariableGroup *m_group;
    /* 0x14 */ std::string m_name;
    /* 0x20 */ bool field_0x20;
};
CHECK_SIZEOF(Variable, 0x24);

/* A line that opens a list of further lines (0x803474C0). */
class VariableGroup : public Variable {
  public:
    explicit VariableGroup(const char *name);
    virtual ~VariableGroup();
    virtual void DrawType(const UnkDrawArgs_80347B54 &args);

    /* Appends the variable and makes this group its parent (0x80347318). */
    void Add(Variable *variable);

  private:
    /* The list of the variables (type unknown). */
    /* 0x24 */ void *field_0x24[3];
};
CHECK_SIZEOF(VariableGroup, 0x30);

/* A number and its limits (for float, the constructor is at 0x800720F4, the destructor at
 * 0x8007220C, Increase at 0x80072264, Decrease at 0x800722C4 and Clamp at 0x80072324). */
template <class T> class VariableBasic : public Variable {
  public:
    typedef boost::function1<void, T> Callback;

    /* Without a pointer to a value, the variable has one of its own. The callback gets each new
     * value. */
    VariableBasic(const char *name, T *value, T minimum, T maximum, T step,
                  const Callback &callback = Callback());
    virtual ~VariableBasic();
    virtual void Increase(float steps);
    virtual void Decrease(float steps);
    virtual void DrawType(const UnkDrawArgs_80347B54 &args);
    virtual void DrawValue(const UnkDrawArgs_80347B54 &args);

  private:
    void Clamp();

    /* 0x24 */ Callback m_callback;
    /* 0x30 */ T *m_value;
    /* 0x34 */ T m_ownValue;
    /* 0x38 */ T m_minimum;
    /* 0x3C */ T m_maximum;
    /* 0x40 */ T m_step;
};
CHECK_SIZEOF(VariableBasic<float>, 0x44);

template <class T>
VariableBasic<T>::VariableBasic(const char *name, T *value, T minimum, T maximum, T step,
                                const Callback &callback)
    : m_callback(callback), m_ownValue(0), m_minimum(minimum), m_maximum(maximum), m_step(step) {
    SetName(name);
    m_value = value ? value : &m_ownValue;
}

template <class T> VariableBasic<T>::~VariableBasic() {}

template <class T> void VariableBasic<T>::Increase(float steps) {
    *m_value += m_step * steps;
    Clamp();
    if (!m_callback.empty()) {
        m_callback(*m_value);
    }
}

template <class T> void VariableBasic<T>::Decrease(float steps) {
    *m_value -= m_step * steps;
    Clamp();
    if (!m_callback.empty()) {
        m_callback(*m_value);
    }
}

template <class T> void VariableBasic<T>::Clamp() {
    if (*m_value < m_minimum) {
        *m_value = m_minimum;
    }
    if (*m_value > m_maximum) {
        *m_value = m_maximum;
    }
}

/* The editor's own file defines these for each type ("Sng" and "%f" for float: 0x80347868,
 * 0x803477F0). */
template <> void VariableBasic<float>::DrawType(const UnkDrawArgs_80347B54 &args);
template <> void VariableBasic<float>::DrawValue(const UnkDrawArgs_80347B54 &args);

} // namespace VariableEditor
} // namespace Utility
} // namespace Gindows
} // namespace Sonicteam

#endif
