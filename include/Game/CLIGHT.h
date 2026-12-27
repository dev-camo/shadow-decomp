#ifndef GAME_CLIGHT_H
#define GAME_CLIGHT_H

#include "Game/Singleton.h"
#include "rw/rwcore.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct RpWorld;
class RP_Light;

/* The light types of RP_LightInfo::type (names inferred from the RenderWare light type that each
 * one creates, through the table RPLightType in Game/CLIGHT.cpp). */
enum UnkLightType_80047D10 {
    UNK_LIGHT_AMBIENT = 0,
    UNK_LIGHT_DIRECTIONAL = 1,
    UNK_LIGHT_POINT = 2,
    UNK_LIGHT_SPOT = 3,
    UNK_LIGHT_SOFT_SPOT = 4,
    UNK_LIGHT_TYPE_COUNT = 5
};

/* The description of a light that CLIGHT::CreateSpecialLight creates (member names inferred from
 * the light members they set). The angles are in degrees, for RwFrameRotate. */
struct RP_LightInfo {
    /* 0x00 */ s8 type; /* UnkLightType_80047D10 */
    /* 0x04 */ RwRGBAReal color;
    /* 0x14 */ f32 angleX;
    /* 0x18 */ f32 angleY;
    /* 0x1C */ RwV3d position;
    /* 0x28 */ f32 radius;
    /* 0x2C */ f32 coneAngle; /* in radians, for RpLightSetConeAngle */
};
CHECK_SIZEOF(RP_LightInfo, 0x30);

/* One entry of the table of the regular lights' settings (member names inferred): the colours of
 * the ambient and the directional light and the directional light's angles in whole degrees. A
 * stage's light file holds up to 16 of them; SwapRecords swaps their bytes with the format
 * "xxxxxxxxxxxii" (eleven floats and two integers). The angles are one two-element member: a copy
 * of an entry (InitRegTable) moves their two words together, as it does the colours' words. */
struct REGLIGHT_STRUCT {
    /* 0x00 */ RwRGBAReal ambient;
    /* 0x10 */ RwRGBAReal directional;
    /* Not read by any recovered function; both default entries hold (0, 0, 1). */
    /* 0x20 */ RwV3d field_0x20;
    /* 0x2C */ s32 angle[2]; /* about the x axis, then about the y axis */
};
CHECK_SIZEOF(REGLIGHT_STRUCT, 0x34);

/* The scene's lights, the table of their settings and the world that the scene's cameras are added
 * to; CLIGHT::Instance() returns the one object. Lights 0 and 1 are the regular lights, the scene's
 * ambient and directional light, which take their settings from an entry of the table; the special
 * lights 2 to 7 are created from an RP_LightInfo.
 *
 * The class has no RTTI. Its name, its functions' names and those of RP_Light, RP_LightInfo and
 * REGLIGHT_STRUCT come from an unstripped PS2 binary of Sonic Heroes, which has the same functions
 * in the same order. LoadStageLights, ClearNumPlayer, SetPosition and the three accessors at the
 * end are not in it: their names are inferred, like those of the members and parameters.
 *
 * The drawing code selects an entry with SetCurrentNum and applies it with SetLightCurrent, then
 * goes back to the default entry with SetLightDefault. SetLightCurrent is expanded there: the RING
 * gadget, ScatteringRing::OnDraw and eight functions (RenderWithMaterialParamEnvMapUVAnim,
 * RenderWithMaterialParamUVAnim, RenderWithMaterialParamEnvMap, RenderWithMaterialParam,
 * objCallbackRpAtomicRenderToUseLight, RenderPart, fn_80238A98 and fn_80357BF4) follow
 * SetCurrentNum with the same three instructions (call Instance(), load m_currentNum, call
 * SetLightRegular). Game/CLIGHT.cpp calls its out-of-line copy (USA (GUPE8P) 0x800477BC): there
 * SetLightRegular is defined in the same file, which keeps the compiler from expanding it.
 *
 * Instance and the function that creates the object are one out-of-line copy (USA (GUPE8P)
 * 0x800289B0), as for the other classes with out-of-line constructors in Game/Singleton.h; that the
 * class uses these templates is inferred from that code. It derives from Singleton because a file
 * that does not call Instance has the first copy of the instance pointer (0x805EE090, see
 * Game/EffectSystemUSA.cpp). */
