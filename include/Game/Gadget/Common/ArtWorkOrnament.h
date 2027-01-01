#ifndef GAME_GADGET_COMMON_ARTWORKORNAMENT_H
#define GAME_GADGET_COMMON_ARTWORKORNAMENT_H

#include "Game/Gadget/Gadget.h"
#include "Game/Sound/AudioLoopHandle.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

class GadgetCharInfo;
class GadgetModelInfo;
namespace GadgetParticle {
class GadgetParticleCtrl;
}
namespace GadgetBuilder {
class CrashInfoCtrl;
struct GadgetData;
} // namespace GadgetBuilder

namespace ArtWork {
/* Grouping and type name inferred from the 16-byte owner copy; field names follow its labels. */
struct OrnamentParams {
    OrnamentParams() : model(0), scaleX(1.0f), scaleY(1.0f), scaleZ(1.0f) {}
    /* 0x00 */ int model;
    /* 0x04 */ float scaleX;
    /* 0x08 */ float scaleY;
    /* 0x0C */ float scaleZ;
};
CHECK_SIZEOF(OrnamentParams, 0x10);

/* ArtWork::Ornament (class name from RTTI; the "ART WORK" and "ART WORK ZONE" gadgets, with the
 * model files ARTISTWORK.BIN and ARTWORKZONE.BIN): an ornament that nothing breaks. It shows the
 * model named by the crash info with the id of its "model" parameter, with that model's motion,
 * collision, effects and loop sound as far as the file has them. When the file has no crash info
 * with that id, the constructor calls Gadget::MarkError and Gadget::Deactivate and finishes the
 * task (behaviour inferred). Method and member names are inferred. */
class Ornament : public Gadget {
  public:
    /* The values of m_state (names inferred). */
    enum State {
        STATE_START = 0, /* after a read of the owner, until the next update */
        STATE_ACTIVE = 1,
        STATE_UNUSED_2 = 2 /* nothing stores it */
    };

    static const char *s_name;

    Ornament(Task *parent, SetAdapter *owner, const char *fileName);
    virtual ~Ornament();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Create the gadget under the Gadget root for the "ART WORK" and "ART WORK ZONE" descriptors
     * (names inferred). */
    static void Create(SetAdapter *owner);
    static void CreateZone(SetAdapter *owner);
    /* Request ARTISTWORK.BIN and ARTWORKZONE.BIN (names inferred). */
    static void Initialize();
    static void InitializeZone();
    /* The descriptors' unload hooks; do nothing (names inferred). */
    static void Finalize();
    static void FinalizeZone();

    /* Copies the owner's position, rotation and parameters and returns to STATE_START (name
     * inferred). */
    void ReadOwner(SetAdapter *owner);
    /* When the model pointer is non-null, places the model at the character info, turned by the
     * character info's rotation about the y, x and z axes in that order and scaled by the
     * parameters (name inferred). */
    void UpdateModelMatrix();

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetBuilder::CrashInfoCtrl> m_crashInfo;
    /* 0x48 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* The model parameter m_crashInfo was loaded for (inferred from the same member of BreakWall,
     * SecurityLaser and PopFooting, which compare it with the model parameter on reset); this class
     * only writes it. */
    /* 0x50 */ int m_loadedModelIndex;
    /* 0x54 */ OrnamentParams m_params;
    /* 0x64 */ GadgetBuilder::GadgetData *m_gadgetData;
    /* 0x68 */ State m_state;
    /* 0x6C */ AudioLoopHandle m_sound;
    /* The model has a motion with its name. Only the constructor sets or clears it. */
    /* 0x88 */ bool m_hasMotion;
};
/* This layout uses 7 bytes of tail padding from Task's 8-byte alignment. */
CHECK_SIZEOF_GC(Ornament, 0x90);
CHECK_SIZEOF_PS2(Ornament, 0xB0);
} // namespace ArtWork

#endif
