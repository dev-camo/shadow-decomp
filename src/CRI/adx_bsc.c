/* CRI ADXB (adx_bsc.c): the basic decoder, which reads the header of a sound file and decodes the
 * data step by step into a buffer. ADX data goes through the expander (adx_xpnd.c), the other
 * formats have a file each. It also has the table for the keys of encrypted files.
 *
 * The comments say which names are inferred.
 */
#include <string.h>
#include <stdio.h>

#include "CRI/adx.h"
#include "CRI/adx_b.h"
#include "CRI/adx_dcd.h"
#include "CRI/skg.h"

/* ---- SKG: the key generator (skg.h) ---- */

/* build string: unreferenced, but kept in the original data */
static const Char8 skg_version[] = "\nSKG/GC Ver.0.64 Build:Feb 28 2005 15:48:53\n";

/* 1024 primes >= 16411; [0x80..] index the hex digit characters, [0x100], [0x200], [0x300] seed
 * the three keys */
const Sint16 skg_prim_tbl[1024] = {
    0x401B, 0x4021, 0x4025, 0x402B, 0x4031, 0x403F, 0x4043, 0x4045, 0x405D, 0x4061, 0x4067, 0x406D,
    0x4087, 0x4091, 0x40A3, 0x40A9, 0x40B1, 0x40B7, 0x40BD, 0x40DB, 0x40DF, 0x40EB, 0x40F7, 0x40F9,
    0x4109, 0x410B, 0x4111, 0x4115, 0x4121, 0x4133, 0x4135, 0x413B, 0x413F, 0x4159, 0x4165, 0x416B,
    0x4177, 0x417B, 0x4193, 0x41AB, 0x41B7, 0x41BD, 0x41BF, 0x41CB, 0x41E7, 0x41EF, 0x41F3, 0x41F9,
    0x4205, 0x4207, 0x4219, 0x421F, 0x4223, 0x4229, 0x422F, 0x4243, 0x4253, 0x4255, 0x425B, 0x4261,
    0x4273, 0x427D, 0x4283, 0x4285, 0x4289, 0x4291, 0x4297, 0x429D, 0x42B5, 0x42C5, 0x42CB, 0x42D3,
    0x42DD, 0x42E3, 0x42F1, 0x4307, 0x430F, 0x431F, 0x4325, 0x4327, 0x4333, 0x4337, 0x4339, 0x434F,
    0x4357, 0x4369, 0x438B, 0x438D, 0x4393, 0x43A5, 0x43A9, 0x43AF, 0x43B5, 0x43BD, 0x43C7, 0x43CF,
    0x43E1, 0x43E7, 0x43EB, 0x43ED, 0x43F1, 0x43F9, 0x4409, 0x440B, 0x4417, 0x4423, 0x4429, 0x443B,
    0x443F, 0x4445, 0x444B, 0x4451, 0x4453, 0x4459, 0x4465, 0x446F, 0x4483, 0x448F, 0x44A1, 0x44A5,
    0x44AB, 0x44AD, 0x44BD, 0x44BF, 0x44C9, 0x44D7, 0x44DB, 0x44F9, 0x44FB, 0x4505, 0x4511, 0x4513,
    0x452B, 0x4531, 0x4541, 0x4549, 0x4553, 0x4555, 0x4561, 0x4577, 0x457D, 0x457F, 0x458F, 0x45A3,
    0x45AD, 0x45AF, 0x45BB, 0x45C7, 0x45D9, 0x45E3, 0x45EF, 0x45F5, 0x45F7, 0x4601, 0x4603, 0x4609,
    0x4613, 0x4625, 0x4627, 0x4633, 0x4639, 0x463D, 0x4643, 0x4645, 0x465D, 0x4679, 0x467B, 0x467F,
    0x4681, 0x468B, 0x468D, 0x469D, 0x46A9, 0x46B1, 0x46C7, 0x46C9, 0x46CF, 0x46D3, 0x46D5, 0x46DF,
    0x46E5, 0x46F9, 0x4705, 0x470F, 0x4717, 0x4723, 0x4729, 0x472F, 0x4735, 0x4739, 0x474B, 0x474D,
    0x4751, 0x475D, 0x476F, 0x4771, 0x477D, 0x4783, 0x4787, 0x4789, 0x4799, 0x47A5, 0x47B1, 0x47BF,
    0x47C3, 0x47CB, 0x47DD, 0x47E1, 0x47ED, 0x47FB, 0x4801, 0x4807, 0x480B, 0x4813, 0x4819, 0x481D,
    0x4831, 0x483D, 0x4847, 0x4855, 0x4859, 0x485B, 0x486B, 0x486D, 0x4879, 0x4897, 0x489B, 0x48A1,
    0x48B9, 0x48CD, 0x48E5, 0x48EF, 0x48F7, 0x4903, 0x490D, 0x4919, 0x491F, 0x492B, 0x4937, 0x493D,
    0x4945, 0x4955, 0x4963, 0x4969, 0x496D, 0x4973, 0x4997, 0x49AB, 0x49B5, 0x49D3, 0x49DF, 0x49E1,
    0x49E5, 0x49E7, 0x4A03, 0x4A0F, 0x4A1D, 0x4A23, 0x4A39, 0x4A41, 0x4A45, 0x4A57, 0x4A5D, 0x4A6B,
    0x4A7D, 0x4A81, 0x4A87, 0x4A89, 0x4A8F, 0x4AB1, 0x4AC3, 0x4AC5, 0x4AD5, 0x4ADB, 0x4AED, 0x4AEF,
    0x4B07, 0x4B0B, 0x4B0D, 0x4B13, 0x4B1F, 0x4B25, 0x4B31, 0x4B3B, 0x4B43, 0x4B49, 0x4B59, 0x4B65,
    0x4B6D, 0x4B77, 0x4B85, 0x4BAD, 0x4BB3, 0x4BB5, 0x4BBB, 0x4BBF, 0x4BCB, 0x4BD9, 0x4BDD, 0x4BDF,
    0x4BE3, 0x4BE5, 0x4BE9, 0x4BF1, 0x4BF7, 0x4C01, 0x4C07, 0x4C0D, 0x4C0F, 0x4C15, 0x4C1B, 0x4C21,
    0x4C2D, 0x4C33, 0x4C4B, 0x4C55, 0x4C57, 0x4C61, 0x4C67, 0x4C73, 0x4C79, 0x4C7F, 0x4C8D, 0x4C93,
    0x4C99, 0x4CCD, 0x4CE1, 0x4CE7, 0x4CF1, 0x4CF3, 0x4CFD, 0x4D05, 0x4D0F, 0x4D1B, 0x4D27, 0x4D29,
    0x4D2F, 0x4D33, 0x4D41, 0x4D51, 0x4D59, 0x4D65, 0x4D6B, 0x4D81, 0x4D83, 0x4D8D, 0x4D95, 0x4D9B,
    0x4DB1, 0x4DB3, 0x4DC9, 0x4DCF, 0x4DD7, 0x4DE1, 0x4DED, 0x4DF9, 0x4DFB, 0x4E05, 0x4E0B, 0x4E17,
    0x4E19, 0x4E1D, 0x4E2B, 0x4E35, 0x4E37, 0x4E3D, 0x4E4F, 0x4E53, 0x4E5F, 0x4E67, 0x4E79, 0x4E85,
    0x4E8B, 0x4E91, 0x4E95, 0x4E9B, 0x4EA1, 0x4EAF, 0x4EB3, 0x4EB5, 0x4EC1, 0x4ECD, 0x4ED1, 0x4ED7,
    0x4EE9, 0x4EFB, 0x4F07, 0x4F09, 0x4F19, 0x4F25, 0x4F2D, 0x4F3F, 0x4F49, 0x4F63, 0x4F67, 0x4F6D,
    0x4F75, 0x4F7B, 0x4F81, 0x4F85, 0x4F87, 0x4F91, 0x4FA5, 0x4FA9, 0x4FAF, 0x4FB7, 0x4FBB, 0x4FCF,
    0x4FD9, 0x4FDB, 0x4FFD, 0x4FFF, 0x5003, 0x501B, 0x501D, 0x5029, 0x5035, 0x503F, 0x5045, 0x5047,
    0x5053, 0x5071, 0x5077, 0x5083, 0x5093, 0x509F, 0x50A1, 0x50B7, 0x50C9, 0x50D5, 0x50E3, 0x50ED,
    0x50EF, 0x50FB, 0x5107, 0x510B, 0x510D, 0x5111, 0x5117, 0x5123, 0x5125, 0x5135, 0x5147, 0x5149,
    0x5171, 0x5179, 0x5189, 0x518F, 0x5197, 0x51A1, 0x51A3, 0x51A7, 0x51B9, 0x51C1, 0x51CB, 0x51D3,
    0x51DF, 0x51E3, 0x51F5, 0x51F7, 0x5209, 0x5213, 0x5215, 0x5219, 0x521B, 0x521F, 0x5227, 0x5243,
    0x5245, 0x524B, 0x5261, 0x526D, 0x5273, 0x5281, 0x5293, 0x5297, 0x529D, 0x52A5, 0x52AB, 0x52B1,
    0x52BB, 0x52C3, 0x52C7, 0x52C9, 0x52DB, 0x52E5, 0x52EB, 0x52FF, 0x5315, 0x531D, 0x5323, 0x5341,
    0x5345, 0x5347, 0x534B, 0x535D, 0x5363, 0x5381, 0x5383, 0x5387, 0x538F, 0x5395, 0x5399, 0x539F,
    0x53AB, 0x53B9, 0x53DB, 0x53E9, 0x53EF, 0x53F3, 0x53F5, 0x53FB, 0x53FF, 0x540D, 0x5411, 0x5413,
    0x5419, 0x5435, 0x5437, 0x543B, 0x5441, 0x5449, 0x5453, 0x5455, 0x545F, 0x5461, 0x546B, 0x546D,
    0x5471, 0x548F, 0x5491, 0x549D, 0x54A9, 0x54B3, 0x54C5, 0x54D1, 0x54DF, 0x54E9, 0x54EB, 0x54F7,
    0x54FD, 0x5507, 0x550D, 0x551B, 0x5527, 0x552B, 0x5539, 0x553D, 0x554F, 0x5551, 0x555B, 0x5563,
    0x5567, 0x556F, 0x5579, 0x5585, 0x5597, 0x55A9, 0x55B1, 0x55B7, 0x55C9, 0x55D9, 0x55E7, 0x55ED,
    0x55F3, 0x55FD, 0x560B, 0x560F, 0x5615, 0x5617, 0x5623, 0x562F, 0x5633, 0x5639, 0x563F, 0x564B,
    0x564D, 0x565D, 0x565F, 0x566B, 0x5671, 0x5675, 0x5683, 0x5689, 0x568D, 0x568F, 0x569B, 0x56AD,
    0x56B1, 0x56D5, 0x56E7, 0x56F3, 0x56FF, 0x5701, 0x5705, 0x5707, 0x570B, 0x5713, 0x571F, 0x5723,
    0x5747, 0x574D, 0x575F, 0x5761, 0x576D, 0x5777, 0x577D, 0x5789, 0x57A1, 0x57A9, 0x57AF, 0x57B5,
    0x57C5, 0x57D1, 0x57D3, 0x57E5, 0x57EF, 0x5803, 0x580D, 0x580F, 0x5815, 0x5827, 0x582B, 0x582D,
    0x5855, 0x585B, 0x585D, 0x586D, 0x586F, 0x5873, 0x587B, 0x588D, 0x5897, 0x58A3, 0x58A9, 0x58AB,
    0x58B5, 0x58BD, 0x58C1, 0x58C7, 0x58D3, 0x58D5, 0x58DF, 0x58F1, 0x58F9, 0x58FF, 0x5903, 0x5917,
    0x591B, 0x5921, 0x5945, 0x594B, 0x594D, 0x5957, 0x595D, 0x5975, 0x597B, 0x5989, 0x5999, 0x599F,
    0x59B1, 0x59B3, 0x59BD, 0x59D1, 0x59DB, 0x59E3, 0x59E9, 0x59ED, 0x59F3, 0x59F5, 0x59FF, 0x5A01,
    0x5A0D, 0x5A11, 0x5A13, 0x5A17, 0x5A1F, 0x5A29, 0x5A2F, 0x5A3B, 0x5A4D, 0x5A5B, 0x5A67, 0x5A77,
    0x5A7F, 0x5A85, 0x5A95, 0x5A9D, 0x5AA1, 0x5AA3, 0x5AA9, 0x5ABB, 0x5AD3, 0x5AE5, 0x5AEF, 0x5AFB,
    0x5AFD, 0x5B01, 0x5B0F, 0x5B19, 0x5B1F, 0x5B25, 0x5B2B, 0x5B3D, 0x5B49, 0x5B4B, 0x5B67, 0x5B79,
    0x5B87, 0x5B97, 0x5BA3, 0x5BB1, 0x5BC9, 0x5BD5, 0x5BEB, 0x5BF1, 0x5BF3, 0x5BFD, 0x5C05, 0x5C09,
    0x5C0B, 0x5C0F, 0x5C1D, 0x5C29, 0x5C2F, 0x5C33, 0x5C39, 0x5C47, 0x5C4B, 0x5C4D, 0x5C51, 0x5C6F,
    0x5C75, 0x5C77, 0x5C7D, 0x5C87, 0x5C89, 0x5CA7, 0x5CBD, 0x5CBF, 0x5CC3, 0x5CC9, 0x5CD1, 0x5CD7,
    0x5CDD, 0x5CED, 0x5CF9, 0x5D05, 0x5D0B, 0x5D13, 0x5D17, 0x5D19, 0x5D31, 0x5D3D, 0x5D41, 0x5D47,
    0x5D4F, 0x5D55, 0x5D5B, 0x5D65, 0x5D67, 0x5D6D, 0x5D79, 0x5D95, 0x5DA3, 0x5DA9, 0x5DAD, 0x5DB9,
    0x5DC1, 0x5DC7, 0x5DD3, 0x5DD7, 0x5DDD, 0x5DEB, 0x5DF1, 0x5DFD, 0x5E07, 0x5E0D, 0x5E13, 0x5E1B,
    0x5E21, 0x5E27, 0x5E2B, 0x5E2D, 0x5E31, 0x5E39, 0x5E45, 0x5E49, 0x5E57, 0x5E69, 0x5E73, 0x5E75,
    0x5E85, 0x5E8B, 0x5E9F, 0x5EA5, 0x5EAF, 0x5EB7, 0x5EBB, 0x5ED9, 0x5EFD, 0x5F09, 0x5F11, 0x5F27,
    0x5F33, 0x5F35, 0x5F3B, 0x5F47, 0x5F57, 0x5F5D, 0x5F63, 0x5F65, 0x5F77, 0x5F7B, 0x5F95, 0x5F99,
    0x5FA1, 0x5FB3, 0x5FBD, 0x5FC5, 0x5FCF, 0x5FD5, 0x5FE3, 0x5FE7, 0x5FFB, 0x6011, 0x6023, 0x602F,
    0x6037, 0x6053, 0x605F, 0x6065, 0x606B, 0x6073, 0x6079, 0x6085, 0x609D, 0x60AD, 0x60BB, 0x60BF,
    0x60CD, 0x60D9, 0x60DF, 0x60E9, 0x60F5, 0x6109, 0x610F, 0x6113, 0x611B, 0x612D, 0x6139, 0x614B,
    0x6155, 0x6157, 0x615B, 0x616F, 0x6179, 0x6187, 0x618B, 0x6191, 0x6193, 0x619D, 0x61B5, 0x61C7,
    0x61C9, 0x61CD, 0x61E1, 0x61F1, 0x61FF, 0x6209, 0x6217, 0x621D, 0x6221, 0x6227, 0x623B, 0x6241,
    0x624B, 0x6251, 0x6253, 0x625F, 0x6265, 0x6283, 0x628D, 0x6295, 0x629B, 0x629F, 0x62A5, 0x62AD,
    0x62D5, 0x62D7, 0x62DB, 0x62DD, 0x62E9, 0x62FB, 0x62FF, 0x6305, 0x630D, 0x6317, 0x631D, 0x632F,
    0x6341, 0x6343, 0x634F, 0x635F, 0x6367, 0x636D, 0x6371, 0x6377, 0x637D, 0x637F, 0x63B3, 0x63C1,
    0x63C5, 0x63D9, 0x63E9, 0x63EB, 0x63EF, 0x63F5, 0x6401, 0x6403, 0x6409, 0x6415, 0x6421, 0x6427,
    0x642B, 0x6439, 0x6443, 0x6449, 0x644F, 0x645D, 0x6467, 0x6475, 0x6485, 0x648D, 0x6493, 0x649F,
    0x64A3, 0x64AB, 0x64C1, 0x64C7, 0x64C9, 0x64DB, 0x64F1, 0x64F7, 0x64F9, 0x650B, 0x6511, 0x6521,
    0x652F, 0x6539, 0x653F, 0x654B, 0x654D, 0x6553, 0x6557, 0x655F, 0x6571, 0x657D, 0x658D, 0x658F,
    0x6593, 0x65A1, 0x65A5, 0x65AD, 0x65B9, 0x65C5, 0x65E3, 0x65F3, 0x65FB, 0x65FF, 0x6601, 0x6607,
    0x661D, 0x6629, 0x6631, 0x663B, 0x6641, 0x6647, 0x664D, 0x665B, 0x6661, 0x6673, 0x667D, 0x6689,
    0x668B, 0x6695, 0x6697, 0x669B, 0x66B5, 0x66B9, 0x66C5, 0x66CD, 0x66D1, 0x66E3, 0x66EB, 0x66F5,
    0x6703, 0x6713, 0x6719, 0x671F, 0x6727, 0x6731, 0x6737, 0x673F, 0x6745, 0x6751, 0x675B, 0x676F,
    0x6779, 0x6781, 0x6785, 0x6791, 0x67AB, 0x67BD, 0x67C1, 0x67CD, 0x67DF, 0x67E5, 0x6803, 0x6809,
    0x6811, 0x6817, 0x682D, 0x6839,
};

