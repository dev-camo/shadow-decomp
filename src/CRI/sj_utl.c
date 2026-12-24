/* CRI SJ (sj_utl.c): divides chunks and reads tagged records. A record starts with 0x10 bytes: the
 * tag (seven characters and a zero) and the length of the data behind them (seven hexadecimal
 * digits and a zero). */
#include <stddef.h>
#include <string.h>

#include "CRI/sj.h"

#define SJ_TAG_LEN_OFS 8
#define SJ_TAG_SIZE 0x10

/* ASCII hexadecimal digits map to their numeric values ('0'..'9' to 0..9, 'A'..'F' and 'a'..'f' to
 * 10..15); all other entries are zero. The table has 112 entries, so characters above 'o' are not
 * covered. */
// clang-format off
Uint32 sj_hexstr_to_val_tbl[112] = {
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  /* 0x00..0x0F */
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  /* 0x10..0x1F */
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  /* 0x20..0x2F */
     0,  1,  2,  3,  4,  5,  6,  7,  8,  9,  0,  0,  0,  0,  0,  0,  /* 0x30..0x3F */
     0, 10, 11, 12, 13, 14, 15,  0,  0,  0,  0,  0,  0,  0,  0,  0,  /* 0x40..0x4F */
     0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  /* 0x50..0x5F */
     0, 10, 11, 12, 13, 14, 15,  0,  0,  0,  0,  0,  0,  0,  0,  0,  /* 0x60..0x6F */
};
// clang-format on

/* Splits a chunk: *ck1 gets its first `nbyte` bytes (or all of them), *ck2 the rest. `ck` may be
 * the same record as `ck1` or `ck2`. */
void SJ_SplitChunk(SJCK *ck, Sint32 nbyte, SJCK *ck1, SJCK *ck2) {
    *ck1 = *ck;
    ck2->len = ck1->len;
    if (ck1->len > nbyte) {
        ck1->len = nbyte;
    }
    ck2->len -= ck1->len;
    if (ck2->len == 0) {
        ck2->data = NULL;
    } else {
        ck2->data = ck1->data + ck1->len;
    }
}

/* The value of a number written as seven hexadecimal digits. */
Sint32 sj_hexstr_to_val(const Char8 *str) {
    Sint32 val;

    val = sj_hexstr_to_val_tbl[str[0]];
    val = (val << 4) + sj_hexstr_to_val_tbl[str[1]];
    val = (val << 4) + sj_hexstr_to_val_tbl[str[2]];
    val = (val << 4) + sj_hexstr_to_val_tbl[str[3]];
    val = (val << 4) + sj_hexstr_to_val_tbl[str[4]];
    val = (val << 4) + sj_hexstr_to_val_tbl[str[5]];
    val = (val << 4) + sj_hexstr_to_val_tbl[str[6]];
    return val;
}

/* Gives the data of a tagged record. */
void SJ_GetTagContent(Sint8 *tag, SJCK *cko) {
    cko->data = &tag[SJ_TAG_SIZE];
    cko->len = sj_hexstr_to_val((Char8 *)&tag[SJ_TAG_LEN_OFS]);
}

/* Finds the record tagged `kw` in the chunk; *cko receives its data. The search ends at a record
 * tagged `endkw` (NULL: none). Returns the record, or NULL. */
Sint8 *SJ_SearchTag(SJCK *cki, const Char8 *kw, const Char8 *endkw, SJCK *cko) {
    Sint8 *tag;
    Sint8 *end;

    cko->data = NULL;
    cko->len = 0;
    end = cki->data + cki->len;
    tag = cki->data;
    while (tag < end) {
        if (strncmp((Char8 *)tag, kw, 7) == 0) {
            SJ_GetTagContent(tag, cko);
            break;
        }
        if (endkw != NULL && strncmp((Char8 *)tag, endkw, 7) == 0) {
            return NULL;
        }
        tag += sj_hexstr_to_val((Char8 *)&tag[SJ_TAG_LEN_OFS]) + SJ_TAG_SIZE;
    }
    if (tag < end) {
        return tag;
    }
    return NULL;
}
