#ifndef GAME_MOTIONCONTROL_H
#define GAME_MOTIONCONTROL_H

#include "Game/Geometry.h"
#include "Game/fn_80410630_pack.h"
#include "Game/fn_8041116C_matrix_stack.h"
#include "Game/fn_80413B30_motion_keys.h"
#include "Game/MotionRange.h"
#include "layout_check.h"

/* The control of motions, defined in Game/MotionControl.cpp (0x804157E8-0x80420724 in the USA
 * release, GUPE8P; the original name of the file is unknown).
 *
 * The control's record is _stMtnPlayWork (the original name, see below; the code calls it the
 * control). _stMtnCallbackParam, the ST_MTN enumerators and the names of the stMtn functions from
 * stMtnControlWorkFlag to stMtnRequestStartFrame below (all but stMtnRequestSingleMotion) are
 * original too. Every other name here is inferred from the code; the names of the other functions
 * that the game calls follow the original ones. A control owns an array of players, each of
 * which plays one motion, and the tree of nodes that the motions move. Players are addressed by an
 * id: a table maps an id to the index of its player, or to -1 when the id names no player. */

/* The flags of stMtnControlWorkFlag, and what it does with one. The motion viewer of the E3 2005
 * prototype (G9SJ8P) prints each of its calls with these enumerators (0x800F9764 to 0x800FAB84
 * there). It has none for the flags 3 to 6, 8 to 10 and 15. */
enum {
    ST_MTN_FLG_NOTMOVE = 0,
    ST_MTN_FLG_LOOP = 1,
    ST_MTN_FLG_PLACE = 2,
    ST_MTN_FLG_MIRROR = 7,
    ST_MTN_FLG_Y_MOVE = 11,
    ST_MTN_FLG_CALCMAT_SKIP = 12,
    ST_MTN_FLG_REFLECT_LASTMOVED = 13,
    ST_MTN_FLG_PUSH_ALL = 14
};
enum {
    ST_MTN_FLAG_CTRL_SET = 0,
    ST_MTN_FLAG_CTRL_READ = 1, /* changes nothing (name inferred) */
    ST_MTN_FLAG_CTRL_CLR = 2
};

/* Bits of MotionPlayer.stateFlags: what is requested of the player for the next step.
 * MotionFinalizeStep clears all of them at the end of the step (all names inferred). */
/* A motion, a frame, a speed or ratios of nodes are requested. The functions that store one of
 * these set this bit and the bit of the value; the step applies the values only when it is set. */
#define MOTION_PLAYER_REQUESTED 0x1
/* The motion starts at MotionPlayer.startPosition, or with the rotation in startMatrix, and not
 * where the control stands. Nothing in the game sets these two bits. */
#define MOTION_PLAYER_REQUEST_POSITION 0x2
#define MOTION_PLAYER_REQUEST_ROTATION 0x4
#define MOTION_PLAYER_REQUEST_START_FRAME 0x8
#define MOTION_PLAYER_REQUEST_END_FRAME 0x10
#define MOTION_PLAYER_REQUEST_CURRENT_FRAME 0x20
#define MOTION_PLAYER_REQUEST_SPEED 0x40
/* Set by stMtnRequestMotion and stMtnRequestSingleMotion, which store the motion id in
 * MotionPlayer.requestedMotionId, and by stMtnPrepareBlendWithTarget. */
#define MOTION_PLAYER_REQUEST_MOTION 0x100
/* The motion is blended in: set by stMtnPrepareBlendWithTarget with MotionBlend.requestedType. */
#define MOTION_PLAYER_REQUEST_BLEND 0x200

/* The bits that stMtnControlWorkFlag sets for the flags PLACE, MIRROR, LOOP and NOTMOVE. */
/* The same as MOTION_PLAYER_NOTMOVE (MotionUpdateTransforms). */
#define MOTION_PLAYER_PLACE 0x400
/* A motion that starts is mirrored unless it is a mirrored one by itself
 * (MotionStartRequestedMotion). */
#define MOTION_PLAYER_REQUEST_MIRROR 0x800
/* The player keeps its MOTION_PLAYER_LOOP or MOTION_PLAYER_NOTMOVE when its motion changes. */
#define MOTION_PLAYER_LOOP_CHANGED 0x1000
#define MOTION_PLAYER_NOTMOVE_CHANGED 0x4000
/* The factors and offsets that stMtnRequestNodeBlendRatio stored in MotionNodeEntry. */
#define MOTION_PLAYER_REQUEST_NODE_RATIOS 0x2000
/* A motion that starts without a blend ends the players that are listed before its own, unless this
 * bit is set (MotionProcessBlendTransitions). stMtnRequestMotion sets it. */
#define MOTION_PLAYER_KEEP_OTHERS 0x8000

/* Bits of MotionPlayer.flags (names inferred). UpdatePlayers clears those from 0x10000 on at the
 * start of each step. */
/* The movement of the motion's root is taken out again (MotionUpdateTransforms). */
#define MOTION_PLAYER_NOTMOVE 0x1
/* The motion starts again when it reaches its end (MotionAdvancePlayers). */
#define MOTION_PLAYER_LOOP 0x2
/* The player plays a motion: set by MotionStartRequestedMotion and cleared where the player is
 * taken out of the list. */
#define MOTION_PLAYER_ACTIVE 0x4
/* The motion is mirrored: MotionEvaluateTracks calls the mirror callbacks of the player's tracks
 * after their evaluate callbacks. */
