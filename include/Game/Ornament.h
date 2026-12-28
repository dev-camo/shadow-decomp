#ifndef GAME_ORNAMENT_H
#define GAME_ORNAMENT_H

#include "Game/Gadget.h"
#include "Game/AudioLoopHandle.h"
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

/* Class name from RTTI. Original member layout/alignment at 0x89-0x8F is unrecovered. */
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

    void fn_800E5B18();
    void fn_800E5BB8(SetAdapter *owner);

    /* 0x30 */ boost::shared_ptr<GadgetCharInfo> m_charInfo;
    /* 0x38 */ boost::shared_ptr<GadgetModelInfo> m_model;
    /* 0x40 */ boost::shared_ptr<GadgetBuilder::CrashInfoCtrl> m_crashInfo;
    /* 0x48 */ boost::shared_ptr<GadgetParticle::GadgetParticleCtrl> m_particleCtrl;
    /* 0x50 */ int field_0x50;
    /* 0x54 */ OrnamentParams m_params;
    /* 0x64 */ GadgetBuilder::GadgetData *m_gadgetData;
    /* 0x68 */ State m_state;
    /* 0x6C */ AudioLoopHandle m_sound;
    /* 0x88 */ bool field_0x88;
    /* Unaccessed allocation extent; original members/alignment unknown. */
    /* 0x89 */ u8 unknown_0x89[7];

  private:
    /* Copying is unrecovered. */
    Ornament(const Ornament &);
    Ornament &operator=(const Ornament &);
};
CHECK_SIZEOF(Ornament, 0x90);
} // namespace ArtWork

#endif
