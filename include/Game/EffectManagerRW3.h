#ifndef GAME_EFFECTMANAGERRW3_H
#define GAME_EFFECTMANAGERRW3_H

#include "Game/EffectManager.h"
#include "layout_check.h"

struct RpClump;
struct RpAtomic;
struct RwRaster;
struct RwTexDictionary;
struct RwRGBA;

namespace Effect {
namespace RW3 {

struct UnkEffectRW3Param0;
struct UnkEffectRW3Param1;
struct UnkEffectRW3Param2;
struct UnkEffectRW3Param3;
struct UnkEffectRW3Param4;
struct UnkEffectManagerRW3Data50Item;
/* Observed cache-node view; the complete allocation extent is unknown.
 * Names and field types are inferred from the list and particle-tank operations. */
struct UnkEffectManagerRW3Data2C {
    /* 0x00 */ UnkEffectManagerRW3Data2C *next;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ RpAtomic *atomic;
    /* 0x0C */ int count;
};
CHECK_SIZEOF(UnkEffectManagerRW3Data2C, 0x10);
struct UnkEffectManagerRW3Data3C;
struct UnkEffectManagerRW3Data40;
struct UnkEffectManagerRW3Data44;
struct UnkEffectManagerRW3Data48;
struct UnkEffectManagerRW3Data4C;
struct UnkEffectManagerRW3Data50;

/* Class and base names come from RTTI. Parameter types and qualifiers are inferred from use. */
class EffectManagerRW3 : public System::EffectManager {
  public:
    EffectManagerRW3();
    virtual ~EffectManagerRW3();
    virtual System::EffectElement *CreateElement(System::UnkEffectElementData *definition,
                                                 System::EffectLaunchInfo *info);
    virtual void fn_80437C14(RpClump *clump, unsigned char flag, int count, const RwRGBA &color);
    /* The volume-shadow steps, called by the volume-shadow manager of EffectManagerUSA before its
     * first pass, between its two passes and after them. Each forwards to the object at 0x4C when
     * it exists: the first to fn_804376EC, which saves the render state and clears the shadow
     * raster, the second to BeginBackFacePass, which switches to the back faces, the last to
     * fn_804372A8, which composes the shadows with the colour. Only the RC1 prototype (disc ID
     * GUPP8P) keeps them (its 0x80434560, 0x80434534 and 0x80434508); the retail builds strip them
     * with their only caller, so they are declared and not defined here. Names inferred from that
     * call order. */
    void BeginVolumeShadows();
    void SwitchVolumeShadowPass();
    void EndVolumeShadows(unsigned char flag, int count, const RwRGBA &color);

    UnkEffectRW3Param0 fn_80430844();
    void fn_804308C0(const UnkEffectRW3Param0 &parameters);
    void fn_804308EC();
    void fn_80430918();
    void fn_80430944();
    void fn_80430A08(const UnkEffectRW3Param0 *parameters);
    UnkEffectRW3Param1 fn_8042E034();
    void fn_8042E098(const UnkEffectRW3Param1 &parameters);
    void fn_8042E0C4(const UnkEffectRW3Param1 *parameters);
    void fn_8042E0F0();
    void fn_8042E11C();
    void fn_8042E148();
    void fn_8042E1BC(const UnkEffectRW3Param1 *parameters);
    UnkEffectRW3Param2 fn_804388A4();
    void fn_8043891C(const UnkEffectRW3Param2 &parameters);
    void fn_80438948();
    void fn_80438974();
    void fn_804389F0(const UnkEffectRW3Param2 *parameters);
    UnkEffectRW3Param3 fn_80436F2C();
    void fn_80436FC0(const UnkEffectRW3Param3 &parameters);
    void fn_80436FEC();
    void fn_80437018(float deltaTime);
    void fn_80437044();
    void fn_80437088(const UnkEffectRW3Param3 *parameters);

    /* Inferred name. The RC1 prototype (disc ID GUPP8P) has this function at 0x8042B130 and calls
     * it in UnkEffectManagerRW3Data40::fn_8042D7E8, in EffectShimmerRW3::Render and in the
     * constructors of the objects at 0x3C, 0x44, 0x48 and 0x4C. */
    RwRaster *GetRaster() const {
        return field_0x34;
    }

    /* RC1 has this function at 0x8042CFD8 and calls it in the constructors of the objects at 0x3C
     * and 0x4C. */
    RwRaster *GetField0x38() const {
        return field_0x38;
    }

    void fn_80432148(RwTexDictionary *dictionary, UnkEffectManagerRW3Data50Item *items, int count);
    UnkEffectRW3Param4 fn_80432174();
    void fn_804321F4(const UnkEffectRW3Param4 &parameters);
    void fn_80432220(unsigned char flag);
    void fn_8043224C();
    void fn_80432278();
    void fn_804322E0(const UnkEffectRW3Param4 *parameters);

    void fn_8043237C();
    void fn_804323F8();
    void fn_804324A0(RpAtomic *atomic, int count);
    RpAtomic *fn_804324C4(int count);
    void fn_80432578();
    void fn_804325E8();

    /* 0x2C */ UnkEffectManagerRW3Data2C *field_0x2C;
    /* 0x30 */ int field_0x30;
    /* 0x34 */ RwRaster *field_0x34;
    /* 0x38 */ RwRaster *field_0x38;
    /* 0x3C */ UnkEffectManagerRW3Data3C *field_0x3C;
    /* 0x40 */ UnkEffectManagerRW3Data40 *field_0x40;
    /* 0x44 */ UnkEffectManagerRW3Data44 *field_0x44;
    /* 0x48 */ UnkEffectManagerRW3Data48 *field_0x48;
    /* 0x4C */ UnkEffectManagerRW3Data4C *field_0x4C;
    /* 0x50 */ UnkEffectManagerRW3Data50 *field_0x50;

  private:
    /* Copying is disabled in this reconstructed interface because the copy contract is
     * unrecovered and memberwise copying would alias the owned raster and cache list. */
    EffectManagerRW3(const EffectManagerRW3 &);
    EffectManagerRW3 &operator=(const EffectManagerRW3 &);
};
/* Extent inferred from the final pointer at 0x50 and the derived manager's field at 0x54. */
CHECK_SIZEOF(EffectManagerRW3, 0x54);

} // namespace RW3
} // namespace Effect

#endif
