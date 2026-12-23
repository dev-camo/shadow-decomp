#ifndef GAME_GADGETPARTICLECTRL_H
#define GAME_GADGETPARTICLECTRL_H

#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"
#include <vector>

struct RpClump;
struct RwFrame;
struct UnkModelPart_8015FA78;

namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect

namespace GadgetParticle {

/* One particle emitter of a gadget model: an atomic whose geometry carries the ATTR_PTCL user data
 * (the record's name is a placeholder). The North American Xbox release prints the first four
 * members as "Category:%d ID:%d Flag:%d Num:%d" (0x17FA40). */
struct UnkParticleEntry {
    UnkParticleEntry() : category(-1), id(-1), flag(-1), num(0), frame(0) {}
    ~UnkParticleEntry() {}

    /* Deactivates the effect element, when it is still alive, and drops it (behaviour from its
     * body; the name is a placeholder). */
    void fn_80166D90();
    /* Asks the effect element, when it is still alive, to stop, and drops it (behaviour from its
     * body; the name is a placeholder). */
    void fn_80166EE8();

    /* 0x00 */ int category; /* ATTR_PTCL.PTCLCATEGORY: 0 or 1 selects the effect factory */
    /* 0x04 */ int id;       /* ATTR_PTCL.PTCLID */
    /* 0x08 */ int flag;     /* ATTR_PTCL.PTCLFLAG; bit 1 set: keep the atomic visible */
    /* 0x0C */ int num;      /* ATTR_ID.ATTR_ID: the number that the functions below compare */
    /* 0x10 */ RwFrame *frame;
    /* 0x14 */ Matrix34 matrix; /* the frame's matrix, transposed to rows */
    /* 0x44 */ boost::weak_ptr<Effect::System::EffectElement> element;
};
CHECK_SIZEOF(UnkParticleEntry, 0x4C);

/* The 0x10-byte object that fn_80166AF4 creates for gadgets such as BDTrue and CityLaser: the
 * gadget keeps it alive through a shared pointer, passes a weak pointer to it to the model's part
 * callback and gives it the update's time step. It keeps the model's particle emitters. */
class GadgetParticleCtrl {
  public:
    /* Collects an entry for each atomic of clump that has particle user data; clump may be
     * null. */
    GadgetParticleCtrl(RpClump *clump);
    /* Deactivates every entry's effect (fn_80166D90) and clears the entries. */
    virtual ~GadgetParticleCtrl();

    /* The functions below act on every entry when num is -1, otherwise on the entries with that
     * number. The North American Xbox release names Play, PlayRef, PlayExternal and PlayRefExternal
     * in messages of the functions at 0x17FA40, 0x17FCD0, 0x17FF30 and 0x1801A0; the other names
     * are placeholders. The behaviour is from the bodies, the purposes from the gadgets that call
     * them where stated. / */

    /* Clears (fn_80166B70) or sets (fn_80166C70) ELEMENT_FLAG_8 on every entry's live effect. The
     * BASwitch gadget calls fn_80166B70 for the part it shows and fn_80166C70 for the part it
     * hides. */
    void fn_80166B70();
    void fn_80166C70();
    /* Deactivates every entry's effect and clears the entries. The DOOR gadget calls it when a key
     * door unlocks. */
    void fn_80166D14();
    /* Deactivates the effects of the entries with the number num (no -1 wildcard). */
    void fn_80166E20(int num);
    /* Stops the effects of the entries with the number num (no -1 wildcard). The CityBombBig
     * gadget calls it with 1 when it starts its countdown. */
    void fn_80166E84(int num);
    /* Stops every entry's effect. */
    void fn_80166F88();
    /* Collects entries from the atomics of clump, as the constructor does; clump must not be
     * null. */
    void fn_80166FDC(RpClump *clump);
    /* For the selected entries with PTCLFLAG bit 0 set and no live effect: creates the effect by
     * category (0: fn_80168C48, 1: fn_8015D7DC; other categories create none) at the origin facing
     * -z, gives it the entry's stored matrix and sets PTCLFLAG bit 2, which fn_8016761C follows. */
    void PlayRefExternal(int num);
    /* As PlayRefExternal, without setting bit 2. GravityChangeZone calls it with -1 once the model
     * is set up. */
    void PlayExternal(int num);
    /* As PlayRefExternal, for the selected entries whatever their bit 0. */
    void PlayRef(int num);
    /* For the selected entries with PTCLFLAG bit 0 clear: creates an effect as PlayRefExternal does
     * but keeps no reference to it, and gives it the frame's current matrix (the entry's frame is
     * used unchecked). FallBuildingHolder calls it with -1. */
    void Play(int num);
    /* Gives each live effect of an entry with PTCLFLAG bit 2 set its frame's current matrix. dt is
     * unused. */
    void fn_8016761C(float dt);

    /* 0x04 */ std::vector<UnkParticleEntry> m_entries;
};

} // namespace GadgetParticle

CHECK_SIZEOF(GadgetParticle::GadgetParticleCtrl, 0x10);

/* A weak pointer to GadgetParticle::GadgetParticleCtrl wrapped in a class of its own, with a
 * placeholder name. The constructor at 0x800CC6C8 and the destructor at 0x800CC62C call the
 * weak_ptr constructor (fn_800CC6F8) and destructor (fn_800CC678) on the same address, which a
 * bare weak_ptr local does not do: it compiles to inline stores and a weak_count destructor at
 * offset 4. */
struct UnkWeakHolder_800CC6C8 {
    /* 0x0 */ boost::weak_ptr<GadgetParticle::GadgetParticleCtrl> ptr;
};
CHECK_SIZEOF(UnkWeakHolder_800CC6C8, 0x8);

extern "C" boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> fn_80166AF4(void);
/* Allocates a GadgetParticle::GadgetParticleCtrl, constructs it with clump (fn_8016780C) and
 * returns it in a shared pointer (behaviour inferred from its body). */
extern "C" boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> fn_8016690C(RpClump *clump);
/* The part callback that gadgets pass to GadgetModelInfo::fn_8015FA78 together with an
 * UnkWeakHolder_800CC6C8 as the user data (behaviour inferred). */
extern "C" UnkModelPart_8015FA78 *fn_80169D00(UnkModelPart_8015FA78 *part, void *userData);
/* Returns whether the word at 0x8 of UnkManager_80074470 is 4 (behaviour from its body; what the
 * object and the value 4 are is unknown). The EGG_BALLOON gadget counts its fire time and shot
 * timer down only while it returns false. */
extern "C" bool fn_80169CD0(void);

#endif
