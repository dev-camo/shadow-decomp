/* AdvReal::Synopsis::Phase (file name inferred from the namespace/class name, as for
 * Game/AdvRealMovie.cpp): the "story so far" screen of the CSD project csdFiles/Synopsis. It
 * scrolls text lines up the screen, fades each line in and out and plays its voice, then continues
 * the story. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/AdvRealSynopsis.h"
#include "Game/CSD/csdmProject.h"
#include "Game/CSD/csdmScene.h"
#include "Game/Singleton.h"
#include "Game/StageManager.h"
#include "Game/StageSequenceManager.h"
#include "Game/TCsdSystem.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/TPjsSceneTour.h"
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/UnkObject_801E59B8.h"
#include "Game/UnkObject_802B585C.h"
#include "Game/UnkObject_802B7534.h"
#include "Game/UnkObject_802BF214.h"
#include "Game/UnkSoundManager_80053164.h"
#include "Game/fn_802062FC.h"
#include "Game/fn_802B7CC0.h"
#include "Game/fn_802C8308.h"
#include <cstring>
#include <dolphin/types.h>
#include "layout_check.h"

using Chao::CSD::CNode;
using Chao::CSD::CSceneList;
using Chao::CSD::RCPtr;
using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

namespace AdvReal {
namespace Synopsis {

/* The lines of one stage of the route (names inferred from their use in
 * phaseImpl::fn_80340EFC). */
struct StageLines {
    /* 0x00 */ u8 fixed;     /* nonzero: lines[0] is the line whatever the route */
    /* 0x01 */ s8 branch;    /* the lines index that the next stage selects in this one */
    /* 0x02 */ s8 pattern;   /* the pattern of the scene's "bg" node while the lines show */
    /* 0x04 */ s16 lines[8]; /* the first text id of each branch's three lines, -1 for none */
};
CHECK_SIZEOF(StageLines, 0x14);

/* A line's voice (0 for none) and its duration in seconds, by speech language (0 Japanese,
 * 1 English; see UnkLanguage_801DF6A0::field_0x4). */
struct LineVoice {
    /* 0x00 */ s16 voice;
    /* 0x04 */ float duration[2];
};
CHECK_SIZEOF(LineVoice, 0xC);

/* The lines of each final stage of the route (record numbers 6 to 44, see
 * UnkObject_801E5614::field_0x4): up to three text ids, 0 ending the list. */
static s16 s_routeLines[39][3] = {
    {6373, 6374, 6375}, /* stage 6 */
    {6373, 6374, 6375}, /* stage 7 */
    {6373, 6374, 6375}, /* stage 8 */
    {6376, 6377, 6378}, /* stage 9 */
    {6376, 6377, 6378}, /* stage 10 */
    {6376, 6377, 6378}, /* stage 11 */
    {6379, 6380, 0},    /* stage 12 */
    {6379, 6380, 0},    /* stage 13 */
    {6379, 6380, 0},    /* stage 14 */
    {6379, 6380, 0},    /* stage 15 */
    {6379, 6380, 0},    /* stage 16 */
    {6381, 6382, 0},    /* stage 17 */
    {6381, 6382, 0},    /* stage 18 */
    {6381, 6382, 0},    /* stage 19 */
    {6381, 6382, 0},    /* stage 20 */
    {6381, 6382, 0},    /* stage 21 */
    {6383, 6384, 0},    /* stage 22 */
    {6383, 6384, 0},    /* stage 23 */
    {6383, 6384, 0},    /* stage 24 */
    {6383, 6384, 0},    /* stage 25 */
    {6383, 6384, 0},    /* stage 26 */
    {0, 0, 0},          /* stage 27 */
    {6373, 6374, 6375}, /* stage 28 */
    {6376, 6377, 6378}, /* stage 29 */
    {6379, 6380, 0},    /* stage 30 */
    {6379, 6380, 0},    /* stage 31 */
    {6379, 6380, 0},    /* stage 32 */
    {6381, 6382, 0},    /* stage 33 */
    {6381, 6382, 0},    /* stage 34 */
    {6385, 0, 0},       /* stage 35 */
    {6385, 0, 0},       /* stage 36 */
    {6385, 0, 0},       /* stage 37 */
    {6385, 0, 0},       /* stage 38 */
    {6385, 0, 0},       /* stage 39 */
    {6385, 0, 0},       /* stage 40 */
    {6385, 0, 0},       /* stage 41 */
    {6385, 0, 0},       /* stage 42 */
    {6385, 0, 0},       /* stage 43 */
    {6385, 0, 0},       /* stage 44 */
};

