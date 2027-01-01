#ifndef GAME_EFFECT_EFFECTCOMMANDEXEC_H
#define GAME_EFFECT_EFFECTCOMMANDEXEC_H

#include "Game/Effect/EffectSystem.h"
#include "Game/Math/Geometry.h"
#include "rw/rwcore.h"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Effect {
namespace System {

class EffectElement;
class EffectArranger;
class EffectManager;
struct EffectLaunchInfo;

/* Encoded command types; names are inferred from the executor classes and consumers.
 * Type 0 has no identified consumer and retains a numeric placeholder. */
enum CommandType {
    COMMAND_TYPE_00 = 0x00,
    COMMAND_PTN_ANIM = 0x01,
    COMMAND_GLARE_SWITCH = 0x02,
    COMMAND_3D_POSITION = 0x03,
    COMMAND_3D_ROTATION = 0x04,
    COMMAND_2D_ROTATION = 0x05,
    COMMAND_3D_SCALE = 0x06,
    COMMAND_2D_SCALE = 0x07,
    COMMAND_3D_VELOCITY = 0x08,
    COMMAND_GRAVITY = 0x09,
    COMMAND_FRICTION = 0x0A,
    COMMAND_MAT_COLOR = 0x0B,
    COMMAND_MAT_ALPHA = 0x0C,
    COMMAND_WAIT = 0x0D,
    COMMAND_LOOP_START = 0x0E,
    COMMAND_LOOP_END = 0x0F,
    COMMAND_CALLBACK = 0x10,
    COMMAND_LAUNCH = 0x11,
    COMMAND_TIMED_LAUNCH = 0x12,
    COMMAND_REQUEST_STOP = 0x13,
    COMMAND_GEN_QUANTITY = 0x14,
    COMMAND_LOCUS_POINT = 0x15,
    COMMAND_TOP_COLOR = 0x16,
    COMMAND_TOP_ALPHA = 0x17,
    COMMAND_LAST_COLOR = 0x18,
    COMMAND_LAST_ALPHA = 0x19,
    COMMAND_LENGTH = 0x1A,
    COMMAND_WIDTH = 0x1B,
    COMMAND_2D_AMPLITUDE = 0x1C,
    COMMAND_2D_CYCLE = 0x1D,
    COMMAND_2D_WAVE_LENGTH = 0x1E,
    COMMAND_AMPLITUDE = 0x1F,
    COMMAND_CYCLE = 0x20,
    COMMAND_WAVE_LENGTH = 0x21,
};

/* Encoded strides for partial or unrepresented record layouts. */
enum {
    COMMAND_GLARE_SWITCH_STRIDE = 0x8,
    COMMAND_MAT_COLOR_STRIDE = 0x14,
    COMMAND_MAT_ALPHA_STRIDE = 0x10,
    COMMAND_CALLBACK_STRIDE = 0x8
};

/* Command output flags (names inferred from the command classes and their writes). */
enum { COMMAND_STOP_REQUESTED = 1, COMMAND_GLARE_CHANGED = 2, COMMAND_GLARE_ENABLED = 4 };

/* Encoded command headers, loop and wait data (record names inferred from executor classes). */
struct EffectCommandData {
    /* 0x00 */ unsigned char type;
    /* 0x01 */ unsigned char hasNext;
    /* 0x02 */ unsigned char stop;
    /* 0x03 */ unsigned char field_0x3;
};
CHECK_SIZEOF(EffectCommandData, 0x4);

/* Encoded locus-point record; original type name and unused field meanings are unknown. */
struct EffectLocusPointData : EffectCommandData {
    /* 0x04 */ RwV3d position;
    /* These encoded bytes have no identified reader. */
    /* 0x10 */ unsigned char field_0x10[12];
    /* 0x1C */ RwRGBA color;
};
CHECK_SIZEOF(EffectLocusPointData, 0x20);

struct EffectLoopStartData : EffectCommandData {
    /* 0x04 */ unsigned int count;
};
CHECK_SIZEOF(EffectLoopStartData, 0x8);

struct EffectWaitData : EffectCommandData {
    /* 0x04 */ unsigned int duration;
};
CHECK_SIZEOF(EffectWaitData, 0x8);

struct EffectGlareSWData : EffectCommandData {
    /* 0x04 */ unsigned char enabled;
};
CHECK_SIZEOF(EffectGlareSWData, 0x5);

/* Common encoded value-command fields; bytes 6-7 have no identified use yet. */
struct EffectValueData : EffectCommandData {
    /* 0x04 */ unsigned char relative;
    /* 0x05 */ unsigned char sharedRandom;
    /* 0x06 */ unsigned char field_0x6[2];
    /* 0x08 */ unsigned short duration;
    /* 0x0A */ unsigned short durationRange;
};
CHECK_SIZEOF(EffectValueData, 0xC);

struct EffectSingleData : EffectValueData {
    /* 0x0C */ float value;
    /* 0x10 */ float range;
};
CHECK_SIZEOF(EffectSingleData, 0x14);

struct EffectVector2Data : EffectValueData {
    /* 0x0C */ Vector2 value;
    /* 0x14 */ Vector2 range;
};
CHECK_SIZEOF(EffectVector2Data, 0x1C);

/* The vectors of the file's records are not Vector3s: the PS2 release (SLUS-21261), where a Vector3
 * takes 16 aligned bytes, steps over this record with 0x24 bytes, too (0x5DACF0). */
struct EffectVector3Data : EffectValueData {
    /* 0x0C */ RwV3d value;
    /* 0x18 */ RwV3d range;
};
CHECK_SIZEOF(EffectVector3Data, 0x24);

/* Material channels use 22 fractional bits; names are inferred from the integer accesses.
 * Keeping the bounds as signed int constants preserves signed channel comparisons under
 * smallest-type enums (PS2 release (SLUS-21261) 0x5D5F70-0x5D64F0). */
enum { MATERIAL_FRACTION_BITS = 22 };
const int MATERIAL_CHANNEL_MAX = 255 << MATERIAL_FRACTION_BITS;
const int MATERIAL_CHANNEL_CUTOFF = (1 << MATERIAL_FRACTION_BITS) - 1;

/* Accessed record prefixes; encoded strides are 0x10 and 0x14 bytes respectively. */
struct EffectMatAlphaData : EffectValueData {
    /* 0x0C */ unsigned char value;
    /* 0x0D */ unsigned char range;
};
CHECK_SIZEOF(EffectMatAlphaData, 0xE);

struct EffectMatColorData : EffectValueData {
    /* 0x0C */ unsigned char value[3];
    /* 0x0F */ unsigned char range[3];
};
CHECK_SIZEOF(EffectMatColorData, 0x12);

/* Texture-atlas grid mode for EffectPtnAnimData::mode (names inferred from EffCmdPtnAnimExec,
 * which maps these to 2, 4, and 8 divisions per axis). */
enum PatternAnimMode { PTN_ANIM_2X2 = 0, PTN_ANIM_4X4 = 1, PTN_ANIM_8X8 = 2 };

struct EffectPtnAnimData : EffectCommandData {
    /* 0x04 */ unsigned char mode; /* a PatternAnimMode */
    /* 0x05 */ unsigned char loop;
    /* 0x06 */ unsigned char start;
    /* 0x07 */ unsigned char startRange;
    /* 0x08 */ unsigned char end;
    /* 0x09 */ unsigned char field_0x9[3];
    /* 0x0C */ unsigned short interval;
    /* 0x0E */ unsigned short intervalRange;
};
CHECK_SIZEOF(EffectPtnAnimData, 0x10);

struct EffectLaunchData : EffectValueData {
    /* 0x0C */ int id;
    /* 0x10 */ RwV3d translation;
    /* 0x1C */ RwV3d translationRange;
    /* 0x28 */ RwV3d rotation;
    /* 0x34 */ RwV3d rotationRange;
    /* 0x40 */ RwV3d scale;
    /* 0x4C */ RwV3d scaleRange;
};
CHECK_SIZEOF(EffectLaunchData, 0x58);

struct EffectTimedLaunchData : EffectLaunchData {
    /* 0x58 */ unsigned char stopAtDuration;
};
CHECK_SIZEOF(EffectTimedLaunchData, 0x5C);

/* Class names are recorded in the original RTTI. Member names are inferred from use.
 * Derived virtual declaration order is inferred from the shared vtable/RTTI ownership. */
class EffectCommandExec {
  public:
    EffectCommandExec(const EffectCommandData *command)
        : m_command(command), m_prev(0), m_next(0), m_started(false) {}
    virtual ~EffectCommandExec() {}
    /* Advances a command; false removes it from the executor list (name inferred). */
    virtual bool Update(float deltaTime) = 0;