/* ---- ADXB ---- */

/* The libraries for AHX and for Dolby Pro Logic II put their functions into these pointers; this
 * game has neither of them. */
void (*ahxsetextfunc)(void *ahx, Sint16 *key) = NULL;
void (*pl2encodefunc)(ADXB adxb, Sint16 smpl, Sint16 *in, Sint16 *out) = NULL;
void (*pl2resetfunc)(ADXB adxb) = NULL;

/* the keys for a handle without keys of its own (ADXB_SetExtString) */
static Sint16 adxb_def_k0 = 0;
static Sint16 adxb_def_km = 0;
static Sint16 adxb_def_ka = 0;

static Sint32 adxb_dec_err_mode = 0; /* name inferred, after ADXB_GetDecErrMode */

ADX_BASIC adxb_obj[ADXB_MAX_OBJ];

static Sint32 adxb_get_key(ADXB adxb, Uint8 major, Uint8 minor, Sint32 nsmpl, Sint16 *k0,
                           Sint16 *km, Sint16 *ka);
static void adxb_CallCbDec(ADXB adxb);

/* 0: ADXSJD reports a header that it cannot decode. (PS2 0x134B20; the name is inferred, after
 * ADXB_GetDecErrMode) */
void ADXB_SetDecErrMode(Sint32 mode) {
    adxb_dec_err_mode = mode;
}