/* The lines of each stage of the route (record numbers 5 to 43). */
static StageLines s_stageLines[39] = {
    {0, 0, 0, {6390, 6386, 6394, -1, -1, -1, -1, -1}},        /* stage 5 */
    {0, 0, 1, {6438, 6442, -1, -1, -1, -1, -1, -1}},          /* stage 6 */
    {0, 1, 2, {6418, 6414, 6422, -1, -1, -1, -1, -1}},        /* stage 7 */
    {0, 2, 3, {-1, 6398, 6402, -1, -1, 6398, -1, 6402}},      /* stage 8 */
    {0, 0, 4, {6462, 6458, 6466, -1, -1, 6462, 6458, 6466}},  /* stage 9 */
    {0, 1, 5, {-1, 6486, 6482, 6490, -1, -1, -1, -1}},        /* stage 10 */
    {0, 2, 6, {-1, -1, 6474, 6470, 6478, -1, -1, -1}},        /* stage 11 */
    {0, 0, 7, {6406, 6410, -1, -1, -1, -1, -1, -1}},          /* stage 12 */
    {0, 1, 8, {6518, 6514, 6522, -1, -1, 6518, 6514, 6522}},  /* stage 13 */
    {0, 2, 9, {-1, 6430, 6426, 6434, -1, -1, -1, -1}},        /* stage 14 */
    {0, 3, 10, {-1, -1, 6450, 6446, 6454, 6450, 6446, 6454}}, /* stage 15 */
    {0, 4, 11, {-1, -1, -1, 6494, 6498, 6494, -1, 6498}},     /* stage 16 */
    {0, 0, 12, {6530, 6526, -1, -1, -1, 6530, 6526, -1}},     /* stage 17 */
    {0, 1, 13, {6564, 6560, 6568, -1, -1, -1, -1, -1}},       /* stage 18 */
    {0, 2, 14, {-1, 6506, 6502, 6510, -1, 6506, 6502, 6510}}, /* stage 19 */
    {0, 3, 15, {-1, -1, 6538, 6534, 6542, -1, -1, -1}},       /* stage 20 */
    {0, 4, 16, {-1, -1, -1, 6546, 6550, -1, -1, -1}},         /* stage 21 */
    {0, 0, 17, {-1, -1, -1, -1, -1, 6572, -1, 6575}},         /* stage 22 */
    {0, 1, 18, {-1, -1, -1, -1, -1, 6584, -1, 6587}},         /* stage 23 */
    {0, 2, 19, {-1, -1, -1, -1, -1, 6578, -1, 6581}},         /* stage 24 */
    {0, 3, 20, {-1, -1, -1, -1, -1, 6554, -1, 6557}},         /* stage 25 */
    {0, 4, 21, {-1, -1, -1, -1, -1, 6590, -1, 6593}},         /* stage 26 */
    {0, 0, -1, {-1, -1, -1, -1, -1, -1, -1, -1}},             /* stage 27 */
    {1, 0, 3, {6596, -1, -1, -1, -1, -1, -1, -1}},            /* stage 28 */
    {1, 0, 4, {6604, -1, -1, -1, -1, -1, -1, -1}},            /* stage 29 */
    {1, 0, 8, {6616, -1, -1, -1, -1, -1, -1, -1}},            /* stage 30 */
    {1, 0, 10, {6608, -1, -1, -1, -1, -1, -1, -1}},           /* stage 31 */
    {1, 0, 11, {6600, -1, -1, -1, -1, -1, -1, -1}},           /* stage 32 */
    {1, 0, 12, {6620, -1, -1, -1, -1, -1, -1, -1}},           /* stage 33 */
    {1, 0, 14, {6612, -1, -1, -1, -1, -1, -1, -1}},           /* stage 34 */
    {1, 0, -1, {-1, -1, -1, -1, -1, -1, -1, -1}},             /* stage 35 */
    {1, 0, -1, {-1, -1, -1, -1, -1, -1, -1, -1}},             /* stage 36 */
    {1, 0, -1, {-1, -1, -1, -1, -1, -1, -1, -1}},             /* stage 37 */
    {1, 0, -1, {-1, -1, -1, -1, -1, -1, -1, -1}},             /* stage 38 */
    {1, 0, -1, {-1, -1, -1, -1, -1, -1, -1, -1}},             /* stage 39 */
    {1, 0, -1, {-1, -1, -1, -1, -1, -1, -1, -1}},             /* stage 40 */
    {1, 0, -1, {-1, -1, -1, -1, -1, -1, -1, -1}},             /* stage 41 */
    {1, 0, -1, {-1, -1, -1, -1, -1, -1, -1, -1}},             /* stage 42 */
    {1, 0, -1, {-1, -1, -1, -1, -1, -1, -1, -1}},             /* stage 43 */
};

