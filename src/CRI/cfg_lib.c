/* CRI CFG (cfg_lib.c): a table of named settings for the other libraries.
 *
 * The PlayStation 2 release has the library as "CRI CFG" version 1.002, with functions that set the
 * table up (0x149C50), take it away (0x149CD0) and enter a setting (0x149DD0). Nothing in this game
 * calls them, so the table is always empty. The names of the variables and of cricfg_SearchItem are
 * inferred. */
#include <string.h>

#include "CRI/cricfg.h"
#include "layout_check.h"

#define CRICFG_NAME_LEN 12

typedef struct {
    /* 0x00 */ Char8 name[CRICFG_NAME_LEN];
    /* 0x0C */ Sint32 value;
} CRICFG_ITEM;
CHECK_SIZEOF(CRICFG_ITEM, 0x10);

static CRICFG_ITEM *cricfg_item;
static Sint32 cricfg_num_item;

/* The setting with this name, or NULL. (PS2 0x149D38) */
static CRICFG_ITEM *cricfg_SearchItem(const Char8 *name) {
    CRICFG_ITEM *item;
    Sint32 i;

    if (*name == '\0') {
        return NULL;
    }
    item = cricfg_item;
    for (i = 0; i < cricfg_num_item; i++, item++) {
        if (strncmp(item->name, name, CRICFG_NAME_LEN) == 0) {
            return item;
        }
    }
    return NULL;
}

/* Reads a setting: 0, -1 without a table or -3 when there is no setting with this name.
 * (PS2 0x149E48) */
Sint32 CRICFG_Read(const Char8 *name, Sint32 *value) {
    CRICFG_ITEM *item;

    if (cricfg_item == NULL) {
        return -1;
    }
    item = cricfg_SearchItem(name);
    if (item == NULL) {
        return -3;
    }
    *value = item->value;
    return 0;
}
