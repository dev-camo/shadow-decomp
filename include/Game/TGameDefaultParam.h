#ifndef GAME_TGAMEDEFAULTPARAM_H
#define GAME_TGAMEDEFAULTPARAM_H

#include <cstring>
#include <dolphin/types.h>
#include "rw/rwcore.h"
#include "Game/Singleton.h"
#include "Game/UnkBuildSettings_800CBA58.h"
#include "Game/UnkMissionType.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "layout_check.h"

class TGameDefaultParam;

/* One player's start settings. PLAYER supplies the position and rotation. ResetCheckpoints
 * copies the position with Vector3::operator= and the rotation with three float
 * loads and stores. The remaining fields follow the STARTSPD and STARTDEMO keys. */
struct UnkStart_801E1A68 {
    /* The constructor at USA (GUPE8P) 0x801E1A68 clears only the rotation. */
    UnkStart_801E1A68() : rotation(0.0f, 0.0f, 0.0f) {}

    /* 0x00 */ Vector3 position;
    /* 0x0C */ UnkRotation3 rotation;
    /* 0x18 */ RwV3d speed;
    /* 0x24 */ bool startDemo;
};
CHECK_SIZEOF(UnkStart_801E1A68, 0x28);

/* One of the three 0x1C-byte elements at 0x50 of UnkRecord_801E1A24, one for each UnkMissionType
 * (placeholder name). The RANK_H, RANK_N and RANK_D keys fill field_0x0, the scores that
 * ResultTask's ShowRank compares the total with, and the GOALEVENTPOS_H, _N and _D keys the
 * position, which the .CEN reader copies. */
struct UnkPoint_800CBAA4 {
    /* 0x00 */ s32 field_0x0[4];
    /* 0x10 */ RwV3d position;
};
CHECK_SIZEOF(UnkPoint_800CBAA4, 0x1C);

/* One of the 59 0xC0-byte records at 0x10 of TGameDefaultParam (placeholder name, after the
 * function that its constructor fn_801E0910 passes to __construct_array for them): the values
 * that a "[name]" section of the parameter file sets for the stage record of that name (the record
 * at the same index of the stage table). The .CEN reader indexes the records with the word at 0xAC
 * of lbl_8057D6A0. */
struct UnkRecord_801E1A24 {
    /* 0x00 */ UnkStart_801E1A68 starts[2];
    /* The reader takes the element of the cleared mission or MISSION_NORMAL's. */
    /* 0x50 */ UnkPoint_800CBAA4 field_0x50[3];
    /* MIPMAPK: a tenth of the value read; fn_801E0258 sets it to lbl_805F1C08. */
    /* 0xA4 */ float field_0xA4;
    /* GOALEVENTPOS_X */
    /* 0xA8 */ RwV3d field_0xA8;
    /* START2P */
    /* 0xB4 */ RwV3d field_0xB4;
};
CHECK_SIZEOF(UnkRecord_801E1A24, 0xC0);

/* The handler of a parameter key (placeholder name, after its constructor's out-of-line copy at
 * USA (GUPE8P) 0x801E19E0; its destructor's copy is at 0x801E05D8).
 *
 * Matching workaround: the class is inferred from those copies and from the two below, which
 * differ from the function1's own assignment (0x801E0328) and call operator (0x801E1B60). Its
 * name, any other member functions and whether its constructor and destructor are written or
 * implicit are unknown. Revisit when the original class is identified. */
class UnkHandler_801E19E0 {
  public:
    typedef boost::function1<void, TGameDefaultParam *const &> Function;

    /* Inferred from its out-of-line copy (USA 0x801E02F8), which passes its argument on to the
     * function's own assignment and returns this object. */
    UnkHandler_801E19E0 &operator=(const Function &function) {
        m_function = function;
        return *this;
    }

    /* Calls the function with param when it is set (inferred from its out-of-line copy, USA
     * 0x801E0168). */
    void operator()(TGameDefaultParam *const &param) const {
        if (!m_function.empty()) {
            m_function(param);
        }
    }

    /* 0x0 */ Function m_function;
};
CHECK_SIZEOF(UnkHandler_801E19E0, 0xC);

/* A parameter key and its handler (placeholder name, after its constructor). */
struct UnkKey_801E19AC {
    /* 0x0 */ const char *m_name;
    /* 0x4 */ UnkHandler_801E19E0 m_handler;
};
CHECK_SIZEOF(UnkKey_801E19AC, 0x10);