/* The voice and durations of each text id from 6373 (kFirstLine) on. */
static LineVoice s_lineVoices[251] = {
    {627, {7.707f, 6.582f}},  /* line 6373 */
    {628, {5.681f, 5.117f}},  /* line 6374 */
    {629, {9.368f, 8.279f}},  /* line 6375 */
    {630, {3.478f, 3.796f}},  /* line 6376 */
    {631, {6.271f, 4.768f}},  /* line 6377 */
    {632, {5.425f, 6.193f}},  /* line 6378 */
    {633, {5.492f, 4.56f}},   /* line 6379 */
    {634, {4.648f, 6.012f}},  /* line 6380 */
    {635, {3.54f, 2.61f}},    /* line 6381 */
    {636, {7.529f, 6.407f}},  /* line 6382 */
    {637, {5.128f, 6.374f}},  /* line 6383 */
    {638, {6.864f, 5.39f}},   /* line 6384 */
    {639, {4.769f, 3.708f}},  /* line 6385 */
    {3647, {2.931f, 3.731f}}, /* line 6386 */
    {3648, {4.417f, 4.036f}}, /* line 6387 */
    {3649, {5.621f, 4.683f}}, /* line 6388 */
    {3650, {3.707f, 4.107f}}, /* line 6389 */
    {3651, {2.637f, 3.689f}}, /* line 6390 */
    {3652, {4.566f, 5.053f}}, /* line 6391 */
    {3653, {3.78f, 3.187f}},  /* line 6392 */
    {3654, {4.487f, 6.429f}}, /* line 6393 */
    {3655, {6.798f, 5.539f}}, /* line 6394 */
    {3656, {4.339f, 4.509f}}, /* line 6395 */
    {3657, {4.692f, 5.16f}},  /* line 6396 */
    {3658, {6.397f, 4.858f}}, /* line 6397 */
    {3720, {5.812f, 4.321f}}, /* line 6398 */
    {3721, {7.148f, 5.156f}}, /* line 6399 */
    {3722, {6.543f, 5.347f}}, /* line 6400 */
    {3723, {3.316f, 2.662f}}, /* line 6401 */
    {3724, {5.986f, 5.082f}}, /* line 6402 */
    {3725, {4.386f, 4.651f}}, /* line 6403 */
    {3726, {6.322f, 5.053f}}, /* line 6404 */
    {3727, {4.634f, 3.887f}}, /* line 6405 */
    {3809, {4.35f, 2.968f}},  /* line 6406 */
    {3810, {9.91f, 7.019f}},  /* line 6407 */
    {3811, {10.44f, 6.912f}}, /* line 6408 */
    {3812, {5.705f, 4.923f}}, /* line 6409 */
    {3813, {3.59f, 2.643f}},  /* line 6410 */
    {3814, {6.805f, 5.804f}}, /* line 6411 */
    {3815, {9.142f, 6.012f}}, /* line 6412 */
    {3816, {6.062f, 6.713f}}, /* line 6413 */
    {3353, {4.504f, 3.414f}}, /* line 6414 */
    {3354, {5.755f, 6.439f}}, /* line 6415 */
    {3355, {5.436f, 6.063f}}, /* line 6416 */
    {3356, {4.785f, 4.078f}}, /* line 6417 */
    {3357, {4.504f, 3.414f}}, /* line 6418 */
    {3358, {7.505f, 6.413f}}, /* line 6419 */
    {3359, {6.786f, 5.668f}}, /* line 6420 */
    {3360, {7.0f, 5.312f}},   /* line 6421 */
    {3361, {4.504f, 3.414f}}, /* line 6422 */
    {3362, {7.692f, 6.685f}}, /* line 6423 */
    {3363, {4.886f, 4.858f}}, /* line 6424 */
    {3364, {8.076f, 6.037f}}, /* line 6425 */
    {3422, {5.436f, 5.105f}}, /* line 6426 */
    {3423, {5.58f, 3.964f}},  /* line 6427 */
    {3424, {4.096f, 4.369f}}, /* line 6428 */
    {3425, {5.327f, 5.208f}}, /* line 6429 */
    {3426, {5.436f, 5.105f}}, /* line 6430 */
    {3427, {4.762f, 3.938f}}, /* line 6431 */
    {3428, {4.852f, 3.511f}}, /* line 6432 */
    {3429, {5.041f, 3.887f}}, /* line 6433 */
    {3430, {5.436f, 5.105f}}, /* line 6434 */
    {3431, {6.117f, 6.335f}}, /* line 6435 */
    {3432, {3.44f, 2.921f}},  /* line 6436 */
    {3433, {5.644f, 5.224f}}, /* line 6437 */
    {3888, {5.088f, 5.13f}},  /* line 6438 */
    {3889, {7.867f, 5.247f}}, /* line 6439 */
    {3890, {4.753f, 3.867f}}, /* line 6440 */
    {3891, {5.565f, 4.849f}}, /* line 6441 */
    {3892, {5.416f, 4.852f}}, /* line 6442 */
    {3893, {5.165f, 5.079f}}, /* line 6443 */
    {3894, {6.799f, 5.117f}}, /* line 6444 */
    {3895, {5.054f, 5.117f}}, /* line 6445 */
    {4022, {5.455f, 4.198f}}, /* line 6446 */
    {4023, {4.5f, 3.984f}},   /* line 6447 */
    {4024, {3.434f, 3.692f}}, /* line 6448 */
    {4025, {6.81f, 5.558f}},  /* line 6449 */
    {4026, {6.697f, 4.586f}}, /* line 6450 */
    {4027, {7.737f, 6.109f}}, /* line 6451 */
    {4028, {5.408f, 5.467f}}, /* line 6452 */
    {4029, {5.613f, 4.23f}},  /* line 6453 */
    {4030, {5.826f, 3.589f}}, /* line 6454 */
    {4031, {3.914f, 3.835f}}, /* line 6455 */
    {4032, {5.618f, 4.858f}}, /* line 6456 */
    {4033, {6.331f, 5.124f}}, /* line 6457 */
    {4337, {5.039f, 3.718f}}, /* line 6458 */
    {4338, {5.233f, 5.221f}}, /* line 6459 */
    {4339, {4.654f, 4.904f}}, /* line 6460 */
    {4340, {4.225f, 3.874f}}, /* line 6461 */
    {4341, {4.0f, 4.709f}},   /* line 6462 */
    {4342, {5.716f, 5.869f}}, /* line 6463 */
    {4343, {3.862f, 3.99f}},  /* line 6464 */
    {4344, {5.909f, 5.973f}}, /* line 6465 */
    {4345, {5.952f, 6.284f}}, /* line 6466 */
    {4346, {6.77f, 6.543f}},  /* line 6467 */
    {4347, {5.462f, 5.26f}},  /* line 6468 */
    {4348, {5.277f, 4.288f}}, /* line 6469 */
    {4415, {6.58f, 6.128f}},  /* line 6470 */
    {4416, {7.165f, 6.154f}}, /* line 6471 */
    {4417, {4.425f, 4.755f}}, /* line 6472 */
    {4418, {4.893f, 5.143f}}, /* line 6473 */
    {4419, {6.254f, 5.169f}}, /* line 6474 */
    {4420, {8.243f, 5.739f}}, /* line 6475 */
    {4421, {4.706f, 4.107f}}, /* line 6476 */
    {4422, {7.242f, 5.662f}}, /* line 6477 */
    {4423, {5.807f, 5.286f}}, /* line 6478 */
    {4424, {6.748f, 5.817f}}, /* line 6479 */
    {4425, {3.975f, 4.609f}}, /* line 6480 */
    {4426, {4.808f, 5.205f}}, /* line 6481 */
    {4103, {5.23f, 3.167f}},  /* line 6482 */
    {4104, {6.041f, 4.042f}}, /* line 6483 */
    {4105, {6.144f, 4.029f}}, /* line 6484 */
    {4106, {4.576f, 3.53f}},  /* line 6485 */
    {4107, {5.293f, 2.973f}}, /* line 6486 */
    {4108, {5.821f, 3.793f}}, /* line 6487 */
    {4109, {5.224f, 3.964f}}, /* line 6488 */
    {4110, {6.25f, 5.234f}},  /* line 6489 */
    {4111, {7.864f, 4.56f}},  /* line 6490 */
    {4112, {5.199f, 4.703f}}, /* line 6491 */
    {4113, {4.668f, 4.204f}}, /* line 6492 */
    {4114, {8.189f, 5.856f}}, /* line 6493 */
    {4168, {4.057f, 4.113f}}, /* line 6494 */
    {4169, {6.907f, 5.208f}}, /* line 6495 */
    {4170, {6.356f, 6.504f}}, /* line 6496 */
    {4171, {8.599f, 5.804f}}, /* line 6497 */
    {4172, {5.366f, 5.526f}}, /* line 6498 */
    {4173, {8.61f, 5.921f}},  /* line 6499 */
    {4174, {4.469f, 4.055f}}, /* line 6500 */
    {4175, {7.636f, 5.312f}}, /* line 6501 */
    {4246, {4.138f, 4.081f}}, /* line 6502 */
    {4247, {5.162f, 4.058f}}, /* line 6503 */
    {4248, {5.114f, 4.415f}}, /* line 6504 */
    {4249, {6.129f, 5.454f}}, /* line 6505 */
    {4250, {7.637f, 5.934f}}, /* line 6506 */
    {4251, {5.267f, 5.053f}}, /* line 6507 */
    {4252, {4.284f, 4.599f}}, /* line 6508 */
    {4253, {4.69f, 3.977f}},  /* line 6509 */
    {4254, {7.637f, 5.934f}}, /* line 6510 */
    {4255, {4.91f, 4.45f}},   /* line 6511 */
    {4256, {4.759f, 5.286f}}, /* line 6512 */
    {4257, {4.628f, 3.958f}}, /* line 6513 */
    {2455, {5.096f, 5.772f}}, /* line 6514 */
    {2456, {8.058f, 5.947f}}, /* line 6515 */
    {2457, {6.073f, 4.146f}}, /* line 6516 */
    {2458, {6.666f, 6.219f}}, /* line 6517 */
    {2459, {5.096f, 5.772f}}, /* line 6518 */
    {2460, {6.396f, 4.21f}},  /* line 6519 */
    {2461, {8.438f, 6.996f}}, /* line 6520 */
    {2462, {7.6f, 6.789f}},   /* line 6521 */
    {2463, {5.887f, 6.854f}}, /* line 6522 */
    {2464, {5.268f, 5.027f}}, /* line 6523 */
    {2465, {7.949f, 7.268f}}, /* line 6524 */
    {2466, {7.66f, 6.867f}},  /* line 6525 */
    {2511, {7.318f, 6.167f}}, /* line 6526 */
    {2512, {5.331f, 4.742f}}, /* line 6527 */
    {2513, {4.686f, 5.73f}},  /* line 6528 */
    {2514, {8.0f, 5.338f}},   /* line 6529 */
    {2515, {7.318f, 6.167f}}, /* line 6530 */
    {2516, {5.904f, 6.964f}}, /* line 6531 */
    {2517, {6.965f, 6.867f}}, /* line 6532 */
    {2518, {7.841f, 7.644f}}, /* line 6533 */
    {2583, {7.819f, 6.633f}}, /* line 6534 */
    {2584, {6.661f, 5.921f}}, /* line 6535 */
    {2585, {9.059f, 7.877f}}, /* line 6536 */
    {2586, {4.809f, 4.405f}}, /* line 6537 */
    {2587, {4.508f, 4.509f}}, /* line 6538 */
    {2588, {8.196f, 6.62f}},  /* line 6539 */
    {2589, {9.077f, 8.162f}}, /* line 6540 */
    {2590, {6.756f, 5.39f}},  /* line 6541 */
    {2591, {5.022f, 3.55f}},  /* line 6542 */
    {2592, {6.407f, 6.465f}}, /* line 6543 */
    {2593, {7.406f, 7.061f}}, /* line 6544 */
    {2594, {5.686f, 5.623f}}, /* line 6545 */
    {2647, {8.408f, 6.491f}}, /* line 6546 */
    {2648, {8.774f, 6.471f}}, /* line 6547 */
    {2649, {8.417f, 7.54f}},  /* line 6548 */
    {2650, {8.771f, 5.75f}},  /* line 6549 */
    {2651, {8.689f, 6.765f}}, /* line 6550 */
    {2652, {7.983f, 5.426f}}, /* line 6551 */
    {2653, {4.934f, 6.003f}}, /* line 6552 */
    {2654, {8.566f, 5.429f}}, /* line 6553 */
    {2721, {4.862f, 5.595f}}, /* line 6554 */
    {2722, {6.825f, 5.891f}}, /* line 6555 */
    {2723, {5.009f, 5.334f}}, /* line 6556 */
    {2724, {4.855f, 4.904f}}, /* line 6557 */
    {2725, {7.188f, 5.933f}}, /* line 6558 */
    {2726, {5.7f, 5.137f}},   /* line 6559 */
    {2811, {5.318f, 5.017f}}, /* line 6560 */
    {2812, {4.858f, 3.593f}}, /* line 6561 */
    {2813, {5.603f, 4.453f}}, /* line 6562 */
    {2814, {8.221f, 6.229f}}, /* line 6563 */
    {2815, {4.804f, 5.073f}}, /* line 6564 */
    {2816, {7.864f, 7.032f}}, /* line 6565 */
    {2817, {4.551f, 5.679f}}, /* line 6566 */
    {2818, {7.232f, 5.82f}},  /* line 6567 */
    {2819, {5.765f, 5.75f}},  /* line 6568 */
    {2820, {6.946f, 5.218f}}, /* line 6569 */
    {2821, {6.741f, 6.37f}},  /* line 6570 */
    {2822, {8.643f, 6.757f}}, /* line 6571 */
    {2877, {4.097f, 3.815f}}, /* line 6572 */
    {2878, {7.047f, 6.267f}}, /* line 6573 */
    {2879, {7.3f, 5.616f}},   /* line 6574 */
    {2880, {7.235f, 6.06f}},  /* line 6575 */
    {2881, {5.269f, 3.755f}}, /* line 6576 */
    {2882, {7.128f, 5.221f}}, /* line 6577 */
    {2733, {5.177f, 6.003f}}, /* line 6578 */
    {2734, {8.233f, 6.839f}}, /* line 6579 */
    {2735, {6.815f, 6.292f}}, /* line 6580 */
    {2736, {7.65f, 5.552f}},  /* line 6581 */
    {2737, {7.868f, 4.594f}}, /* line 6582 */
    {2738, {5.594f, 5.214f}}, /* line 6583 */
    {3464, {5.784f, 4.411f}}, /* line 6584 */
    {3465, {9.114f, 6.314f}}, /* line 6585 */
    {3466, {6.409f, 5.609f}}, /* line 6586 */
    {3467, {5.359f, 5.722f}}, /* line 6587 */
    {3468, {7.271f, 6.567f}}, /* line 6588 */
    {3469, {4.931f, 4.059f}}, /* line 6589 */
    {3530, {5.657f, 4.256f}}, /* line 6590 */
    {3531, {9.241f, 6.779f}}, /* line 6591 */
    {3532, {4.745f, 4.798f}}, /* line 6592 */
    {3533, {7.552f, 6.018f}}, /* line 6593 */
    {3534, {7.528f, 5.436f}}, /* line 6594 */
    {3535, {5.135f, 5.045f}}, /* line 6595 */
    {2954, {5.265f, 4.636f}}, /* line 6596 */
    {2955, {5.716f, 4.453f}}, /* line 6597 */
    {2956, {5.07f, 3.671f}},  /* line 6598 */
    {2957, {6.119f, 4.756f}}, /* line 6599 */
    {2973, {5.731f, 4.77f}},  /* line 6600 */
    {2974, {7.041f, 6.229f}}, /* line 6601 */
    {2975, {5.808f, 5.838f}}, /* line 6602 */
    {2976, {4.802f, 4.608f}}, /* line 6603 */
    {2938, {3.47f, 4.805f}},  /* line 6604 */
    {2939, {3.834f, 3.537f}}, /* line 6605 */
    {2940, {5.518f, 5.39f}},  /* line 6606 */
    {2941, {5.164f, 5.299f}}, /* line 6607 */
    {3008, {3.47f, 4.805f}},  /* line 6608 */
    {3009, {8.387f, 5.83f}},  /* line 6609 */
    {3010, {7.781f, 5.594f}}, /* line 6610 */
    {3011, {5.675f, 4.405f}}, /* line 6611 */
    {3028, {5.311f, 2.821f}}, /* line 6612 */
    {3029, {7.105f, 6.122f}}, /* line 6613 */
    {3030, {8.96f, 7.719f}},  /* line 6614 */
    {3031, {5.603f, 4.824f}}, /* line 6615 */
    {3049, {4.893f, 4.876f}}, /* line 6616 */
    {3050, {9.072f, 7.106f}}, /* line 6617 */
    {3051, {5.037f, 4.642f}}, /* line 6618 */
    {3052, {5.155f, 4.798f}}, /* line 6619 */
    {3071, {4.945f, 3.703f}}, /* line 6620 */
    {3072, {5.769f, 5.098f}}, /* line 6621 */
    {3073, {8.37f, 7.551f}},  /* line 6622 */
    {3074, {7.281f, 5.848f}}, /* line 6623 */
};