#define MOTION_PLAYER_MIRROR 0x8
/* Some nodes change the ratio of the player's blend (MotionNodeEntry). */
#define MOTION_PLAYER_NODE_RATIOS 0x10
/* The motion has started in this step. */
#define MOTION_PLAYER_STARTED 0x10000
/* The current frame was set for this step, by the start of the motion, by a request or by a limit:
 * the speed of the range counts as 0 (MotionAdvancePlayers, stMtnGetEvent). */
#define MOTION_PLAYER_ZERO_SPEED 0x20000
/* The current frame has moved against the direction of the playback, or the direction has changed:
 * MotionAdvancePlayers makes the curves search their keys anew (MotionResetPlayerCurves). */
#define MOTION_PLAYER_RESET_CURVES 0x40000
/* The player stands where its motion starts, at startPosition with startMatrix, so its matrix is
 * calculated from these. */
#define MOTION_PLAYER_AT_START 0x80000
/* The motion has started with MOTION_PLAYER_REQUEST_POSITION or MOTION_PLAYER_REQUEST_ROTATION. The
 * players that go on then keep the position or the rotation that the control had after the last
 * step (MotionUpdateTransforms). */
#define MOTION_PLAYER_POSITION_GIVEN 0x100000
#define MOTION_PLAYER_ROTATION_GIVEN 0x200000
/* The current frame reached the limit that the speed moves towards (endFrame for a non-negative
 * speed, startFrame otherwise), also when a looping motion starts again there
 * (MotionAdvancePlayers). Unless MOTION_PLAYER_ZERO_SPEED is set, the speed of the range that
 * stMtnGetEvent and stMtnGetEventData use then becomes currentFrame - previousFrame; with
 * MOTION_PLAYER_LOOP it grows by MOTION_LIMIT_EPSILON in its own direction instead, when
 * MotionPlayer.previousFrame is within that distance of the limit. */
#define MOTION_PLAYER_ENDED 0x400000
/* The blend of the type TRANS has ended (MotionAdvancePlayers). */
#define MOTION_PLAYER_BLEND_ENDED 0x800000
/* MotionFinalizeStep stores the matrix of the player in savedMatrix. */
#define MOTION_PLAYER_SAVE_MATRIX 0x1000000

/* Bits of _stMtnPlayWork.flags. */
/* The root of the motion moves in y as well (MotionAdvancePlayers, MotionUpdateTransforms,
 * MotionFinalizeStep). */
#define MOTION_CONTROL_Y_MOVE 0x1
/* MotionEvaluateNodes calculates the matrix of the root node only. */
#define MOTION_CONTROL_CALCMAT_SKIP 0x2
/* MotionFinalizeStep combines the movements of the motions in a blend of the type TRANS. */
#define MOTION_CONTROL_REFLECT_LASTMOVED 0x4
/* Makes MotionEvaluateTracks truncate the current frame of the range it hands to
 * MotionPlaybackSetRange to a whole number. */
#define MOTION_CONTROL_WHOLE_FRAMES 0x8
/* MotionFinalizeStep stores snapshotMatrix in savedSnapshotMatrix. */
#define MOTION_CONTROL_SAVE_SNAPSHOT 0x10000
/* Changes the player that stMtnPrepareBlendWithTarget takes (described there). */
#define MOTION_CONTROL_PUSH_ALL 0x1000000

/* The distance within which stMtnGetEvent and stMtnGetEventData treat MotionPlayer.previousFrame as
 * being at a limit, and the amount by which they then grow the speed (one .sdata2 constant,
 * 0.0001f, serves both). MotionApplyRangeRequest compares speeds, and the product of two speeds,
 * with the same value: a speed below it counts as not moving forwards and one above its negation as
 * not moving backwards (inferred). */
#define MOTION_LIMIT_EPSILON 0.0001f

/* A vector followed by a word that this code does not use (only the 0x10 stride is known). */
typedef struct MotionWorkVector {
    /* 0x00 */ Vector3 value;
    /* 0x0C */ float field_0x0C;
} MotionWorkVector;
CHECK_SIZEOF(MotionWorkVector, 0x10);

/* A node in the snapshot that a blend can start from (see MotionCaptureBlendSnapshot; name
 * inferred): its matrix relative to its parent, without the scale of the step for
 * MOTION_NODE_TRACK_400, and that scale, which is 1 for a node without the step. The step callbacks
 * receive it. */
typedef struct MotionTransformState {
    /* 0x00 */ Matrix34 matrix;
    /* 0x30 */ MotionWorkVector scale;
} MotionTransformState;
CHECK_SIZEOF(MotionTransformState, 0x40);

/* A transform of a control: the matrix that the last step has given a node, and its state in the
 * snapshot. */
typedef struct MotionTransform {
    /* 0x00 */ Matrix34 matrix;
    /* 0x30 */ MotionTransformState state;
} MotionTransform;
CHECK_SIZEOF(MotionTransform, 0x70);
CHECK_OFFSETOF(MotionTransform, matrix, 0x0);

/* What a node holds for one player (the entries of a node are indexed by the index of the player):
 * how the node changes the ratio with which the motion of the player is blended. A step multiplies
 * the ratio by the factor and adds the offset. stMtnRequestNodeBlendRatio requests the two; a reset
 * entry has 1 and 0. */
typedef struct MotionNodeEntry {
    /* 0x00 */ int isRatioChanged; /* the factor and the offset are in use */
    /* 0x04 */ int isRatioRequested;
    /* 0x08 */ float ratioFactor;
    /* 0x0C */ float ratioOffset;
    /* 0x10 */ float requestedRatioFactor;
    /* 0x14 */ float requestedRatioOffset;
    /* 0x18 */ unsigned char field_0x18[8];
} MotionNodeEntry;
CHECK_SIZEOF(MotionNodeEntry, 0x20);