/* The name is from Xenoblade Chronicles. */
Sint32 ADXB_GetDecErrMode(void) {
    return adxb_dec_err_mode;
}

void ADXB_Init(void) {
    ADXPD_Init();
    SKG_Init();
    memset(adxb_obj, 0, sizeof(adxb_obj));
    ADXB_SetDecErrMode(0);
}

/* The place for the output while ADXSJD has not set a function of its own: the rest of the ring. */
void *adxb_DefGetWr(void *obj, Sint32 *wpos, Sint32 *nroom, Sint32 *lp_nsmpl) {
    ADXB adxb = obj;

    *wpos = adxb->curwpos;
    *nroom = adxb->pcmbsize - adxb->curwpos;
    *lp_nsmpl = adxb->total_nsmpl - adxb->total_ndecsmpl;
    return adxb->pcmbuf;
}

void adxb_DefAddWr(void *obj, Sint32 wlen, Sint32 wnsmpl) {
    ADXB adxb = obj;

    adxb->curwpos += wnsmpl;
    adxb->total_ndecsmpl += wnsmpl;
}

/* No default volume and panning. The name is inferred, after ADXSJE_ClearAinf of the encoder.
 * (PS2 0x134C08) */
void ADXB_ClearAinf(ADXB adxb) {
    adxb->ainf_len = 0;
    adxb->def_outvol = 0;
    adxb->def_pan[0] = -128;
    adxb->def_pan[1] = -128;
    memset(adxb->ainf, 0, sizeof(adxb->ainf));
}