/* The project and its scenes: "Synopsis" and "Synopsis2" show the text (the two alternate so that
 * a new line set fades in while the old one fades out) and "Button" the prompt. */
static const char *s_projectName = "csdFiles/Synopsis";
static const char *const s_sceneNames[3] = {"Synopsis", "Synopsis2", "Button"};

/* The first text id of the voice table. */
static const int kFirstLine = 6373;

/* A text line on screen (name inferred). new Node leaves the members unset. */
struct Node {
    /* 0x00 */ float x;
    /* 0x04 */ float y;
    /* The distance to the previous line at which this one starts moving. */
    /* 0x08 */ float spacing;
    /* 0x0C */ int line;    /* the text id */
    /* 0x10 */ int pattern; /* the "bg" pattern while this line is in view */
    /* 0x14 */ float alpha;
    /* 0x18 */ int voice; /* cleared once the voice has played */
    /* 0x1C */ float duration;
    /* 0x20 */ Node *next;
    /* 0x24 */ Node *prev;
};
CHECK_SIZEOF(Node, 0x28);

/* The Pimpl (name inferred, as in Game/AdvRealMovie.cpp). Member names are inferred. */
class Phase::phaseImpl {
  public:
    phaseImpl();
    ~phaseImpl();
    bool UnkSlot1();
    bool UnkSlot2();