/* The node callback receives the current matrix, its registered argument, and the pack node ID
 * (field names inferred from the call in MotionEvaluateNodes). The struct's name comes from the
 * DOL's RTTI string for MotionCallbackContainer's binding (boost::_mfi::mf1<void,
 * MotionCallbackContainer, _stMtnCallbackParam &>): DispatchMotionCallback passes its data to the
 * callback that holds such a binding (USA (GUPE8P) 0x80306F20..0x80306F68). */
typedef struct _stMtnCallbackParam {
    /* 0x00 */ Matrix34 *matrix;
    /* 0x04 */ void *argument;
    /* 0x08 */ unsigned int nodeId;
} _stMtnCallbackParam;
CHECK_SIZEOF(_stMtnCallbackParam, 0xC);

typedef void (*MotionNodeCallback)(_stMtnCallbackParam *data);

/* A node of the tree of a control: the functions that search or walk the tree go to the first child
 * of a node, which stands on the matrix of the node, and then to its next sibling, which stands on
 * the matrix of the same parent. Its definition is the node of the pack that the tree is built from
 * (MotionCreatePlayWorkFromPack starts at the root node of the pack entry and MotionInitNodes
 * stores each pack node here while it follows the links of the pack nodes); the functions here read
 * its id, and stMtnTranslate compares values[0] with 1 and tests the low three bits of values[1]
 * (MOTION_NODE_SCALED_TRACK). The flags of the node select its steps (see MotionNodeStep), with the
 * bits of values[1] that select the tracks. */
typedef struct MotionNode {
    /* 0x00 */ unsigned int flags;
    /* 0x04 */ unsigned char field_0x04[4];
    /* 0x08 */ struct MotionNodeStep *steps;
    /* 0x0C */ PackNode *definition;
    /* 0x10 */ MotionTransform *transform;
    /* 0x14 */ struct MotionBlend *blends;
    /* 0x18 */ MotionNodeEntry *entries;
    /* 0x1C */ MotionNodeCallback callback;
    /* 0x20 */ void *callbackArgument;
    /* 0x24 */ struct MotionNode *child;
    /* 0x28 */ struct MotionNode *sibling;
    /* 0x2C */ unsigned char field_0x2C[8];
} MotionNode;
CHECK_OFFSETOF(MotionNode, sibling, 0x28);
CHECK_SIZEOF(MotionNode, 0x34);

/* Bits of MotionBlend.flags (names inferred). */
/* The motion of the player is being blended with what is there without it. */
#define MOTION_BLEND_ACTIVE 0x1
/* The player has to make room for a motion that is blended in (stMtnPrepareBlendWithTarget): with
 * the next step the result of its group goes into the snapshot (MotionCaptureBlendSnapshot), and
 * the group leaves the list. The original calls this pushing (ST_MTN_FLG_PUSH_ALL). */
#define MOTION_BLEND_PUSHED 0x2

/* How the ratio of a blend changes. The motion viewer of the E3 2005 prototype prints the first
 * three enumerators (0x800FBA84 to 0x800FBAFC there); the name of the type is inferred. The PS2
 * release (SLUS-21261) keeps a type in one byte, as it does its other enums (0x1868D0). */
typedef enum MotionBlendType {
    /* The ratio grows from 0 to 1 within the frames of the blend (stMtnRequestBlendFrame), then the
     * motions before it end. */
    ST_MTN_BLEND_TYPE_TRANS = 0,
    /* The caller sets the ratio (stMtnRequestBlendRatio), and the motion runs at the speed at which
     * it lasts as long as the one that it is blended into. */
    ST_MTN_BLEND_TYPE_SYNC = 1,
    /* The caller sets the ratio. */
    ST_MTN_BLEND_TYPE_PARA = 2,
    /* The player has no blend (only in local variables; name inferred). */
    ST_MTN_BLEND_TYPE_NONE = 3
} MotionBlendType;

/* The values of a blend that a player keeps. MotionCreatePlayWorkFromPack allocates 0x2C bytes for
 * each player. */
typedef struct MotionBlend {
    /* 0x00 */ unsigned int flags;
    /* 0x04 */ MotionBlendType requestedType; /* for the blend that starts with the next step */
    /* 0x08 */ MotionBlendType type;
    /* 0x0C */ float requestedRatio;
    /* 0x10 */ float ratio; /* 1 for the player's motion alone, 0 for what is there without it */
    /* 0x14 */ unsigned char field_0x14[4];
    /* 0x18 */ float frames; /* the length of a blend of the type TRANS */
    /* 0x1C */ float speed;  /* what a step adds to elapsedFrames, times the speed factor */
    /* 0x20 */ float elapsedFrames;
    /* 0x24 */ unsigned char field_0x24[8];
} MotionBlend;
CHECK_OFFSETOF(MotionBlend, speed, 0x1C);
CHECK_SIZEOF(MotionBlend, 0x2C);

/* A node of the chain of tracks of a player: two callbacks, the link to the next node, and the data
 * of the track, which follows the node. MotionEvaluateTracks walks the chain once to call evaluate,
 * which reads the curves of the track, and, when the player has MOTION_PLAYER_MIRROR, a second time
 * to call mirror, which turns the result into that of the mirrored motion. A callback may be null:
 * mirror is for a MotionVectorTrack and where MotionLinkMirrorTracks clears it. */
