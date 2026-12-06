#ifndef GAME_DIABLONDESIREBASE_H
#define GAME_DIABLONDESIREBASE_H

#include "Game/Diablon.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Boss {
namespace Desire {

/* Boss::Desire::DesireBase (class name from RTTI, with no bases): base class for boss AI desires.
 * Constructor 0x80329640 initializes field_0x4, m_name, m_id, and sets m_value to 0.0f. Method
 * and member names are inferred. */
class DesireBase {
  public:
    DesireBase(const char *name, s32 id);
    virtual ~DesireBase();
    virtual void Update(float dt);
    virtual void OnSelect();

    /* Matching workaround: this inline member stands in for an unknown original accessor on
     * DesireBase (or Diablon::m_params) that leaves boost::shared_ptr<Diablon>::operator-> out of
     * line in Boss::Diablon::Desire::Move::Update (same MWCC statement-argument rule as
     * CharInfo::SetField0x5C). Revisit when the original accessor is identified. */
    void AddValue(float delta) {
        m_value += delta;
    }

    /* 0x04 */ UnkBitFlags_80014E04 field_0x4;
    /* 0x08 */ const char *m_name;
    /* 0x0C */ s32 m_id;
    /* 0x10 */ float m_value;

  private:
    DesireBase(const DesireBase &);
    DesireBase &operator=(const DesireBase &);
};
CHECK_SIZEOF(Boss::Desire::DesireBase, 0x14);

} // namespace Desire

namespace Diablon {
namespace Desire {

/* Boss::Diablon::Desire::DiablonDesireBase (class name from RTTI, with Boss::Desire::DesireBase
 * as its only base): adds the Diablon shared pointer. Constructor 0x802D5EC8, destructor
 * 0x802D5E60, OnSelect 0x802D5E5C (empty). Method and member names are inferred. */
class DiablonDesireBase : public Boss::Desire::DesireBase {
  public:
    DiablonDesireBase(const boost::shared_ptr<Diablon> &diablon, const char *name, s32 id);
    virtual ~DiablonDesireBase();
    virtual void OnSelect();

    /* 0x14 */ boost::shared_ptr<Diablon> m_diablon;

  private:
    DiablonDesireBase(const DiablonDesireBase &);
    DiablonDesireBase &operator=(const DiablonDesireBase &);
};
CHECK_SIZEOF(Boss::Diablon::Desire::DiablonDesireBase, 0x1C);

} // namespace Desire
} // namespace Diablon
} // namespace Boss

#endif