  private:
    void fn_80341B64();
    void fn_80341908();
    bool fn_8034172C();
    void fn_803416C4();
    void fn_803413D0();
    void fn_80340EFC();
    void fn_80340DA4();
    void fn_80340D10();

    /* Adds a line at the end of the list with alpha 0 at (100, 380) and spacing 80 (helper
     * inferred: the three places that add a line store these through the new pointer and every
     * later member through m_tail). It walks the list to its end although m_tail holds it. */
    void AppendNode() {
        Node *node = new Node;
        if (m_head == NULL) {
            m_head = m_tail = node;
            node->next = NULL;
            node->prev = NULL;
        } else {
            Node *last = m_head;
            while (last->next != NULL) {
                last = last->next;
            }
            last->next = node;
            node->prev = last;
            node->next = NULL;
            m_tail = node;
        }
        node->alpha = 0.0f;
        node->x = 100.0f;
        node->y = 380.0f;
        node->spacing = 80.0f;
    }

    /* 0x00 */ s32 m_state; /* 0 load, 1 running, 2 ended */
    /* 0x04 */ s32 m_step;  /* see fn_80341908; set by fn_80341B64 */
    /* 0x08 */ Chao::CSD::CProject *m_project;
    /* 0x0C */ UnkSceneTourList_8003CEF8 m_tours;
    /* 0x18 */ bool m_busy; /* fn_8003CDF4: a scene motion is running */
    /* 0x1C */ Node *m_head;
    /* 0x20 */ Node *m_tail;
    /* 0x24 */ int m_pattern;     /* the pattern shown */
    /* 0x28 */ int m_nextPattern; /* the pattern of the line in view */
    /* 0x2C */ int m_scene;       /* -1 none, 0 or 1: the text scene in front */
    /* 0x30 */ float m_speed;     /* scroll speed in units per second */
    /* 0x34 */ float m_voiceTimer;
};
CHECK_SIZEOF(Phase::phaseImpl, 0x38);