typedef struct MotionTrackNode {
    /* 0x00 */ void (*evaluate)(void *data);
    /* 0x04 */ void (*mirror)(void *data);
    /* 0x08 */ struct MotionTrackNode *next;
    /* 0x0C */ unsigned int field_0x0C;
} MotionTrackNode;
CHECK_SIZEOF(MotionTrackNode, 0x10);

/* A player: the state of one motion in a control. The matrix is the one that the root node of the
 * tree stands on when the player plays its motion alone. MotionUpdateTransforms makes it one of the
 * world, and MotionFinalizeStep turns it back into one relative to the position and the rotation of
 * the control. There the rotation of savedMatrix also replaces its own, except in a step with
 * MOTION_PLAYER_SAVE_MATRIX, which saves the matrix (probably so that the errors of the calculation
 * do not add up). */
typedef struct MotionPlayer {
    /* 0x00 */ Matrix34 matrix;
    /* 0x30 */ Matrix34 savedMatrix;
    /* 0x60 */ Matrix34 startMatrix; /* the rotation that the motion starts with */
    /* 0x90 */ unsigned int flags;
    /* 0x94 */ unsigned int stateFlags;
    /* 0x98 */ float firstFrame;
    /* 0x9C */ float lastFrame;
    /* 0xA0 */ MotionRange range;
    /* 0xB0 */ MotionWorkVector startPosition;
    /* 0xC0 */ MotionWorkVector startRotation;    /* the angles of startMatrix, or 0 */
    /* 0xD0 */ MotionWorkVector lastRootPosition; /* rootPosition in the last step */
    /* 0xE0 */ MotionWorkVector rootPosition;     /* the translation of the root in the motion */
    /* 0xF0 */ MotionWorkVector rootMovement;     /* the difference of the two */
    /* 0x100 */ MotionRange requestedRange; /* stored by the stMtnRequest frame and speed setters */
    /* 0x110 */ unsigned short requestedMotionId;
    /* 0x112 */ unsigned char field_0x112[0xE];
    /* 0x120 */ MotionBlend *blend;
    /* 0x124 */ MotionTrackNode *tracks;
    /* 0x128 */ unsigned short motionId;
    /* 0x12A */ unsigned char field_0x12A[2];
    /* 0x12C */ float previousFrame; /* the current frame of the range before the step */
} MotionPlayer;
CHECK_SIZEOF(MotionPlayer, 0x130);

/* The players of a control in three lists of indices; -1 stands for no player. The step callbacks
 * receive this block (name inferred). listedIndices has the players that are in use, in the order
 * in which their motions are blended. blendTargets has the player that a player is blended into, or
 * -1 for the result of all: at the index of the player for its blend and count places further on
 * for the one that is requested. */
typedef struct MotionPlayerList {
    /* 0x00 */ int count;
    /* 0x04 */ int *listedIndices; /* 2 * count entries, as in blendTargets */
    /* 0x08 */ int *playerIndexOfId;
    /* 0x0C */ int *blendTargets;
} MotionPlayerList;
CHECK_SIZEOF(MotionPlayerList, 0x10);

/* The control. The original names it _stMtnPlayWork: the code at 0x80160DA4 wraps the result of
 * stMtnCreatePlayWork in a shared_ptr with the deleter stMtnDestroyPlayWork, and the RTTI of that
 * shared_ptr's count names "boost::detail::sp_counted_base_impl<_stMtnPlayWork *, void
 * (*)(_stMtnPlayWork *)>"; MotionCreatePlayWorkFromPack reports "Cannot get PlayWork.\n". */
typedef struct _stMtnPlayWork {
    /* 0x00 */ int transformCount;
    /* 0x04 */ MotionTransform *transforms;
    /* 0x08 */ PackEntryInfo *info;
    /* 0x0C */ MotionNode *rootNode;
    /* 0x10 */ MotionPlayer *players;
    /* 0x14 */ unsigned int flags;
    /* 0x18 */ unsigned char field_0x18[8];
    /* 0x20 */ MotionPlayerList playerList;
    /* 0x30 */ Matrix34 snapshotMatrix;        /* what the first listed player is blended with */
    /* 0x60 */ Matrix34 savedSnapshotMatrix;   /* see MotionPlayer.savedMatrix */
    /* 0x90 */ Matrix34 matrix;                /* the rotation that the motion is placed with */
    /* 0xC0 */ Matrix34 lastMatrix;            /* the same at the end of the last step */
    /* 0xF0 */ MotionWorkVector position;      /* where the motion stands; a step moves it */
    /* 0x100 */ MotionWorkVector rotation;     /* the angles of the matrix, or 0 */
    /* 0x110 */ MotionWorkVector lastPosition; /* the two at the end of the last step */
    /* 0x120 */ MotionWorkVector lastRotation;
    /* 0x130 */ MotionWorkVector rootPosition; /* where the last step has put the root node */
    /* 0x140 */ MotionWorkVector movement;     /* of the last step */
    /* 0x150 */ MotionWorkVector translation;  /* by stMtnTranslate since the last step */
} _stMtnPlayWork;
CHECK_SIZEOF(_stMtnPlayWork, 0x160);
CHECK_OFFSETOF(_stMtnPlayWork, playerList, 0x20);
CHECK_OFFSETOF(_stMtnPlayWork, matrix, 0x90);
CHECK_OFFSETOF(_stMtnPlayWork, position, 0xF0);

/* The fixed matrix-step payload: a pointer to its scale, translation or rotation vector. */
typedef struct MotionStaticStepData {
    /* 0x00 */ const Vector3 *value;
} MotionStaticStepData;
CHECK_SIZEOF(MotionStaticStepData, 0x4);