    /* The selected pool determines the allocation size. */
    static void *operator new(size_t) throw() {
        return EffectSystem::GetInstance()->AllocFromPool();
    }

    static void operator delete(void *block) {
        EffectSystem::GetInstance()->FreeToPool(block);
    }

    /* 0x04 */ const EffectCommandData *m_command;
    /* 0x08 */ EffectCommandExec *m_prev;
    /* 0x0C */ EffectCommandExec *m_next;
    /* Set by the first Update of a command that lasts. That update does not add to the elapsed
     * time; the launch command places its child in it. */
    /* 0x10 */ bool m_started;
};
CHECK_SIZEOF(EffectCommandExec, 0x14);

class EffCmdCallbackExec : public EffectCommandExec {
  public:
    EffCmdCallbackExec(const EffectCommandData *command, unsigned int *flags);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
};
CHECK_SIZEOF(EffCmdCallbackExec, 0x18);

class EffCmdLoopEndExec : public EffectCommandExec {
  public:
    EffCmdLoopEndExec(const EffectCommandData *command, unsigned int *flags,
                      EffectCommandExec *last, const EffectCommandData **restart);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
    /* 0x18 */ bool m_finished;
};
CHECK_SIZEOF(EffCmdLoopEndExec, 0x1C);

class EffCmdLoopStartExec : public EffectCommandExec {
  public:
    EffCmdLoopStartExec(const EffectCommandData *command, unsigned int *flags);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
    /* 0x18 */ unsigned int m_count;
    /* 0x1C */ unsigned int m_remaining;
    /* 0x20 */ bool m_finished;
};
CHECK_SIZEOF(EffCmdLoopStartExec, 0x24);

class EffCmdWaitExec : public EffectCommandExec {
  public:
    EffCmdWaitExec(const EffectCommandData *command, unsigned int *flags, EffectCommandExec *last);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
    /* 0x18 */ float m_elapsed;
    /* 0x1C */ float m_duration;
    /* 0x20 */ EffectCommandExec *m_last;
};
CHECK_SIZEOF(EffCmdWaitExec, 0x24);

class EffCmdGlareSWExec : public EffectCommandExec {
  public:
    EffCmdGlareSWExec(const EffectCommandData *command, unsigned int *flags);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
};
CHECK_SIZEOF(EffCmdGlareSWExec, 0x18);

class EffCmdSingleExec : public EffectCommandExec {
  public:
    EffCmdSingleExec(const EffectCommandData *command, unsigned int *flags, float *target);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
    /* 0x18 */ float *m_target;
    /* 0x1C */ float m_elapsed;
    /* 0x20 */ float m_duration;
    /* 0x24 */ float m_rate;
};
CHECK_SIZEOF(EffCmdSingleExec, 0x28);

/* Class names/base relationships come from RTTI; signatures are inferred from callers. */
class EffCmdWidthExec : public EffCmdSingleExec {
  public:
    EffCmdWidthExec(const EffectCommandData *command, unsigned int *flags, float *target)
        : EffCmdSingleExec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmdWidthExec, 0x28);

class EffCmdLengthExec : public EffCmdSingleExec {
  public:
    EffCmdLengthExec(const EffectCommandData *command, unsigned int *flags, float *target)
        : EffCmdSingleExec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmdLengthExec, 0x28);

/* Class identities and inheritance come from RTTI; constructor signatures are inferred. */
class EffCmd2DRotExec : public EffCmdSingleExec {
  public:
    EffCmd2DRotExec(const EffectCommandData *command, unsigned int *flags, float *target)
        : EffCmdSingleExec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmd2DRotExec, 0x28);

class EffCmdGenQuantityExec : public EffCmdSingleExec {
  public:
    EffCmdGenQuantityExec(const EffectCommandData *command, unsigned int *flags, float *target)
        : EffCmdSingleExec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmdGenQuantityExec, 0x28);

class EffCmdFrictionExec : public EffCmdSingleExec {
  public:
    EffCmdFrictionExec(const EffectCommandData *command, unsigned int *flags, float *target)
        : EffCmdSingleExec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmdFrictionExec, 0x28);

class EffCmdGravityExec : public EffCmdSingleExec {
  public:
    EffCmdGravityExec(const EffectCommandData *command, unsigned int *flags, float *target)
        : EffCmdSingleExec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmdGravityExec, 0x28);

class EffCmdVector2Exec : public EffectCommandExec {
  public:
    EffCmdVector2Exec(const EffectCommandData *command, unsigned int *flags, Vector3 *target);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
    /* 0x18 */ Vector3 *m_target;
    /* 0x1C */ float m_elapsed;
    /* 0x20 */ float m_duration;
    /* 0x24 */ Vector3 m_rate;
};
CHECK_SIZEOF_GC(EffCmdVector2Exec, 0x30);

class EffCmdVector3Exec : public EffectCommandExec {
  public:
    EffCmdVector3Exec(const EffectCommandData *command, unsigned int *flags, Vector3 *target);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
    /* 0x18 */ Vector3 *m_target;
    /* 0x1C */ float m_elapsed;
    /* 0x20 */ float m_duration;
    /* 0x24 */ Vector3 m_rate;
};
CHECK_SIZEOF_GC(EffCmdVector3Exec, 0x30);

/* Class identities and inheritance are recorded in the original RTTI. */
class EffCmd3DPosExec : public EffCmdVector3Exec {
  public:
    EffCmd3DPosExec(const EffectCommandData *command, unsigned int *flags, Vector3 *target)
        : EffCmdVector3Exec(command, flags, target) {}
};
CHECK_SIZEOF_GC(EffCmd3DPosExec, 0x30);

class EffCmd3DRotExec : public EffCmdVector3Exec {
  public:
    EffCmd3DRotExec(const EffectCommandData *command, unsigned int *flags, Vector3 *target)
        : EffCmdVector3Exec(command, flags, target) {}
};
CHECK_SIZEOF_GC(EffCmd3DRotExec, 0x30);

class EffCmd3DVelExec : public EffCmdVector3Exec {
  public:
    EffCmd3DVelExec(const EffectCommandData *command, unsigned int *flags, Vector3 *target)
        : EffCmdVector3Exec(command, flags, target) {}
};
CHECK_SIZEOF_GC(EffCmd3DVelExec, 0x30);

class EffCmdMatAlphaExec : public EffectCommandExec {
  public:
    EffCmdMatAlphaExec(const EffectCommandData *command, unsigned int *flags, int *target);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
    /* 0x18 */ int *m_target;
    /* 0x1C */ float m_elapsed;
    /* 0x20 */ float m_duration;
    /* 0x24 */ int m_rate;
};
CHECK_SIZEOF(EffCmdMatAlphaExec, 0x28);

class EffCmdMatColorExec : public EffectCommandExec {
  public:
    EffCmdMatColorExec(const EffectCommandData *command, unsigned int *flags, int *target);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
    /* 0x18 */ int *m_target;
    /* 0x1C */ float m_elapsed;
    /* 0x20 */ float m_duration;
    /* 0x24 */ int m_rate[3];
};
CHECK_SIZEOF(EffCmdMatColorExec, 0x30);

/* Class identities and inheritance come from RTTI; constructor signatures are inferred. */
class EffCmdTopColorExec : public EffCmdMatColorExec {
  public:
    EffCmdTopColorExec(const EffectCommandData *command, unsigned int *flags, int *target)
        : EffCmdMatColorExec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmdTopColorExec, 0x30);

class EffCmdTopAlphaExec : public EffCmdMatAlphaExec {
  public:
    EffCmdTopAlphaExec(const EffectCommandData *command, unsigned int *flags, int *target)
        : EffCmdMatAlphaExec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmdTopAlphaExec, 0x28);

class EffCmdLastColorExec : public EffCmdMatColorExec {
  public:
    EffCmdLastColorExec(const EffectCommandData *command, unsigned int *flags, int *target)
        : EffCmdMatColorExec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmdLastColorExec, 0x30);

class EffCmdLastAlphaExec : public EffCmdMatAlphaExec {
  public:
    EffCmdLastAlphaExec(const EffectCommandData *command, unsigned int *flags, int *target)
        : EffCmdMatAlphaExec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmdLastAlphaExec, 0x28);

class EffCmd2DSclExec : public EffectCommandExec {
  public:
    EffCmd2DSclExec(const EffectCommandData *command, unsigned int *flags, Vector3 *target);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
    /* 0x18 */ Vector3 *m_target;
    /* 0x1C */ float m_elapsed;
    /* 0x20 */ float m_duration;
    /* 0x24 */ Vector3 m_rate;
};
CHECK_SIZEOF_GC(EffCmd2DSclExec, 0x30);

class EffCmd3DSclExec : public EffectCommandExec {
  public:
    EffCmd3DSclExec(const EffectCommandData *command, unsigned int *flags, Vector3 *target);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
    /* 0x18 */ Vector3 *m_target;
    /* 0x1C */ float m_elapsed;
    /* 0x20 */ float m_duration;
    /* 0x24 */ Vector3 m_rate;
};
CHECK_SIZEOF_GC(EffCmd3DSclExec, 0x30);

class EffCmdPtnAnimExec : public EffectCommandExec {
  public:
    EffCmdPtnAnimExec(const EffectCommandData *command, unsigned int *flags, Vector3 *lower,
                      Vector3 *upper);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
    /* 0x18 */ Vector3 *m_lower;
    /* 0x1C */ Vector3 *m_upper;
    /* 0x20 */ unsigned char m_current;
    /* 0x21 */ unsigned char m_start;
    /* 0x22 */ unsigned char m_end;
    /* 0x23 */ unsigned char m_divisions;
    /* 0x24 */ float m_elapsed;
    /* 0x28 */ float m_interval;
};
CHECK_SIZEOF(EffCmdPtnAnimExec, 0x2C);

class EffCmdRequestStopExec : public EffectCommandExec {
  public:
    EffCmdRequestStopExec(const EffectCommandData *command, unsigned int *flags,
                          EffectElement *target);
    virtual bool Update(float deltaTime);