Phase::phaseImpl::phaseImpl()
    : m_state(0), m_head(NULL), m_pattern(-1), m_nextPattern(-1), m_scene(-1) {
    /* The game clears m_tail with memset(this + 0x20, 0, 4) after the other members' stores
     * (call at USA 0x80341CA0). */
    memset(&m_tail, 0, sizeof(m_tail));
#ifndef SHADOW_MATCHING
    /* fn_80340DA4 runs from the first step on and subtracts the frame time from m_voiceTimer, which
     * the game sets only when fn_80340EFC builds the lines (the value is unused until then because
     * there are no lines). Portable builds start it at zero. */
    m_voiceTimer = 0.0f;
#endif
    fn_80173834(0.0f, 1);
    Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
        ->fn_802C839C(2);
}

/* Returns 0 after a failed load (state 2), once the phase is ended and signalled; otherwise 1,
 * including after step 3 of fn_80341908 has ended the phase on its own. */
bool Phase::phaseImpl::UnkSlot1() {
    switch (m_state) {
    case 0:
        fn_80341B64();
        break;
    case 1:
        fn_80341908();
        break;
    }

    if (m_state == 2) {
        fn_803416C4();
        Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()->fn_802B7528(
            0);
        return false;
    }
    m_busy = m_tours.fn_8003CDF4();
    return true;
}

/* Loads the project: on success starts the scenes, enters state 1 and selects BGM 2; on failure
 * enters state 2 (the phase then ends). */
void Phase::phaseImpl::fn_80341B64() {
    if (fn_8034172C()) {
        m_tours.fn_8003CE5C();
        m_state = 1;
        m_step = 0;
        Singleton<UnkBgmSelector_802C8460, CreateStatic<UnkBgmSelector_802C8460> >::Instance()
            ->fn_802C839C(2);
    } else {
        m_state = 2;
        m_step = 0;
    }
}

/* Steps: 0 opens "Button" and "Synopsis" and shows pattern 22; 1 builds the lines once the opening
 * motions have stopped; 2 waits for button set 0 on pad 4 or for the last line to have played and
 * faded out, then fades out (the button also plays sound 0xE004; the last line also closes
 * "Synopsis"); 3 ends the phase and signals 0 when fn_80044E10 returns 1 (the step stays 3, so this
 * repeats while fn_80044E10 returns 1). Step 2 requires m_tail non-null (see fn_80340EFC's contract). */
void Phase::phaseImpl::fn_80341908() {
    switch (m_step) {
    case 0:
        m_tours.fn_8003CEAC(s_sceneNames[2])->fn_8003DA58("Open", 1);
        m_tours.fn_8003C8D8(s_sceneNames[2], true);
        m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("Open", 1);
        m_tours.fn_8003C8D8(s_sceneNames[0], true);
        m_scene = 0;
        m_pattern = m_nextPattern = 22;
        {
            RCPtr<CNode> node =
                m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003CBEC()->fn_803666B4("bg");
            node->SetPattern(m_pattern);
        }
        m_step = 1;
        break;
    case 1:
        if (!m_busy) {
            fn_80340EFC();
            m_step = 2;
        }
        break;
    case 2:
        if (fn_802B7D5C(0, 4)) {
            m_step = 3;
            fn_801D560C(UnkSoundManagerSingleton_80053164::Instance(), 0xE004, 0, 0);
            fn_80173878(1.0f, 1, 1);
        }
        if (m_tail->voice == 0 && m_tail->alpha <= 0.0f) {
            m_step = 3;
            m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("Close", 1);
            fn_80173878(1.0f, 1, 1);
        }
        break;
    case 3:
        if (fn_80044E10() == 1) {
            fn_803416C4();
            Singleton<UnkObject_802B7534, CreateStatic<UnkObject_802B7534> >::Instance()
                ->fn_802B7528(0);
        }
        break;
    }

    fn_80340DA4();
    fn_803413D0();
}