class CLIGHT : public Sonicteam::System::Singleton<CLIGHT> {
  public:
    /* The number of lights, of lighting entries and of entries that a light file can replace. */
    enum { LIGHT_COUNT = 8, ENTRY_COUNT = 17, FILE_ENTRY_COUNT = 16 };

    /* Stores in m_world the empty world that RpWorldCreate creates for a box 10^7 units across in
     * each direction from the origin (USA (GUPE8P) 0x800487E4). */
    CLIGHT();
    /* Destroys that world (RpWorldDestroy) when there is one (USA (GUPE8P) 0x80048790). */
    ~CLIGHT();

    /* Loads the light file of the stage with the number stageNumber ("stg%04d/stg%04d_light.bin")
     * into the first 16 entries and returns whether it was read. */
    bool LoadStageLights(int stageNumber);
    /* Reads the light file at path into entries, or into m_regTable when entries is null: at most
     * 16 entries, fewer when the file is shorter. Returns false when the file cannot be read. */
    bool LoadLightData(REGLIGHT_STRUCT *entries, char *path);
    /* Copies 16 entries from data to the start of the table; null stands for the table itself, with
     * which nothing is copied. Expanded in LoadStageLights, where the comparison of the table with
     * itself is left of it (USA (GUPE8P) 0x8004875C, PS2 release (SLUS-21261) 0x46AD74). */
    void AssignData(REGLIGHT_STRUCT *data);
    /* Creates the ambient and the directional light, selects entry 4 as the default and applies it,
     * clears the players' entries and removes the lights from any world. Returns false, keeping no
     * light, when either light cannot be allocated. */
    bool CreateRegularLight();
    /* Clears the current and the default entry of both players. */
    void ClearNumPlayer();
    /* Creates a light from info in the first free slot from 2 on and returns its index, or -1 when
     * no slot is free or the allocation fails. */
    s8 CreateSpecialLight(RP_LightInfo *info);
    /* Deletes light index, if any (index is not checked). */
    void DestroyLight(s8 index);
    /* Deletes the ambient and the directional light. */
    void DestroyRegularLight();
    /* Deletes lights 2 to 7. */
    void DestroyAllSPLight();
    /* Deletes all lights. Expanded in StageManager::ReleaseLights: in the PS2 release the accessor
     * stays a call there (0x2F9C18), as it does in the object expression of an expanded function
     * only; the next function (0x2F9C50) has it expanded. */
    void DestroyAllLight() {
        DestroyRegularLight();
        DestroyAllSPLight();
    }
    /* Selects entry index when it lies in 0..16. */
    void SetCurrentNum(s8 index);
    /* Unless entry index is the one applied last, sets the colours of lights 0 and 1 and the
     * angles of light 1 from it (index is not checked). */
    void SetLightRegular(s8 index);
    /* Sets the directional colour of entry index (index is not checked). */
    void SetRegTableColor(s8 index, RwRGBAReal *color);
    /* Sets the angles of entry index, truncated to whole degrees (index is not checked). */
    void SetRegTableAngle(s8 index, f32 angleX, f32 angleY);
    /* The next three functions pass a call to light index (index is not checked) and return false
     * when there is no such light or the light rejects the call. */
    bool SetColor(s8 index, RwRGBAReal *color);
    bool SetAngle(s8 index, f32 angleX, f32 angleY);
    bool SetPosition(s8 index, RwV3d *position);
    /* Resets entries 0 to 15 to NormalLight and entry 16 to IgnoreLight (Game/CLIGHT.cpp). */
    void InitRegTable();
    /* Moves light index's RenderWare light into world (index is not checked). */
    void Enable(s8 index, RpWorld *world);
    /* Removes light index's RenderWare light from its world (index is not checked). */
    void Disable(s8 index);
    /* With a world, moves every light into it and applies the default entry; without one,
     * removes every light from its world. */
    void ChangeWorld(RpWorld *world);
    /* Stores index as the entry of player when it lies in 0..16 (player is not checked). Called for
     * player 0 by LightColli. */
    void SetCurrentNumPlayer(s8 player, s8 index);
    /* Goes back to the default entry and to all lights in their worlds, after drawing with
     * IgnoreLight.
     *
     * This function and the next two, which it calls, are not in this game's executables: nothing
     * else calls them, and the linker drops them. They are in the binary of Sonic Heroes,
     * EndIgnoreLight as one of the last functions of the file. That it was there in this game too
     * shows in the place of SetLightDefault's copy (USA (GUPE8P) 0x80047780): the compiler puts it
     * behind the first function that calls it, and in front of it no function of this file is left.
     * (world is not used.) */
    void EndIgnoreLight(RpWorld *world);
    /* Puts every light back into the world that Enable put it into last (RP_Light::m_world, which
     * no constructor sets). */
    void RestoreAll();
    /* Sets the flags (RpLightFlag) of light index, if any (index is not checked). */
    void SetFlag(s8 index, RwUInt32 flag);

