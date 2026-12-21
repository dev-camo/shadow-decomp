#ifndef GAME_CHARACOLLIGENERAL_H
#define GAME_CHARACOLLIGENERAL_H

#include "Game/CharaColliBaseCharInfo.h"
#include "Game/RangeBase.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include <list>
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

/* CharaColliGeneral (class name from RTTI, with CharaColliBaseCharInfo and CharaColliBase as
 * bases): a collision object with any number of ranges. Its constructor (0x800C36D8) creates one
 * range for each entry of a description array; most slots pass their work on to every range in
 * turn. The creator fn_800C86A8 allocates 0x6C bytes for it (0x800C87C8). */
class CharaColliGeneral : public CharaColliBaseCharInfo {
  public:
    /* descs is an array of range descriptions that ends with an entry whose word at 0x4 is null;
     * the constructor passes each of the others to the range factory with position, rotation and
     * arg3, which it also stores at 0x58. arg0, arg1 and owner are passed on unchanged to
     * CharaColliBaseCharInfo's constructor (see CharaColliBody's constructor for their types). */
    CharaColliGeneral(const UnkRangeDesc_80037668 *descs, const Fn8040Vector3 &position,
                      const UnkRotation3 &rotation, int arg3, u16 arg0, u16 arg1,
                      boost::weak_ptr<CharInfo> owner);
    virtual ~CharaColliGeneral();

    virtual u16 UnkSlot0();
    virtual void UnkSlot1(u32 selector);
    virtual void UnkSlot2(u32 selector);
    virtual const Fn8040Vector3 *GetPosition();
    virtual const UnkRotation3 *UnkSlot4();
    virtual int UnkSlot7();
    virtual Range::RangeBase *UnkSlot8(int index) const;
    virtual Range::RangeBase *UnkSlot9(u32 selector) const;
    virtual int UnkSlot10(int arg0) const;
    virtual int UnkSlot11(u32 selector) const;
    virtual void SetPosition(const Fn8040Vector3 &position);
    virtual void SetRotation(const UnkRotation3 &rotation);
    virtual void UnkSlot15(const Fn8040Vector3 *vector);
    virtual void UnkSlot18(const UnkDebugColor_802E0E84 &color);
    virtual void UnkSlot19(boost::weak_ptr<CharaColliBase> owner);
    virtual void UnkSlot20(int arg0, int arg1);
    virtual void UnkSlot21(int arg0, u32 selector);
    virtual Range::RangeBase *UnkSlot22(const Sonicteam::System::Geometry::Line *segment,
                                        UnkProbeHitPart_8001E9E8 *info, UnkProbePredicate predicate,
                                        void *context);
    virtual Range::RangeBase *UnkSlot23(const Sonicteam::System::Geometry::Line *segment,
                                        UnkProbeHitPart_8001E9E8 *info, UnkProbePredicate predicate,
                                        void *context);
    virtual Range::RangeBase *UnkSlot24(const UnkSphere_80021C04 *sphere,
                                        UnkProbeHitPart_8001E9E8 *info, UnkProbePredicate predicate,
                                        void *context);
    virtual Range::RangeBase *UnkSlot25(const UnkSphere_80021C04 *sphere, Fn8040Vector3 *motion,
                                        UnkProbeHitPart_8001E9E8 *info, UnkProbePredicate predicate,
                                        void *context);
    virtual void UnkSlot26();
    virtual void UnkSlot27();
    virtual void UnkSlot29();
    virtual bool UnkSlot30(CharaColliBase *other, Range::RangeBase **range,
                           Range::RangeBase **otherRange, UnkProbeHit_8001E9BC **hit,
                           UnkProbeHit_8001E9BC **otherHit);
    virtual void UnkSlot31();
    virtual void UnkSlot32();
    virtual void UnkSlot33();

    /* 0x40 */ Fn8040Vector3 m_position; /* name inferred from GetPosition and SetPosition */
    /* 0x4C */ UnkRotation3 m_rotation;  /* name inferred from SetRotation */
    /* The constructor's arg3; UnkSlot7 returns it and UnkSlot33 passes it to each range's slot 18
     * after the position and the rotation. */
    /* 0x58 */ int field_0x58;
    /* The number of ranges in m_ranges, which UnkSlot0 returns (name inferred). */
    /* 0x5C */ u16 m_rangeCount;
    /* The ranges that the constructor creates, in the order of descs; the destructor deletes them
     * (name inferred). */
    /* 0x60 */ std::list<Range::RangeBase *> m_ranges;

  private:
    /* Reconstruction safeguard: the destructor deletes the ranges, so a memberwise copy would
     * delete them twice; the native copy and assignment are not recovered. */
    CharaColliGeneral(const CharaColliGeneral &);
    CharaColliGeneral &operator=(const CharaColliGeneral &);
};
CHECK_OFFSETOF(CharaColliGeneral, m_position, 0x40);
CHECK_OFFSETOF(CharaColliGeneral, m_rangeCount, 0x5C);
CHECK_OFFSETOF(CharaColliGeneral, m_ranges, 0x60);
CHECK_SIZEOF(CharaColliGeneral, 0x6C);

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

#endif