bool Phase::phaseImpl::UnkSlot2() {
    if (!Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5434(
            m_project)) {
        return false;
    }
    if (m_project->GetTexList() == lbl_805EE110) {
        return false;
    }
    m_tours.fn_8003C92C(m_project->GetTexList());
    fn_80340D10();
    return true;
}

/* Gets the project and creates the tours of its three scenes; returns whether all of that
 * succeeded. */
bool Phase::phaseImpl::fn_8034172C() {
    m_project =
        Singleton<UnkObject_802B585C, CreateStatic<UnkObject_802B585C> >::Instance()->fn_802B5504(
            s_projectName);
    if (m_project != NULL) {
        RCPtr<CSceneList> scenes = m_project->fn_8036D598(0);
        if (scenes != lbl_805EE114 && m_tours.fn_8003CEF8(scenes, s_sceneNames, 3)) {
            return true;
        }
    }
    return false;
}

/* Continues the story: requests the story stage sequence with "continue" (field_0x04 of
 * lbl_80584720 = 1) and resets the stage records. */
void Phase::phaseImpl::fn_803416C4() {
    Singleton<UnkObject_801E59B8, CreateStatic<UnkObject_801E59B8> >::Instance()->fn_801E5858(5);
    StageSequence::Manager::SetNextMode(1);
    lbl_80584720.field_0x04 = 1;
    fn_802062FC(&lbl_8057D6A0.field_0xCC);
    fn_800CBBFC(lbl_8057D6A0.field_0x148.field_0x0, 1, 3);
}

/* When the line in view has another pattern, shows it on the other text scene: the scene in front
 * closes and the other opens with its "bg" node set to the pattern. m_scene must be -1, 0 or 1
 * (with any other value no scene is set and SetPattern is called on a null node). */
void Phase::phaseImpl::fn_803413D0() {
    if (m_pattern != m_nextPattern) {
        RCPtr<CNode> node;
        switch (m_scene) {
        case -1:
            m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("Open", 1);
            m_tours.fn_8003C8D8(s_sceneNames[0], true);
            node = m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003CBEC()->fn_803666B4("bg");
            m_scene = 0;
            break;
        case 0:
            m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("Close", 1);
            m_tours.fn_8003C8D8(s_sceneNames[0], true);
            m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("Open", 1);
            m_tours.fn_8003C8D8(s_sceneNames[1], true);
            node = m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003CBEC()->fn_803666B4("bg");
            m_scene = 1;
            break;
        case 1:
            m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003DA58("Open", 1);
            m_tours.fn_8003C8D8(s_sceneNames[0], true);
            node = m_tours.fn_8003CEAC(s_sceneNames[0])->fn_8003CBEC()->fn_803666B4("bg");
            m_tours.fn_8003CEAC(s_sceneNames[1])->fn_8003DA58("Close", 1);
            m_tours.fn_8003C8D8(s_sceneNames[1], true);
            m_scene = 0;
            break;
        }
        m_pattern = m_nextPattern;
        node->SetPattern(m_pattern);
    }
}

/* Builds the lines from the route in the save data (UnkObject_801E5614 at 0x30 of
 * UnkObject_800BB74C, n = its field_0x0): the lines of the final stage field_0x4[n], then one line
 * for the stage field_0x4[n - 2] when n >= 2 and three for the stage field_0x4[n - 1] when n >= 1
 * (shorter routes have fewer previous stages). A stage that is not fixed takes its lines from the
 * entry that the following stages select (field_0x68 + 2 when the stage after it is the fixed final
 * stage). Then sets the scroll speed so that the lines take the sum of their durations (plus 0.5 s
 * each) to scroll their total spacing plus 280.
 *
 * Unchecked contract: n must be 0 to 23 (field_0x4 has 24 entries), and field_0x4[n] must be 6 to
 * 43 (it indexes both tables) but not 27: that row has no lines, so no node is added before the
 * i == 0 spacing store writes through the null m_tail (for every n, before the previous stages are
 * read). The record numbers before it must be 5 to 43. Every selected lines entry must not be -1
 * (that text id indexes s_lineVoices far before its start); for the field_0x68 + 2 case this needs
 * field_0x68 0 to 5. */
