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
struct GadgetModelPart;

namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect

namespace GadgetParticle {

/* The values of ATTR_PTCL.PTCLCATEGORY: the file that has the effect (names inferred). In the
 * gadget models on the USA disc (GUPE8P) 1337 emitters have the first value and 8 the second. */
enum {
    CATEGORY_STAGE = 0, /* the stage's own effects (PlayStageEffect) */
    CATEGORY_COMMON = 1 /* common/CommonEffect.one (PlayCommonEffect) */
};

/* The bits of ATTR_PTCL.PTCLFLAG (names inferred). The models on that disc set the first two
 * only. */
enum {
    EMITTER_EXTERNAL = 0x1,     /* played by PlayExternal and PlayRefExternal, not by Play */
    EMITTER_VISIBLE = 0x2,      /* the atomic stays visible */
    EMITTER_FOLLOWS_FRAME = 0x4 /* set by PlayRef and PlayRefExternal, for Update */
};

/* One particle emitter of a gadget model: an atomic whose geometry carries the ATTR_PTCL user data
 * (name inferred). The North American Xbox release prints the first four members as
 * "Category:%d ID:%d Flag:%d Num:%d" (0x17FA40). */
struct ParticleEmitter {
    ParticleEmitter() : category(-1), id(-1), flag(-1), num(0), frame(0) {}
    ~ParticleEmitter() {}

    /* Deactivates the effect, when it is still alive, and drops it (name inferred). */
    void Deactivate();
    /* Asks the effect, when it is still alive, to stop, and drops it (name inferred). */
    void Stop();

    /* 0x00 */ int category; /* ATTR_PTCL.PTCLCATEGORY */
    /* 0x04 */ int id;       /* ATTR_PTCL.PTCLID: the number of the effect in its file */
    /* 0x08 */ int flag;     /* ATTR_PTCL.PTCLFLAG */
    /* 0x0C */ int num;      /* ATTR_ID.ATTR_ID: the number that the gadgets pass */
    /* 0x10 */ RwFrame *frame;
    /* 0x14 */ Matrix34 matrix; /* the frame's matrix, transposed to rows */
    /* 0x44 */ boost::weak_ptr<Effect::System::EffectElement> element;
};
CHECK_SIZEOF(ParticleEmitter, 0x4C);

/* The particle effects of a gadget model. A gadget creates the object with
 * CreateGadgetParticleCtrl, has every part of its model add its clump (AddPartToParticleCtrl),
 * plays the effects by the numbers of the emitters and passes it the time step of each update. An
 * emitter keeps the effect that PlayRef, PlayExternal or PlayRefExternal starts for it. Show, Hide,
 * Clear, Deactivate, Stop, Update and the destructor act on these effects only; an effect that Play
 * starts is left to itself. */
class GadgetParticleCtrl {
  public:
    /* Collects the emitters of clump; clump may be null. */
    GadgetParticleCtrl(RpClump *clump);
    /* Deactivates the kept effects and clears the emitters. */
    virtual ~GadgetParticleCtrl();

    /* The North American Xbox release names Play, PlayRef, PlayExternal and PlayRefExternal in
     * messages of the functions at 0x17FA40, 0x17FCD0, 0x17FF30 and 0x1801A0; the other names are
     * inferred. */

    /* Show or hide the kept effects (ELEMENT_HIDDEN). The BASwitch gadget calls Show for the part
     * it shows and Hide for the part it hides. */
    void Show();
    void Hide();
    /* Deactivates the kept effects and clears the emitters. The DOOR gadget calls it when a key
     * door unlocks. */
    void Clear();
    /* Deactivates the effects of the emitters with the number num (-1 does not stand for all). */
    void Deactivate(int num);
    /* Stops the effects of the emitters with the number num (-1 does not stand for all). The
     * CityBombBig gadget calls it with 1 when it starts its countdown. */
    void Stop(int num);
    /* Stops the kept effects. */
    void Stop();
    /* Collects the emitters of clump, as the constructor does; clump must not be null. */
    void AddClump(RpClump *clump);

    /* The next four functions play the effects of all emitters when num is -1, otherwise those of
     * the emitters with that number. They create the effect by the emitter's category (none for a
     * value other than the two above) at the origin, facing -z, and then give it a matrix. */

    /* For the emitters with EMITTER_EXTERNAL that have no live effect: keeps the effect, gives it
     * the emitter's stored matrix and sets EMITTER_FOLLOWS_FRAME. */
    void PlayRefExternal(int num);
    /* As PlayRefExternal, without setting EMITTER_FOLLOWS_FRAME. GravityChangeZone calls it with -1
     * once the model is set up. */
    void PlayExternal(int num);
    /* As PlayRefExternal, for emitters with and without EMITTER_EXTERNAL. */
    void PlayRef(int num);
    /* For the emitters without EMITTER_EXTERNAL: does not keep the effect and gives it the frame's
     * current matrix (the emitter's frame is used unchecked). FallBuildingHolder calls it with
     * -1. */
    void Play(int num);
    /* Gives each live effect of an emitter with EMITTER_FOLLOWS_FRAME the current matrix of the
     * emitter's frame. dt is unused. */
    void Update(float dt);

    /* 0x04 */ std::vector<ParticleEmitter> m_emitters;
};

} // namespace GadgetParticle

CHECK_SIZEOF(GadgetParticle::GadgetParticleCtrl, 0x10);

/* The user data of AddPartToParticleCtrl: a weak pointer in a class of its own (name inferred). The
 * constructor at 0x800CC6C8 and the destructor at 0x800CC62C call the constructor (0x800CC6F8) and
 * the destructor (0x800CC678) of the weak_ptr on the same address, which a bare weak_ptr local does
 * not do: it compiles to inline stores and a weak_count destructor at offset 4. */
struct WeakGadgetParticleCtrl {
    /* 0x0 */ boost::weak_ptr<GadgetParticle::GadgetParticleCtrl> ptr;
};
CHECK_SIZEOF(WeakGadgetParticleCtrl, 0x8);

/* Create a GadgetParticle::GadgetParticleCtrl without emitters, or with those of clump (names
 * inferred). The pointer is null when the allocation fails. */
boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> CreateGadgetParticleCtrl();
boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> CreateGadgetParticleCtrl(RpClump *clump);
/* The part callback with which a gadget gives the clumps of its model to a GadgetParticleCtrl
 * (GadgetModelInfo::ForAllParts): userData is a WeakGadgetParticleCtrl (name inferred). It does
 * nothing for a null userData or when the GadgetParticleCtrl is gone, and returns part, so that
 * every part is visited. */
GadgetModelPart *AddPartToParticleCtrl(GadgetModelPart *part, void *userData);
/* Returns whether the running stage action is StageAction::Event (behaviour from its body). The
 * EGG_BALLOON gadget counts its fire time and shot timer down only while it returns false. */
extern "C" bool fn_80169CD0(void);

#endif