/* A full turn in the 16-bit angle units that the rotation steps truncate their angles to, and in
 * radians. */
#define MOTION_ANGLE_UNITS_PER_TURN 65536.0f
#define MOTION_RADIANS_PER_TURN 6.2831855f
#define MOTION_RADIANS_TO_UNITS(radians)                                                           \
    ((int)(MOTION_ANGLE_UNITS_PER_TURN * (radians) / MOTION_RADIANS_PER_TURN))
/* Only the low 16 bits of the units count. */
#define MOTION_UNITS_TO_RADIANS(units)                                                             \
    (MOTION_RADIANS_PER_TURN * ((units) & 0xFFFF) / MOTION_ANGLE_UNITS_PER_TURN)

/* The angles of a rotation step in whole units (names inferred). */
typedef struct MotionAngles {
    /* 0x0 */ int x;
    /* 0x4 */ int y;
    /* 0x8 */ int z;
} MotionAngles;
CHECK_SIZEOF(MotionAngles, 0xC);

/* Selected by MotionEvaluateTracks from the direction of the playback: the evaluators of a curve
 * cursor (two that return a float and one that returns two). */
typedef float (*MotionCurveEvaluator)(MotionKeyCursor *cursor);
typedef void (*MotionCurveBothEvaluator)(float *value, float *slope, MotionKeyCursor *cursor);

/* Three curves, one for each component of a vector, and the vector that they are evaluated
 * into. */
typedef struct MotionVectorTrack {
    /* 0x00 */ Vector3 value;
    /* 0x0C */ float field_0x0C;
    /* 0x10 */ MotionKeyCursor curves[3];
} MotionVectorTrack;
CHECK_SIZEOF(MotionVectorTrack, 0xD0);

/* The options of a vector track are a node of the pack (see MotionNode). Bits 0x1, 0x2 and 0x4 of
 * its values[3] negate the x, y and z of the vector; bits 0x8, 0x10 and 0x20 reflect them about
 * rows[1][0], rows[1][1] and rows[1][2]. */
#define MOTION_AXIS_NEGATE_X 0x1
#define MOTION_AXIS_NEGATE_Y 0x2
#define MOTION_AXIS_NEGATE_Z 0x4
#define MOTION_AXIS_REFLECT_X 0x8
#define MOTION_AXIS_REFLECT_Y 0x10
#define MOTION_AXIS_REFLECT_Z 0x20

/* Three tracks keep the options, at 0x10 or 0x14; two of them have curves that use them. The track
 * creator MotionInitTracks stores there the pack node whose values[1] selects the tracks it
 * creates, and steps 0xF0 bytes past either curve track node (the node and 0xE0 bytes of data). */

/* The bits of values[1] for which MotionInitTracks creates the track of
 * MotionEvalScaledVectorTrack and MotionMirrorScaledVectorTrack (MotionScaledVectorTrack) and the
 * track of MotionEvalReflectedVectorTrack and MotionMirrorReflectedVectorTrack
 * (MotionReflectedVectorTrack). Bit 0x40 (MOTION_NODE_TRACK_40) takes precedence over the
 * reflected-track bits: it selects the track of the empty MotionEvalEmptyTrack and
 * MotionMirrorEmptyTrack instead. The groups 0x400 and 0x380 select further steps of a node (see
 * MotionNodeStep; meaning unknown). */
#define MOTION_NODE_SCALED_TRACK 0x7
#define MOTION_NODE_REFLECTED_TRACK 0x38
#define MOTION_NODE_TRACK_40 0x40
#define MOTION_NODE_TRACK_380 0x380
#define MOTION_NODE_TRACK_400 0x400

/* The mirror of a node (names inferred): for a node with bit 0x8000 of values[3],
 * MotionLinkMirrorTracks copies the name of the node, replaces the "l" of its first "_l" with "r"
 * and looks up the node of that name. In the node's scaled track, and in its reflected track unless
 * either node has bit 0x40 of values[1], it stores the mirror node (mirrorOptions) and the mirror's
 * corresponding track node (mirrorTrackNode, whose data follows it), installs
 * MotionSwapMirrorScaledVectorTrack (scaled) or MotionSwapMirrorReflectedVectorTrack (reflected) as
 * the mirror callback of the track and clears that of the mirror's track node. Those callbacks use
 * the mirror's track only when the mirror node has a track of the same kind. */

/* The track of MotionEvalScaledVectorTrack and MotionMirrorScaledVectorTrack (name inferred): a
 * factor at 0x10 that scales the vector when it is positive, and the options that
 * MotionMirrorScaledVectorTrack negates the vector by at 0x14. */
typedef struct MotionScaledVectorTrack {
    /* 0x00 */ Vector3 value;
    /* 0x0C */ float field_0x0C;
    /* 0x10 */ float scale;
    /* 0x14 */ PackNode *options;
    /* 0x18 */ PackNode *mirrorOptions;
    /* 0x1C */ MotionTrackNode *mirrorTrackNode;
    /* 0x20 */ MotionKeyCursor curves[3];
} MotionScaledVectorTrack;
CHECK_OFFSETOF(MotionScaledVectorTrack, options, 0x14);
CHECK_SIZEOF(MotionScaledVectorTrack, 0xE0);

/* The track of MotionEvalReflectedVectorTrack and MotionMirrorReflectedVectorTrack (name
 * inferred): the options that MotionMirrorReflectedVectorTrack reflects the vector by at 0x10.
 * MotionInitTracks also stores the options at 0x10 for the track of the empty MotionEvalEmptyTrack
 * and MotionMirrorEmptyTrack. */