/* Null when all handles are in use. obuf is the ring of the first channel and has bsize samples;
 * those of the other channels follow at a distance of bdist samples. */
ADXB ADXB_Create(Sint32 maxnch, Sint16 *obuf, Sint32 bsize, Sint32 bdist) {
    ADXB adxb;
    Sint32 no;

    for (no = 0; no < ADXB_MAX_OBJ; no++) {
        if (adxb_obj[no].used == 0) {
            break;
        }
    }
    if (no == ADXB_MAX_OBJ) {
        return NULL;
    }
    adxb = &adxb_obj[no];
    memset(adxb, 0, sizeof(ADX_BASIC));
    adxb->used = 1;
    adxb->xpd = ADXPD_Create();
    if (adxb->xpd == NULL) {
        ADXB_Destroy(adxb);
        return NULL;
    }
    adxb->maxnch = maxnch;
    adxb->pcmbuf = obuf;
    adxb->pcmbsize = bsize;
    adxb->pcmbdist = bdist;
    adxb->getwrfunc = adxb_DefGetWr;
    adxb->getwrobj = adxb;
    adxb->addwrfunc = adxb_DefAddWr;
    adxb->addwrobj = adxb;
    ADXB_ClearAinf(adxb);
    return adxb;
}

void ADXB_Destroy(ADXB adxb) {
    ADXPD xpd;

    if (adxb == NULL) {
        return;
    }
    xpd = adxb->xpd;
    adxb->xpd = NULL;
    ADXPD_Destroy(xpd);
    memset(adxb, 0, sizeof(ADX_BASIC));
    adxb->used = 0;
}

/* Reads the header of an ADX or AHX file. Returns its length, 0 if it is not complete, -1 if it is
 * an AHX file and the game does not have that decoder. */