    /* 0x14 */ unsigned int *m_flags;
};
CHECK_SIZEOF(EffCmdRequestStopExec, 0x18);

class EffCmdLaunchExec : public EffectCommandExec {
  public:
    EffCmdLaunchExec(const EffectCommandData *command, unsigned int *flags, EffectManager *manager,
                     EffectLaunchInfo *info, EffectArranger *parent);
    virtual bool Update(float deltaTime);
    virtual ~EffCmdLaunchExec();

    /* 0x14 */ unsigned int *m_flags;
    /* 0x18 */ float m_elapsed;
    /* 0x1C */ float m_duration;
    /* 0x20 */ boost::weak_ptr<EffectElement> m_child;
    /* 0x28 */ EffectArranger *m_parent;
    /* 0x2C */ Vector3 m_translation;
    /* 0x38 */ Vector3 m_rotation;
    /* 0x44 */ Vector3 m_scale;
    /* 0x50 */ Matrix34 m_transform;
};
CHECK_SIZEOF_GC(EffCmdLaunchExec, 0x80);

/* Counts through the first record without a next flag or whose size this walker does not
 * supply (including types 0 and 2). Free function in the North American Xbox release (cdecl);
 * name inferred from its use sizing the command pool. */
unsigned int CountCommands(const EffectCommandData *command);

} // namespace System
} // namespace Effect

#endif