typedef struct MotionReflectedVectorTrack {
    /* 0x00 */ Vector3 value;
    /* 0x0C */ float field_0x0C;
    /* 0x10 */ PackNode *options;
    /* 0x14 */ PackNode *mirrorOptions;
    /* 0x18 */ MotionTrackNode *mirrorTrackNode;
    /* 0x1C */ unsigned char field_0x1C[4];
    /* 0x20 */ MotionKeyCursor curves[3];
} MotionReflectedVectorTrack;
CHECK_OFFSETOF(MotionReflectedVectorTrack, options, 0x10);
CHECK_SIZEOF(MotionReflectedVectorTrack, 0xE0);

/* An access view (names inferred) of the data of a track in a step: which member applies depends
 * on the step (see MotionNodeStep). */
typedef union MotionStepTrackData {
    MotionVectorTrack *vector;
    MotionScaledVectorTrack *scaled;
    MotionReflectedVectorTrack *reflected;
} MotionStepTrackData;
CHECK_SIZEOF(MotionStepTrackData, 0x4);

/* The track of a player in a step of a node: its data, whose kind depends on the step, and the
 * player's blend state. */
typedef struct MotionStepTrack {
    /* 0x00 */ MotionStepTrackData data;
    /* 0x04 */ MotionBlend *state;
} MotionStepTrack;
CHECK_SIZEOF(MotionStepTrack, 0x8);

/* The data of a step of a node, after its header: for a step with tracks, two words and the tracks
 * (see MotionNodeStep); for a step without, a MotionStaticStepData. Its layout depends on the step;
 * the callback of the step knows it.
 *
 * The callbacks of steps with tracks do not use these members: they move their data pointer past
 * the two words one at a time. The Xbox release stores the moved pointer back into the parameter
 * each time (0x36BC74 and 0x36BC85 in its version of MotionStepSingleDynamicTranslate). */
typedef struct MotionDynamicStepData {
    /* 0x00 */ MotionPlayerList *playerList;
    /* 0x04 */ MotionTransformState *state;
    /* 0x08 */ MotionStepTrack tracks[1];
} MotionDynamicStepData;
CHECK_SIZEOF(MotionDynamicStepData, 0x10);

/* A step of a node (partial layout, names inferred): MotionEvaluateNodes walks a node's steps and
 * calls each non-null apply callback on the data that follows the header of the step, at 0x08
 * (null apply slots are skipped, such as an unassigned type-4 translation step). The flags of the
 * node say which steps the node has, in this order: a step for MOTION_NODE_TRACK_400, then always
 * three steps for the bits MOTION_NODE_SCALED_TRACK, MOTION_NODE_TRACK_40 or
 * MOTION_NODE_REFLECTED_TRACK, and MOTION_NODE_TRACK_380. A step selected by its bits has one
 * track for each player at 0x10: a MotionScaledVectorTrack for MOTION_NODE_SCALED_TRACK, a
 * MotionReflectedVectorTrack for MOTION_NODE_TRACK_40 or MOTION_NODE_REFLECTED_TRACK and a
 * MotionVectorTrack for MOTION_NODE_TRACK_400 and MOTION_NODE_TRACK_380. MotionResetNodeCurves and
 * MotionResetPlayerTracks skip the step of MOTION_NODE_TRACK_40. */
typedef struct MotionNodeStep {
    /* 0x00 */ void (*apply)(void *data);
    /* 0x04 */ struct MotionNodeStep *next;
    /* 0x08 */ MotionDynamicStepData data;
} MotionNodeStep;
CHECK_OFFSETOF(MotionNodeStep, data, 0x08);
/* A view with one track: a step has one track for each player. */
CHECK_SIZEOF(MotionNodeStep, 0x18);

/* The two-word header is shared by fixed and per-player steps. Fixed steps store one pack-row
 * pointer; dynamic steps store the player list, the state of the node, and one track per player. */
typedef struct MotionStaticStep {
    /* 0x00 */ void (*apply)(void *data);
    /* 0x04 */ MotionNodeStep *next;
    /* 0x08 */ MotionStaticStepData data;
} MotionStaticStep;
CHECK_SIZEOF(MotionStaticStep, 0xC);

/* Only the translation step of a type-4 pack node has this trailer, after its player tracks: the
 * translations of the node's child and, when that is of type 4 too, of the child's own child.
 * Nothing in the game reads it. */
typedef struct MotionStepExtra {
    /* 0x00 */ MotionTransform *transform;
    /* 0x04 */ const float *childOffset;
    /* 0x08 */ const float *grandchildOffset;
} MotionStepExtra;
CHECK_SIZEOF(MotionStepExtra, 0xC);

typedef struct MotionVectorTrackStorage {
    /* 0x00 */ MotionTrackNode node;
    /* 0x10 */ MotionVectorTrack data;
} MotionVectorTrackStorage;
CHECK_SIZEOF(MotionVectorTrackStorage, 0xE0);

typedef struct MotionScaledTrackStorage {
    /* 0x00 */ MotionTrackNode node;
    /* 0x10 */ MotionScaledVectorTrack data;
} MotionScaledTrackStorage;
CHECK_SIZEOF(MotionScaledTrackStorage, 0xF0);

typedef struct MotionReflectedTrackStorage {
    /* 0x00 */ MotionTrackNode node;
    /* 0x10 */ MotionReflectedVectorTrack data;
} MotionReflectedTrackStorage;
CHECK_SIZEOF(MotionReflectedTrackStorage, 0xF0);