Sint32 ADXB_DecodeHeaderAdx(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen) {
    Sint16 dlen;
    Uint8 ver;
    Uint8 rev;
    Sint16 key[4];
    Sint16 k0;
    Sint16 km;
    Sint16 ka;
    Sint16 idly[2];
    Sint16 idly2[2];
    Sint32 err;

    adxb->hdcdflag = 1;
    if (ADX_DecodeInfo(ibuf, ibuflen, &dlen, &adxb->code, &adxb->bps, &adxb->blklen, &adxb->nch,
                       &adxb->sfreq, &adxb->total_nsmpl, &adxb->blknsmpl) < 0) {
        return 0;
    }
    if (adxb->code > 4) {
        /* AHX */
        if (adxb->ahx == NULL) {
            ADXERR_CallErrFunc2("E1060101 ADXB_DecodeHeaderAdx: ",
                                "can't play AHX data by this handle");
            return -1;
        }
        adxb->bps = 8;
        adxb->blklen = adxb->nch * 0xC0;
        adxb->blknsmpl = 0x60;
        adxb->fmttype = ADXB_TYPE_AHX;
        adxb->cof = 0;
        adxb->nloop = 0;
        adxb->lp_type = 0;
        adxb->lp_ins_nsmpl = 0;
        adxb->lp_spos = 0;
        adxb->lp_sofst = 0;
        adxb->lp_epos = 0;
        adxb->lp_eofst = 0;
        adxb->total_ndecsmpl = 0;
        if (ADX_DecodeInfoExVer(ibuf, ibuflen, &ver, &rev) < 0) {
            return 0;
        }
        key[0] = 0;
        err = adxb_get_key(adxb, ver, rev, adxb->total_nsmpl, &key[1], &key[2], &key[3]);
        if (err < 0) {
            return -1;
        }
        if (ahxsetextfunc != NULL) {
            ahxsetextfunc(adxb->ahx, key);
        }
    } else {
        if (ADX_DecodeInfoExVer(ibuf, ibuflen, &ver, &rev) < 0) {
            return 0;
        }
        err = adxb_get_key(adxb, ver, rev, adxb->total_nsmpl, &k0, &km, &ka);
        if (err < 0) {
            return -1;
        }
        ADXPD_SetExtPrm(adxb->xpd, k0, km, ka);
        if (ADX_DecodeInfoExADPCM2(ibuf, ibuflen, &adxb->cof) < 0) {
            return 0;
        }
        if (ADX_DecodeInfoExIdly(ibuf, ibuflen, idly, idly2) < 0) {
            return 0;
        }
        ADXPD_SetCoef(adxb->xpd, adxb->sfreq, adxb->cof);
        ADXPD_SetDly(adxb->xpd, idly, idly2);
        ADX_DecodeInfoExLoop(ibuf, ibuflen, &adxb->lp_ins_nsmpl, &adxb->nloop, &adxb->lp_type,
                             &adxb->lp_spos, &adxb->lp_sofst, &adxb->lp_epos, &adxb->lp_eofst);
        ADX_DecodeInfoAinf(ibuf, ibuflen, &adxb->ainf_len, adxb->ainf, &adxb->def_outvol,
                           &adxb->def_pan[0]);
        adxb->fmttype = ADXB_TYPE_ADX;
    }
    adxb->dp.nch = adxb->nch;
    adxb->dp.blksize = adxb->blklen;
    adxb->dp.blknsmpl = adxb->blknsmpl;
    adxb->dp.pcmbuf = adxb->pcmbuf;
    adxb->dp.pcmbsize = adxb->pcmbsize;
    adxb->dp.pcmbdist = adxb->pcmbdist;
    adxb->curwpos = 0;
    return dlen;
}

/* For data without a header, when the handle allows that (def_fmttype): two channels with 48,000
 * samples a second. */
void ADXB_SetDefPrm(ADXB adxb) {
    adxb->hdcdflag = 1;
    adxb->sfreq = 48000;
    adxb->nch = 2;
    adxb->bps = 16;
    adxb->total_nsmpl = 0x7FFFFFFF;
    adxb->blklen = 127;
    adxb->blknsmpl = 1024;
    adxb->fmttype = adxb->def_fmttype;
    adxb->dp.nch = adxb->nch;
    adxb->dp.blksize = adxb->blklen;
    adxb->dp.blknsmpl = adxb->blknsmpl;
    adxb->dp.pcmbuf = adxb->pcmbuf;
    adxb->dp.pcmbsize = adxb->pcmbsize;
    adxb->dp.pcmbdist = adxb->pcmbdist;
    adxb->curwpos = 0;
    adxb->cof = 0;
    adxb->nloop = 0;
    adxb->lp_type = 0;
    adxb->lp_ins_nsmpl = 0;
    adxb->lp_spos = 0;
    adxb->lp_sofst = 0;
    adxb->lp_epos = 0;
    adxb->lp_eofst = 0;
    adxb->total_ndecsmpl = 0;
}

/* Reads the header at the start of ibuf, whatever its format. Returns its length, 0 if it is not
 * complete, -1 if the format is unknown. */
Sint32 ADXB_DecodeHeader(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen) {
    ADXB_ClearAinf(adxb);
    if (*(Uint16 *)ibuf == ADX_HDR) {
        return ADXB_DecodeHeaderAdx(adxb, ibuf, ibuflen);
    }
    if (ADXB_CheckSpsd(ibuf)) {
        return ADXB_DecodeHeaderSpsd(adxb, ibuf, ibuflen);
    }
    if (ADXB_CheckWav(ibuf)) {
        return ADXB_DecodeHeaderWav(adxb, ibuf, ibuflen);
    }
    if (ADXB_CheckAiff(ibuf)) {
        return ADXB_DecodeHeaderAiff(adxb, ibuf, ibuflen);
    }
    if (ADXB_CheckAu(ibuf)) {
        return ADXB_DecodeHeaderAu(adxb, ibuf, ibuflen);
    }
    return -1;
}