    /* Selects the default entry and applies it. The files that draw call a copy of it, but in the
     * PS2 release it is expanded in them (0x351598 to 0x3515B0, for example). */
    void SetLightDefault() {
        SetCurrentNum(m_defaultNum);
        SetLightCurrent();
    }

    /* Applies the entry that SetCurrentNum selected. */
    void SetLightCurrent() {
        SetLightRegular(m_currentNum);
    }

    /* Accessors for a light, an entry and a light's description. index is not checked.
     * Matching workaround: three inferred inline members (names inferred); no release has a copy.
     * UnkLightAnim_80048A44's constructor reads the index before it calls Instance() (USA (GUPE8P)
     * 0x80048C1C, 0x80048C44 and 0x80048CC0), as the compiler does for the argument of an inline
     * function but not in the plain form, an index of the array itself. The PS2 release
     * (SLUS-21261) reads it first as well (0x46B234, 0x46B284 and 0x46B2C8), and in front of
     * GetLight Instance() stays a call there (0x46B214 and 0x46B2A0), as it does in front of an
     * expanded function only. Revisit when a release with copies turns up. */
    RP_Light *GetLight(int index) {
        return m_lights[index];
    }
    REGLIGHT_STRUCT *GetRegTable(s8 index) {
        return &m_regTable[index];
    }
    RP_LightInfo *GetLightInfo(s8 index) {
        return &field_0x394[index];
    }

    /* 0x000 */ RP_Light *m_lights[LIGHT_COUNT];
    /* 0x020 */ REGLIGHT_STRUCT m_regTable[ENTRY_COUNT];
    /* Not written by any recovered function. UnkLightAnim_80048A44's constructor (USA (GUPE8P)
     * 0x80048A44) reads element n as the description of light n: when the element's type is the
     * light type of the animation's kind, it copies the element's colour and its angles or
     * position. A light index is at most 7, and the constructor does not check n: an n above 3
     * reads past this member. The element type is inferred from the 0x30-byte stride, the signed
     * type byte at offset 0 and those copies. */
    /* 0x394 */ RP_LightInfo field_0x394[4];
    /* 0x454 */ s8 m_appliedNum;
    /* 0x455 */ s8 m_defaultNum;
    /* 0x456 */ s8 m_currentNum;
    /* 0x457 */ s8 m_currentNumPlayer[2];
    /* Cleared with m_currentNumPlayer; not otherwise accessed by any recovered function. Named
     * after Sonic Heroes' CLIGHT::GetDefaultNumPlayer, which reads the array in this place. */
    /* 0x459 */ s8 m_defaultNumPlayer[2];
    /* When it is not null, CameraRender::Update adds UnkSingleton_8000DCC0's camera to this world
     * and CameraRenderClose::Update removes it. */
    /* 0x45C */ RpWorld *m_world;
};
CHECK_OFFSETOF(CLIGHT, m_regTable, 0x20);
CHECK_OFFSETOF(CLIGHT, field_0x394, 0x394);
CHECK_OFFSETOF(CLIGHT, m_appliedNum, 0x454);
CHECK_OFFSETOF(CLIGHT, m_currentNum, 0x456);
CHECK_OFFSETOF(CLIGHT, m_currentNumPlayer, 0x457);
CHECK_OFFSETOF(CLIGHT, m_world, 0x45C);
/* The singleton's static object fills 0x460 bytes of .bss (USA (GUPE8P) 0x80570D18 to the end of
 * the section's part for that file, 0x80571178). */
CHECK_SIZEOF(CLIGHT, 0x460);

#endif
