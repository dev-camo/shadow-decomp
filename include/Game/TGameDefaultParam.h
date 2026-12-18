#ifndef GAME_TGAMEDEFAULTPARAM_H
#define GAME_TGAMEDEFAULTPARAM_H

#include <dolphin/types.h>
#include "rw/rwcore.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "layout_check.h"

class TGameDefaultParam;

/* One of the two 0x28-byte entries at the start of UnkRecord_801E1A24 (placeholder name, after
 * its constructor). The PLAYER key fills field_0x0 and field_0xC, STARTSPD field_0x18 and
 * STARTDEMO field_0x24; field_0x0 is Fn8040Vector3 because fn_8016F4E8 passes it directly to
 * Fn8040Vector3::operator=, and the other two vector types are inferred from three-float stores. */
struct UnkStart_801E1A68 {
    /* Clears field_0xC only (inferred: the out-of-line copy at USA (GUPE8P) 0x801E1A68 stores 0.0f
     * in its three floats and nothing else). */
    UnkStart_801E1A68() {
        field_0xC.x = 0.0f;
        field_0xC.y = 0.0f;
        field_0xC.z = 0.0f;
    }

    /* 0x00 */ Fn8040Vector3 field_0x0;
    /* 0x0C */ RwV3d field_0xC;
    /* 0x18 */ RwV3d field_0x18;
    /* 0x24 */ bool field_0x24;
};
CHECK_SIZEOF(UnkStart_801E1A68, 0x28);

/* One of the three 0x1C-byte elements at 0x50 of UnkRecord_801E1A24 (placeholder name). The RANK_H,
 * RANK_N and RANK_D keys fill field_0x0 of elements 2, 1 and 0, and the GOALEVENTPOS_H, _N and _D
 * keys the position of the same elements; the .CEN reader copies a position. */
struct UnkPoint_800CBAA4 {
    /* 0x00 */ s32 field_0x0[4];
    /* 0x10 */ RwV3d position;
};
CHECK_SIZEOF(UnkPoint_800CBAA4, 0x1C);

/* The index of an element of field_0x50 of UnkRecord_801E1A24 (placeholder type name; the
 * enumerator names are the keys that fill the elements). ResultTask's ShowRank reads element
 * RANK_H for a hero result, RANK_D for a dark one and RANK_N for a normal or boss one.
 * Matching workaround: ShowRank's index has this enum type. With int, unsigned int, s16, u8 or
 * s8 the compiler folds the constant RANK_N into the boss branch's address (the function is
 * 8 bytes shorter); with the enum it multiplies the variable as the original does. Revisit when
 * the original type of the index is known. */
enum UnkRankIndex { RANK_D, RANK_N, RANK_H };

/* One of the 59 0xC0-byte records at 0x10 of TGameDefaultParam (placeholder name, after the
 * function that its constructor fn_801E0910 passes to __construct_array for them): the values
 * that a "[name]" section of the parameter file sets for the stage record of that name in
 * lbl_804C4A18 (the record at the same index). The .CEN reader indexes the records with the word
 * at 0xAC of lbl_8057D6A0. */
struct UnkRecord_801E1A24 {
    /* 0x00 */ UnkStart_801E1A68 field_0x0[2];
    /* The reader takes element 1 or the element chosen by the word at 0xC4 of lbl_8057D6A0. */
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
 * objects record): the reader of the game's parameter files. The object that fn_800CBAA4
 * returns is a static one (at 0x8057A894 in the USA release, GUPE8P) that the function constructs
 * on the first call and caches in a static pointer.
 *
 * fn_801E0194 reads the file line by line. A line that starts with '[' selects the stage record
 * of that name ("[ALL]" selects none); any other line that does not start with '#' and contains
 * one of the 27 key names calls that key's handler, which reads the text after the line's first
 * ':'. The handlers that set a stage record do nothing when no record is selected, and CHECKSIZE
 * only works when none is. Method names are placeholders; each handler's comment gives its key.
 * The handlers' parameter is the object itself (the function objects pass it) and is not read. */
class TGameDefaultParam {
  public:
    TGameDefaultParam();
    ~TGameDefaultParam();

    bool fn_801E0194(const char *path);
    void fn_801E0258();
    void fn_801E02BC(int index, const char *name, const UnkHandler_801E19E0::Function &function);
    char *fn_801DFFB4();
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

    /* ROM: 0 to 8 for DEVELOP, TEST, 1ST, E3Media, E3Title, TGS, ALPHA, BETA and FINAL. */
    /* 0x0000 */ s32 field_0x0;
    /* REGION: 0 to 2 for NTSC, PAL60 and PAL50. */
    /* 0x0004 */ s32 field_0x4;
    /* AREA: 0 to 2 for JP, US and EU. */
    /* 0x0008 */ s32 field_0x8;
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

    /* The object that fn_800CBAA4 returns, set on its first call (name inferred). It is defined
     * in another file: USA (GUPE8P) .sbss 0x805EE2F0, apart from the object and its guard. */
    static TGameDefaultParam *s_instance;
};
/* The static object's .bss space is 0x2E0C bytes (it is followed by a 32-byte aligned object);
 * the declared members end at 0x2E08. */
CHECK_SIZEOF(TGameDefaultParam, 0x2E08);

/* The text language that the LANGUAGE key also stores at 0x58 of lbl_8057D6A0 (placeholder name;
 * defined in another file). */
extern s32 lbl_805EE180;

extern "C" {
/* Returns the object, constructing it on first use (behaviour from its body). */
TGameDefaultParam *fn_800CBAA4(void);
}

#endif