void ADXB_EntryGetWrFunc(ADXB adxb, ADXB_GETWR_FUNC func, void *obj) {
    adxb->getwrfunc = func;
    adxb->getwrobj = obj;
}

Sint16 *ADXB_GetPcmBuf(ADXB adxb) {
    return adxb->pcmbuf;
}

/* ADXB_TYPE_* */
Sint32 ADXB_GetFormat(ADXB adxb) {
    return adxb->fmttype;
}

Sint32 ADXB_GetSfreq(ADXB adxb) {
    return adxb->sfreq;
}

/* Number of output channels: Dolby Pro Logic II makes two of one. */
Sint32 ADXB_GetNumChan(ADXB adxb) {
    if (adxb->nch == 1 && adxb->pl2 != NULL) {
        return 2;
    }
    return adxb->nch;
}

/* Bits per sample of the data. (PS2 0x135320) */
Sint32 ADXB_GetFmtBps(ADXB adxb) {
    return adxb->bps;
}

Sint32 ADXB_GetOutBps(ADXB adxb) {
    if (adxb->fmttype == ADXB_TYPE_ADX) {
        return 16;
    }
    if (adxb->fmttype == ADXB_TYPE_SPSD) {
        if (adxb->cdctype == 2) {
            return 4;
        }
        if (adxb->cdctype == 1) {
            return 8;
        }
        return 16;
    }
    if (adxb->fmttype == ADXB_TYPE_WAV) {
        if (adxb->cdctype == 2) {
            return 4;
        }
        return 16;
    }
    return 16;
}

Sint32 ADXB_GetBlkSmpl(ADXB adxb) {
    return adxb->blknsmpl;
}

/* Number of samples of each channel. */
Sint32 ADXB_GetTotalNumSmpl(ADXB adxb) {
    return adxb->total_nsmpl;
}

Sint32 ADXB_GetNumLoop(ADXB adxb) {
    return adxb->nloop;
}

Sint32 ADXB_GetLpStartPos(ADXB adxb) {
    return adxb->lp_spos;
}

Sint32 ADXB_GetLpStartOfst(ADXB adxb) {
    if (adxb == NULL) {
        return 0;
    }
    return adxb->lp_sofst;
}

Sint32 ADXB_GetLpEndPos(ADXB adxb) {
    return adxb->lp_epos;
}

Sint32 ADXB_GetLpEndOfst(ADXB adxb) {
    return adxb->lp_eofst;
}

/* Length of the part of the header with the default volume and panning; 0 without one. */
Sint32 ADXB_GetAinfLen(ADXB adxb) {
    return adxb->ainf_len;
}

Sint16 ADXB_GetDefOutVol(ADXB adxb) {
    return adxb->def_outvol;
}

/* -128: none. */
Sint16 ADXB_GetDefPan(ADXB adxb, Sint32 chno) {
    return adxb->def_pan[chno];
}

/* Saves what decoding needs to continue from here: the last samples and the key. */
void ADXB_TakeSnapshot(ADXB adxb) {
    ADXPD_GetDly(adxb->xpd, adxb->dly[0], adxb->dly[1]);
    ADXPD_GetExtPrm(adxb->xpd, &adxb->extprm[0], &adxb->extprm[1], &adxb->extprm[2]);
}

void ADXB_RestoreSnapshot(ADXB adxb) {
    ADXPD_SetDly(adxb->xpd, adxb->dly[0], adxb->dly[1]);
    ADXPD_SetExtPrm(adxb->xpd, adxb->extprm[0], adxb->extprm[1], adxb->extprm[2]);
}

/* Makes the keys for encrypted files of version 4.08 from the string str. (PS2 0x135490) */
void ADXB_SetExtString(ADXB adxb, const Char8 *str) {
    Sint16 k0;
    Sint16 km;
    Sint16 ka;

    SKG_GenerateKey(str, strlen(str), &k0, &km, &ka);
    adxb->key[0] = k0;
    adxb->key[1] = km;
    adxb->key[2] = ka;
}

/* The keys for every handle without keys of its own. (PS2 0x1354F8) */
void ADXB_SetDefExtString(const Char8 *str) {
    SKG_GenerateKey(str, strlen(str), &adxb_def_k0, &adxb_def_km, &adxb_def_ka);
}

/* The keys of a file: before version 4.00 there are none, version 4.08 has those of the handle, and
 * from 4.10 on they are made from the number of samples. */
static Sint32 adxb_get_key(ADXB adxb, Uint8 major, Uint8 minor, Sint32 nsmpl, Sint16 *k0,
                           Sint16 *km, Sint16 *ka) {
    Char8 str[16];

    if (major < 4) {
        *k0 = 0;
        *km = 0;
        *ka = 0;
    } else if (minor >= 0x10) {
        sprintf(str, "%08X", (unsigned int)nsmpl);
        SKG_GenerateKey(str, 8, k0, km, ka);
    } else if (minor >= 8) {
        if (adxb->key[0] == 0 && adxb->key[1] == 0 && adxb->key[2] == 0) {
            adxb->key[0] = adxb_def_k0;
            adxb->key[1] = adxb_def_km;
            adxb->key[2] = adxb_def_ka;
        }
        *k0 = adxb->key[0];
        *km = adxb->key[1];
        *ka = adxb->key[2];
    } else {
        *k0 = 0;
        *km = 0;
        *ka = 0;
    }
    return 0;
}

Sint32 ADXB_GetStat(ADXB adxb) {
    return adxb->stat;
}

/* Enters the data to be decoded next.
 * (sic) Nothing checks the divisors, which a bad header can make 0: with a block length of 0,
 * without channels, or with fewer than 8 bits for a sample. */