/* TGameDefaultParam (class name from the boost::bind type name that its constructor's function
 * objects record): the reader of the game's parameter files.
 *
 * fn_801E0194 reads the file line by line. A line that starts with '[' selects the stage record
 * of that name ("[ALL]" selects none); any other line that does not start with '#' and contains
 * one of the 27 key names calls that key's handler, which reads the text after the line's first
 * ':'. The handlers that set a stage record do nothing when no record is selected, and CHECKSIZE
 * only works when none is. Method names are placeholders; each handler's comment gives its key.
 * The handlers' parameter is the object itself (the function objects pass it) and is not read. */
class TGameDefaultParam : public Sonicteam::System::Singleton<TGameDefaultParam> {
  public:
    TGameDefaultParam();
    ~TGameDefaultParam();

    bool fn_801E0194(const char *path);
    void fn_801E0258();
    void fn_801E02BC(int index, const char *name, const UnkHandler_801E19E0::Function &function);
    char *fn_801DFFB4();
    /* Returns the first ':' of the current line, or null. Matching workaround: an inferred inline
     * member (name inferred). fn_801DFDEC stays a call in all 13 functions of its file that use it
     * (USA (GUPE8P) 0x801DEF74, for example), as the compiler leaves a function of this size only
     * if it contains a call that could be expanded as well. Revisit when a release with a
     * copy turns up. */
    const char *FindColon() const {
        return strstr(field_0x2E04, ":");
    }
    bool fn_801DFDEC(int *values, int count);
    const char *fn_801DFE78(int *value, const char *text);

    void fn_801DFC2C(TGameDefaultParam *param);
    void fn_801DFC28(TGameDefaultParam *param);
    void fn_801DFB0C(TGameDefaultParam *param);
    void fn_801DFAA8(TGameDefaultParam *param);
    void fn_801DFA44(TGameDefaultParam *param);
    void fn_801DF9E0(TGameDefaultParam *param);
    void fn_801DF9DC(TGameDefaultParam *param);
    void fn_801DF914(TGameDefaultParam *param);
    void fn_801DF898(TGameDefaultParam *param);
    void fn_801DF6F8(TGameDefaultParam *param);
    void fn_801DF5A8(TGameDefaultParam *param);
    void fn_801DF518(int index, int unused);
    void fn_801DF4F0(TGameDefaultParam *param);
    void fn_801DF4C8(TGameDefaultParam *param);
    void fn_801DF4A0(TGameDefaultParam *param);
    void fn_801DF3D8(int index, int unused);
    void fn_801DF3B0(TGameDefaultParam *param);
    void fn_801DF388(TGameDefaultParam *param);
    void fn_801DF360(TGameDefaultParam *param);
    void fn_801DF2A4(TGameDefaultParam *param);
    void fn_801DF1E8(TGameDefaultParam *param);
    void fn_801DF0D0(int level, int id);
    void fn_801DF0A8(TGameDefaultParam *param);
    void fn_801DF080(TGameDefaultParam *param);
    void fn_801DF058(TGameDefaultParam *param);
    void fn_801DF030(TGameDefaultParam *param);
    void fn_801DEFC0(TGameDefaultParam *param);
    void fn_801DEF34(TGameDefaultParam *param);
    void fn_801DEE34(TGameDefaultParam *param);
    void fn_801DED34(TGameDefaultParam *param);

    /* ROM, REGION and AREA (member names from the keys). */
    /* 0x0000 */ UnkRomKind m_rom;
    /* 0x0004 */ UnkRegion m_region;
    /* 0x0008 */ UnkArea m_area;
    /* PREDVDLIST, HEAPINFO, LOGFILE and CHECKSIZE: set by a value of 0 or 1 (bool inferred). */
    /* 0x000C */ bool field_0xC;
    /* 0x000D */ bool field_0xD;
    /* 0x000E */ bool field_0xE;
    /* 0x000F */ bool field_0xF;
    /* 0x0010 */ UnkRecord_801E1A24 field_0x10[59];
    /* The index of the selected record, -1 for none. */
    /* 0x2C50 */ s32 field_0x2C50;
    /* 0x2C54 */ UnkKey_801E19AC field_0x2C54[27];
    /* The current line of the file while fn_801E0194 reads it. */
    /* 0x2E04 */ char *field_0x2E04;
};
/* The static object's .bss space is 0x2E0C bytes (it is followed by a 32-byte aligned object);
 * the declared members end at 0x2E08. */
CHECK_SIZEOF(TGameDefaultParam, 0x2E08);

/* The text language that the LANGUAGE key also stores at 0x58 of lbl_8057D6A0 (placeholder name;
 * defined in another file). */
extern s32 lbl_805EE180;

#endif