void Phase::phaseImpl::fn_80340EFC() {
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    int language = 0;
    if (lbl_8057D6A0.field_0x58.field_0x4 != 0) {
        language = 1;
    }

    s32 finalStage = save->field_0x0.field_0x30.field_0x4[save->field_0x0.field_0x30.field_0x0];
    for (int i = 0; i < 3; ++i) {
        if (s_routeLines[finalStage - 6][i] != 0) {
            AppendNode();
            m_tail->line = s_routeLines[finalStage - 6][i];
            m_tail->pattern = 22;
            m_tail->voice = s_lineVoices[m_tail->line - kFirstLine].voice;
            m_tail->duration = s_lineVoices[m_tail->line - kFirstLine].duration[language];
        }
        if (i == 0) {
            m_tail->spacing = 0.0f;
        }
    }

    /* Matching workaround: the game increments the stage counter separately on the path that skips
     * a stage (USA 0x80341094); a for loop with continue shares one increment. Revisit if another
     * loop form gives the same code. */
    int i = 0;
    while (i < save->field_0x0.field_0x30.field_0x0) {
        if (i < save->field_0x0.field_0x30.field_0x0 - 2) {
            ++i;
            continue;
        }
        int index = save->field_0x0.field_0x30.field_0x4[i] - 5;
        int nextIndex = save->field_0x0.field_0x30.field_0x4[i + 1] - 5;
        int first;
        if (s_stageLines[index].fixed) {
            first = s_stageLines[index].lines[0];
        } else if (s_stageLines[nextIndex].fixed) {
            if (i == save->field_0x0.field_0x30.field_0x0 - 1) {
                first = s_stageLines[index].lines[save->field_0x0.field_0x30.field_0x68 + 2];
            } else {
                int afterNext = save->field_0x0.field_0x30.field_0x4[i + 2] - 5;
                first = s_stageLines[index].lines[s_stageLines[afterNext].branch];
            }
        } else {
            first = s_stageLines[index].lines[s_stageLines[nextIndex].branch];
        }

        if (i == save->field_0x0.field_0x30.field_0x0 - 1) {
            for (int j = 0; j < 3; ++j) {
                AppendNode();
                if (j == 0) {
                    m_tail->spacing *= 1.5f;
                }
                m_tail->line = first + j;
                m_tail->pattern = s_stageLines[index].pattern;
                m_tail->voice = s_lineVoices[m_tail->line - kFirstLine].voice;
                m_tail->duration = s_lineVoices[m_tail->line - kFirstLine].duration[language];
            }
        } else {
            AppendNode();
            m_tail->line = first + 3;
            m_tail->pattern = s_stageLines[index].pattern;
            m_tail->spacing *= 1.5f;
            m_tail->voice = s_lineVoices[m_tail->line - kFirstLine].voice;
            m_tail->duration = s_lineVoices[m_tail->line - kFirstLine].duration[language];
        }
        ++i;
    }

    float distance = 280.0f;
    float time = 0.0f;
    for (Node *node = m_head; node != NULL; node = node->next) {
        distance += node->spacing;
        time += 0.5f + node->duration;
    }
    m_speed = distance / time;
    m_voiceTimer = 0.0f;
}

/* Scrolls each line once the previous one is spacing ahead, fading it in above y 100 (where a
 * line below y 300 also selects its pattern) and out below; then, when the voice timer has run
 * out, plays the first unplayed voice and waits its duration plus 0.5 s. */
void Phase::phaseImpl::fn_80340DA4() {
    float frameTime = lbl_8057D6A0.field_0xC.field_0xC;
    Node *node = m_head;
    while (node != NULL) {
        Node *prev = node->prev;
        Node *next = node->next;
        if (prev == NULL || node->y - prev->y > node->spacing) {
            node->y -= frameTime * m_speed;
            if (node->y > 100.0f) {
                node->alpha += frameTime;
                if (node->alpha > 1.0f) {
                    node->alpha = 1.0f;
                }
                if (node->y < 300.0f) {
                    m_nextPattern = node->pattern;
                }
            } else {
                node->alpha -= frameTime;
                if (node->alpha < 0.0f) {
                    node->alpha = 0.0f;
                }
            }
        }
        node = next;
    }

    m_voiceTimer -= frameTime;
    if (m_voiceTimer < 0.0f) {
        for (node = m_head; node != NULL; node = node->next) {
            if (node->voice > 0) {
                /* Matching workaround: the game gets the sound manager before it loads the voice
                 * for the call (USA 0x80340EAC); with the Instance() call written as the
                 * argument, GC/2.7 loads the voice first and keeps it in a saved register. Revisit
                 * if fn_801D51A0 turns out to be a member function. */
                UnkSoundManager_80053164 *sound = UnkSoundManagerSingleton_80053164::Instance();
                fn_801D51A0(sound, node->voice, -1, -1);
                m_voiceTimer = 0.5f + node->duration;
                node->voice = 0;
                break;
            }
        }
    }
}

/* Draws each visible line's text through UnkObject_802BF214. */
void Phase::phaseImpl::fn_80340D10() {
    for (Node *node = m_head; node != NULL; node = node->next) {
        if (node->alpha > 0.0f) {
            Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                ->fn_802BEC5C(node->alpha, 0);
            Singleton<UnkObject_802BF214, CreateStatic<UnkObject_802BF214> >::Instance()
                ->fn_802BEEC8(node->line, 1, node->x, node->y, false);
        }
    }
}

Phase::Phase() : m_impl(new phaseImpl()) {}

/* Matching workaround: #pragma auto_inline on/reset around phaseImpl::~phaseImpl() keeps
 * boost::checked_delete<phaseImpl> out of line (USA 0x80340C54) under -inline noauto, with the
 * destructor's body in it as in the game, as in Game/AdvRealMemoryCheck.cpp. Without it the file
 * has no checked_delete<phaseImpl> and scoped_ptr<phaseImpl>::~scoped_ptr (USA 0x80340C08) differs.
 * Revisit if a cleaner inline trigger is found. */
#pragma auto_inline on
Phase::phaseImpl::~phaseImpl() {
    if (m_head != NULL) {
        Node *node = m_head;
        while (node != NULL) {
            Node *next = node->next;
            delete node;
            node = next;
        }
    }
}
#pragma auto_inline reset

Phase::~Phase() {}

bool Phase::UnkSlot1() {
    return m_impl->UnkSlot1();
}

bool Phase::UnkSlot2() {
    return m_impl->UnkSlot2();
}

} // namespace Synopsis
} // namespace AdvReal