void ADXB_EntryData(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen) {
    if (adxb->fmttype == ADXB_TYPE_ADX) {
        adxb->dp.ibuf = ibuf;
        adxb->dp.niblk = ibuflen / adxb->blklen;
        adxb->ndecsmpl = 0;
    } else {
        adxb->dp.ibuf = ibuf;
        adxb->dp.niblk = ibuflen / (adxb->bps / 8 * adxb->nch);
        adxb->ndecsmpl = 0;
    }
    adxb->total_decsmpl = 0;
    adxb->total_decdtlen = 0;
    adxb->field_0xEC = 0;
    adxb->cb_nbyte = 0;
}

void ADXB_Start(ADXB adxb) {
    if (adxb->stat == ADXB_STAT_STOP) {
        adxb->stat = ADXB_STAT_DECODE;
    }
}

void ADXB_Stop(ADXB adxb) {
    if (adxb->pl2 != NULL) {
        pl2resetfunc(adxb);
    }
    ADXPD_Stop(adxb->xpd);
    adxb->stat = ADXB_STAT_STOP;
}

/* Makes the handle ready for the next step after a finished one. */
void ADXB_Reset(ADXB adxb) {
    if (adxb->stat == ADXB_STAT_DONE) {
        ADXPD_Reset(adxb->xpd);
        adxb->curwpos = 0;
        adxb->stat = ADXB_STAT_STOP;
    }
}

/* Number of bytes that the last step decoded. */
Sint32 ADXB_GetDecDtLen(ADXB adxb) {
    return adxb->total_decdtlen;
}

/* Number of samples of each channel that the last step decoded. */
Sint32 ADXB_GetDecNumSmpl(ADXB adxb) {
    return adxb->total_decsmpl;
}

/* The name is inferred, after ADXT_SetCbDec. (PS2 0x1357A8) */
void ADXB_SetCbDec(ADXB adxb, ADXB_DECODE_FUNC func, void *obj) {
    adxb->cb_func = func;
    adxb->cb_obj = obj;
}

/* Starts to decode nblk mono blocks. (PS2 0x1357C0) */
void ADXB_EvokeExpandMono(ADXB adxb, Sint32 nblk) {
    AdxDecPara *dp = &adxb->dp;
    ADXPD xpd;
    Sint16 *obuf_l;

    obuf_l = dp->pcmbuf;
    obuf_l += dp->wpos;
    xpd = adxb->xpd;
    ADXPD_EntryMono(xpd, dp->ibuf, nblk, obuf_l, NULL);
    ADXPD_Start(xpd);
}

/* Starts to decode nblk blocks of each channel. (PS2 0x135810) */
void ADXB_EvokeExpandSte(ADXB adxb, Sint32 nblk) {
    AdxDecPara *dp = &adxb->dp;
    ADXPD xpd;
    Sint16 *obuf_l;

    obuf_l = dp->pcmbuf;
    obuf_l += dp->wpos;
    xpd = adxb->xpd;
    ADXPD_EntrySte(xpd, dp->ibuf, nblk * 2, obuf_l, &obuf_l[dp->pcmbdist]);
    ADXPD_Start(xpd);
}

/* Starts to decode nblk mono blocks into both rings, where ADXB_ExecOneAdx encodes them as Dolby
 * Pro Logic II afterwards. (PS2 0x135868) */
void ADXB_EvokeExpandPl2(ADXB adxb, Sint32 nblk) {
    AdxDecPara *dp = &adxb->dp;
    ADXPD xpd;
    Sint16 *obuf_l;

    obuf_l = dp->pcmbuf;
    obuf_l += dp->wpos;
    xpd = adxb->xpd;
    ADXPD_EntryPl2(xpd, dp->ibuf, nblk, obuf_l, &obuf_l[dp->pcmbdist]);
    ADXPD_Start(xpd);
}

/* Starts to decode as many blocks as the input has, the ring has room for and there are up to the
 * end of the data. The last block may go beyond the end of the ring: ADXB_EndDecode copies that
 * part to the start. */
void ADXB_EvokeDecode(ADXB adxb) {
    AdxDecPara *dp = &adxb->dp;
    Sint32 niblk;
    Sint32 nendsmpl;
    Sint32 ofst;
    Sint32 pcmbsize;
    Sint32 lppos;
    Sint32 ndelblk;
    Sint32 nroom;
    Sint32 nendblk;
    Sint32 wpos;
    Sint32 blknsmpl;
    Sint32 nendblksmpl;

    blknsmpl = dp->blknsmpl;
    wpos = dp->wpos;
    pcmbsize = dp->pcmbsize;
    nroom = dp->nroom;
    niblk = dp->niblk / dp->nch;
    lppos = dp->lp_nsmpl;
    ofst = lppos + blknsmpl - 1;
    ndelblk = ofst / blknsmpl;
    nendsmpl = (blknsmpl - 1) - ofst % blknsmpl;
    nendblk = (blknsmpl + (pcmbsize - wpos) - 1) / blknsmpl;
    nendblksmpl = nendblk * blknsmpl;
    if (ndelblk < nendblk && wpos + nendblksmpl - nendsmpl < pcmbsize) {
        nendblk++;
    }
    if (lppos < nroom) {
        nroom += nendsmpl;
    }
    if (niblk > nroom / blknsmpl) {
        niblk = nroom / blknsmpl;
    }
    if (niblk > ndelblk) {
        niblk = ndelblk;
    }
    if (niblk > nendblk) {
        niblk = nendblk;
    }
    if (dp->nch == 2) {
        ADXB_EvokeExpandSte(adxb, niblk);
    } else if (adxb->pl2 != NULL) {
        ADXB_EvokeExpandPl2(adxb, niblk);
    } else {
        ADXB_EvokeExpandMono(adxb, niblk);
    }
}