extern "C" {

/* Internal helpers of MotionControl.cpp (names and prototypes inferred from their implementations
 * and callers). */
void MotionUpdateTransforms(_stMtnPlayWork *control);
void MotionEvaluateNodes(_stMtnPlayWork *control, MotionNode *node);
void MotionFinalizeStep(_stMtnPlayWork *control);
void MotionEvaluateTracks(_stMtnPlayWork *control);
void MotionAdvancePlayers(_stMtnPlayWork *control);
void MotionApplyPlayerRequests(_stMtnPlayWork *control);
void MotionInstallBlendSteps(MotionNode *node);
void MotionInstallSingleSteps(MotionNode *node);
void MotionSyncBlendRootOffset(_stMtnPlayWork *control, int playerIndex);
void MotionEvalRootTrack(Vector3 *result, MotionPlayer *player, MotionRange *range, int reset);
void MotionStartRequestedMotion(_stMtnPlayWork *control, int playerIndex);
void MotionProcessBlendTransitions(_stMtnPlayWork *control);
void MotionCaptureBlendSnapshot(_stMtnPlayWork *control);
void MotionCaptureNodeStates(_stMtnPlayWork *control, MotionNode *node);
void MotionSyncBlendRequest(_stMtnPlayWork *control, int index);
void MotionResetNodeCurves(MotionNode *node, int playerIndex);
void MotionResetPlayerTracks(MotionNode *node, int playerIndex);
_stMtnPlayWork *MotionCreatePlayWorkFromPack(PackEntryInfo *info, int playerCount);
void MotionInitNodes(_stMtnPlayWork *control, MotionNode **nextNode, MotionBlend *blends,
                     MotionNodeEntry **nextEntries, MotionTransform **nextTransform,
                     MotionTrackNode **tracks, PackNode *definition);
void MotionLinkMirrorTracks(PackNode *node, PackNode *root, MotionTrackNode **track,
                            MotionTrackNode *firstTrack);
PackNode *MotionFindPackNodeAndTrack(PackNode *node, MotionTrackNode **track, unsigned int id);
void MotionInitTracks(MotionTrackNode **next, MotionTrackNode **last, PackNode *node);
int MotionRequestNodeBlendRatio(const MotionNode *node, int playerIndex, unsigned int nodeId,
                                float factor, float offset);
int MotionSetNodeCallback(MotionNode *node, unsigned int nodeId, MotionNodeCallback callback,
                          void *argument);
MotionTransform *MotionFindNodeTransform(const MotionNode *node, unsigned int nodeId);

/* The functions that MotionBlendMatrixRotation calls, defined in Game/fn_80420724.cpp (names and
 * behaviour inferred): the rotation of a matrix as a quaternion, spherical linear interpolation
 * from the rotation of b (t = 0) to the rotation of a (t = 1, yielding -a when their dot product
 * is negative to take the shorter arc; it always returns 1, which the caller ignores), and the
 * rotation matrix of a quaternion. */
void MotionMatrixToQuat(Quat *quaternion, const Matrix34 *matrix);
int MotionQuatSlerp(Quat *result, const Quat *a, const Quat *b, float t);
void MotionQuatToMatrix(Matrix34 *matrix, const Quat *quaternion);

int stMtnControlWorkFlag(_stMtnPlayWork *control, int id, int flag, int action);
int stMtnPrepareBlendWithTarget(_stMtnPlayWork *control, MotionBlendType type, int target,
                                int last);
int stMtnAbortBlend(_stMtnPlayWork *control, int id);
void stMtnRequestMotion(_stMtnPlayWork *control, int id, unsigned short motionId);
void stMtnRequestSingleMotion(_stMtnPlayWork *control, unsigned short motionId);
void stMtnRequestBlendRatio(_stMtnPlayWork *control, int id, float ratio);
void stMtnRequestBlendSpeed(_stMtnPlayWork *control, int id, float speed);
void stMtnRequestBlendFrame(_stMtnPlayWork *control, int id, float frames);
void stMtnRequestFrameSpeed(_stMtnPlayWork *control, int id, float speed);
void stMtnRequestCurrentFrame(_stMtnPlayWork *control, int id, float frame);
void stMtnRequestEndFrame(_stMtnPlayWork *control, int id, float frame);
void stMtnRequestStartFrame(_stMtnPlayWork *control, int id, float frame);

float stMtnSetSpeedFactor(float scale);
int stMtnSetNodeCallback(_stMtnPlayWork *control, unsigned int nodeId, MotionNodeCallback callback,
                         void *argument);
int stMtnGetPlayerCount(_stMtnPlayWork *control);
int stMtnGetEvent(_stMtnPlayWork *control, int id, unsigned short *eventId, void **payload,
                  int repeats);
int stMtnGetEventData(_stMtnPlayWork *control, int id, unsigned short eventId, void *destination,
                      int repeats);
void stMtnTranslate(_stMtnPlayWork *control, const Vector3 *offset);
unsigned short stMtnGetMotionId(_stMtnPlayWork *control, int id);
void stMtnGetRange(_stMtnPlayWork *control, int id, MotionRange *range);
void stMtnGetMovement(_stMtnPlayWork *control, Vector3 *vector);
void stMtnGetRotation(_stMtnPlayWork *control, Vector3 *vector);
void stMtnGetPosition(_stMtnPlayWork *control, Vector3 *vector);
MotionTransform *stMtnGetNodeTransform(_stMtnPlayWork *control, unsigned int nodeId);
void stMtnUpdatePlayWork(_stMtnPlayWork *control);
void stMtnRequestNodeBlendRatio(_stMtnPlayWork *control, int id, unsigned int nodeId, float factor,
                                float offset);

void stMtnSetMatrix(_stMtnPlayWork *control, const Matrix34 *matrix);
void stMtnSetRotationMatrix(_stMtnPlayWork *control, const Matrix34 *matrix);
void stMtnSetPositionAndRotation(_stMtnPlayWork *control, const Vector3 *position,
                                 const Vector3 *rotation, int rotationOrder);

int MotionApplyRangeRequest(MotionRange *range, MotionRange *request, float firstFrame,
                            float lastFrame);
void MotionResetPlayerCurves(_stMtnPlayWork *control, int playerIndex);
void MotionResetTreeCurves(MotionNode *node, int playerIndex);
int MotionBindMotion(_stMtnPlayWork *control, int playerIndex, unsigned short motionId);
void MotionBindMotionCurves(_stMtnPlayWork *control, PackNode *definition, int playerIndex,
                            unsigned short motionId, float scale);
void stMtnDestroyPlayWork(_stMtnPlayWork *control);
_stMtnPlayWork *stMtnCreatePlayWork(unsigned int id, int playerCount);
void MotionCalcTreeSizes(int *trackBytes, int *nodeBytes, int *transformCount, int playerCount,
                         PackNode *node);
/* MotionResetNodeBlendRatios, MotionResetRequestedNodeBlendRatios and MotionApplyNodeBlendRatios
 * walk the tree below (and including) a node and change only the entries of its nodes, not the
 * nodes. MotionFindNode returns the node of an id in that tree, or null. */
void MotionResetNodeBlendRatios(const MotionNode *node, int playerIndex);
void MotionResetRequestedNodeBlendRatios(const MotionNode *node, int playerIndex);
void MotionApplyNodeBlendRatios(const MotionNode *node, int playerIndex);
MotionNode *MotionFindNode(MotionNode *node, unsigned int nodeId);

/* Node step, track evaluation/mirror, and matrix blend helpers internal to MotionControl.cpp
 * (all names inferred from their implementations). */
void MotionStepBlendDynamicPreScale(void *data);
void MotionStepBlendDynamicScale(void *data);
void MotionStepBlendDynamicRotate(void *data);
void MotionStepBlendDynamicTranslate(void *data);
void MotionStepBlendMatrixDynamicPreScale(void *data);
void MotionStepBlendMatrixDynamicScale(void *data);
void MotionStepBlendMatrixDynamicRotate(void *data);
void MotionStepBlendMatrixDynamicTranslate(void *data);
void MotionStepBlendMatrixStaticScale(void *data);
void MotionStepBlendMatrixStaticRotate(void *data);
void MotionStepBlendMatrixStaticTranslate(void *data);
void MotionStepSingleDynamicScale(void *data);
void MotionStepSingleDynamicRotate(void *data);
void MotionStepSingleDynamicTranslate(void *data);
void MotionStepBlendStaticScale(void *data);
void MotionStepBlendStaticRotate(void *data);
void MotionStepBlendStaticTranslate(void *data);
void MotionStepSingleStaticScale(void *data);
void MotionStepSingleStaticRotate(void *data);
void MotionStepSingleStaticTranslate(void *data);
/* The empty callbacks ignore their data: MotionStepEmpty is the callback of a step without tracks
 * (MotionInitNodes installs it in place of MotionStepSingleStaticRotate for a node whose values[4]
 * is 6); MotionMirrorEmptyTrack and MotionEvalEmptyTrack sit in track slots. */
void MotionStepEmpty(void *data);
void MotionMirrorEmptyTrack(void *data);
void MotionSwapMirrorReflectedVectorTrack(void *data);
void MotionMirrorReflectedVectorTrack(void *data);
void MotionSwapMirrorScaledVectorTrack(void *data);
void MotionMirrorScaledVectorTrack(void *data);
void MotionEvalReciprocalVectorTrack(void *data);
void MotionEvalVectorTrack(void *data);
void MotionEvalEmptyTrack(void *data);
void MotionEvalReflectedVectorTrack(void *data);
void MotionEvalScaledVectorTrack(void *data);
/* Blends two matrices (behaviour inferred): t = 0 gives b and t = 1 gives a. */
void MotionBlendMatrix(Matrix34 *result, Matrix34 *a, Matrix34 *b, float t);
void MotionBlendMatrixRotation(Matrix34 *result, const Matrix34 *a, const Matrix34 *b, float t);
}

/* Returns whether player 0 of control is currently playing motionId (name inferred).
 * Matching workaround: no out-of-line copy is retained in any region. Converting the motion id
 * argument to unsigned short orders the id computation before the stMtnGetMotionId call and gives
 * it an inlined-parameter register order across five sites in USA (GUPE8P):
 * BlackDoomCtrlUnit_AlterEgo::Update (0x802BFD84, 0x802C018C, 0x802C0568),
 * BlackBull0210CtrlUnit_MoveMotion::Update (0x80232120), and
 * BlackBull0412CtrlUnit_MoveMotion::Update (0x8026D9D4). A plain (u16) cast lets MWCC call
 * stMtnGetMotionId first or emit extra instructions (AlterEgo::Update 1009 vs 1006 words,
 * BlackBull0210 12 differing words, BlackBull0412 141 vs 142 words). Revisit if the original
 * motion-control or boss motion-check helper is recovered. */
inline bool IsMotionPlaying(_stMtnPlayWork *control, unsigned short motionId) {
    return stMtnGetMotionId(control, 0) == motionId;
}

#endif