void memcpy2(Sint16 *dst, const Sint16 *src, Sint32 nword) {
    while (nword-- > 0) {
        *dst++ = *src++;
    }
}

/* Copies the nxsmpl samples behind the end of the two rings to their start. */
void ADXB_CopyExtraBufSte(Sint16 *obuf, Sint32 obsize, Sint32 obdist, Sint32 nxsmpl) {
    memcpy2(obuf, &obuf[obsize], nxsmpl);
    memcpy2(&obuf[obdist], &obuf[obdist + obsize], nxsmpl);
}

void ADXB_CopyExtraBufMono(Sint16 *obuf, Sint32 obsize, Sint32 obdist, Sint32 nxsmpl) {
    memcpy2(obuf, &obuf[obsize], nxsmpl);
}

/* Counts what the expander has decoded. The last block of the data is filled up to its full size:
 * those samples do not count. The output needs room for a block behind the end of each ring. */
void ADXB_EndDecode(ADXB adxb) {
    AdxDecPara *dp = &adxb->dp;
    Sint32 blknsmpl;
    Sint32 blksize;
    Sint32 wpos;
    Sint16 *pcmbuf;
    Sint32 pcmbsize;
    Sint32 pcmbdist;
    Sint32 lppos;
    Sint32 ndelblk;
    Sint32 ndelsmpl;
    Sint32 ndecblk;
    Sint32 ndecsmpl;

    blknsmpl = dp->blknsmpl;
    blksize = dp->blksize;
    wpos = dp->wpos;
    pcmbuf = dp->pcmbuf;
    pcmbsize = adxb->pcmbsize;
    pcmbdist = adxb->pcmbdist;
    lppos = dp->lp_nsmpl;

    ndelblk = (lppos + blknsmpl - 1) / blknsmpl;
    ndelsmpl = (blknsmpl - 1) - (lppos + blknsmpl - 1) % blknsmpl;
    ndecblk = ADXPD_GetNumBlk(adxb->xpd);
    ndecsmpl = ndecblk * blknsmpl / dp->nch;
    if (ndelblk * dp->nch <= ndecblk) {
        ndecsmpl -= ndelsmpl;
    }

    adxb->total_decsmpl = ndecsmpl;
    adxb->total_decdtlen = ndecblk * blksize;

    wpos += ndecsmpl;
    if (wpos >= pcmbsize) {
        wpos -= pcmbsize;
        if (dp->nch == 2 || adxb->pl2 != NULL) {
            ADXB_CopyExtraBufSte(pcmbuf, pcmbsize, pcmbdist, wpos);
        } else {
            ADXB_CopyExtraBufMono(pcmbuf, pcmbsize, pcmbdist, wpos);
        }
    }
}

void ADXB_ExecOneAdx(ADXB adxb) {
    Sint32 i;
    ADXPD xpd;

    if (adxb->stat == ADXB_STAT_DECODE && ADXPD_GetStat(adxb->xpd) == ADXPD_STAT_STOP) {
        adxb->getwrfunc(adxb->getwrobj, &adxb->dp.wpos, &adxb->dp.nroom, &adxb->dp.lp_nsmpl);
        ADXB_EvokeDecode(adxb);
        adxb->stat = ADXB_STAT_WRITE;
    }
    if (adxb->stat == ADXB_STAT_WRITE) {
        ADXPD_ExecHndl(adxb->xpd);
        if (ADXPD_GetStat(adxb->xpd) == ADXPD_STAT_DONE) {
            if (adxb->pl2 != NULL) {
                xpd = adxb->xpd;
                ADXCRS_Lock();
                for (i = 0; i < xpd->ndecblk * 32; i++) {
                    pl2encodefunc(adxb, xpd->xprm.obuf_l[i], &xpd->xprm.obuf_l[i],
                                  &xpd->xprm.obuf_r[i]);
                }
                ADXCRS_Unlock();
            }
            ADXB_EndDecode(adxb);
            ADXPD_Reset(adxb->xpd);
            adxb->addwrfunc(adxb->addwrobj, adxb->total_decdtlen, adxb->total_decsmpl);
            adxb->stat = ADXB_STAT_DONE;
        }
    }
}

/* Does one step. */
void ADXB_ExecHndl(ADXB adxb) {
    if (adxb->fmttype == ADXB_TYPE_ADX) {
        ADXB_ExecOneAdx(adxb);
    } else if (adxb->fmttype == ADXB_TYPE_AHX) {
        ADXB_ExecOneAhx(adxb);
    } else if (adxb->fmttype == ADXB_TYPE_SPSD) {
        ADXB_ExecOneSpsd(adxb);
    } else if (adxb->fmttype == ADXB_TYPE_AIFF) {
        ADXB_ExecOneAiff(adxb);
    } else if (adxb->fmttype == ADXB_TYPE_AU) {
        ADXB_ExecOneAu(adxb);
    } else if (adxb->fmttype == ADXB_TYPE_WAV) {
        ADXB_ExecOneWav(adxb);
    }
    if (adxb->cb_func != NULL) {
        adxb_CallCbDec(adxb);
    }
}

/* The callback gets the number of bytes of input that were used since the last call and the number
 * of bytes put out. The name is inferred, after ADXB_SetCbDec. (PS2 0x135E48) */
static void adxb_CallCbDec(ADXB adxb) {
    Sint32 nbyte;
    Sint32 nsmpl;

    nsmpl = adxb->total_decsmpl;
    nbyte = adxb->total_decdtlen - adxb->cb_nbyte;
    if (nbyte < 0) {
        nbyte = 0x7FFFFFFF - adxb->cb_nbyte + adxb->total_decdtlen;
    }
    adxb->cb_func(adxb->cb_obj, nbyte, nsmpl * 2 * adxb->nch);
    adxb->cb_nbyte = adxb->total_decdtlen;
}
