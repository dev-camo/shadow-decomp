/* CRI ADXF (adx_fini.c, ADXF/GC Ver.7.30): the variables of the file layer, how they are set up and
 * how they are cleared. The functions for the files are in adx_fs.c.
 */
#include <string.h>

#include "CRI/adx_f.h"

const Char8 adxf_build[] =
    "\nADXF/GC Ver.7.30 Build:Feb 28 2005 15:49:08\n\0Append: MW2407 GC20Apr2004Patch2\n";

/* The files of the library whose version string is an array like this one keep its address in a
 * static variable, which has this name in the other files. */
static const Char8 *cri_verstr_ptr;

Sint32 adxf_init_cnt = 0;
ADX_FS adxf_obj[ADXF_OBJ_MAX];
ADXF_PTINFO *adxf_ptinfo[ADXF_PART_MAX];
Sint32 adxf_ocbi_fg;
ADXF_CMD_HSTRY adxf_cmd_hstry[ADXF_CMD_HSTRY_MAX];
Uint16 adxf_cmd_ncall[ADXF_CMD_NUM_MAX];
Sint32 adxf_hstry_no;
Sint32 adxf_flno;
ADXF adxf_ldptnw_hn;
Sint32 adxf_ldptnw_ptid;
Sint32 adxf_ldptnw_last_stat;

/* Counts its users; only the first call does something. */
void ADXF_Init(void) {
    cri_verstr_ptr = adxf_build;
    if (adxf_init_cnt == 0) {
        memset(adxf_obj, 0, sizeof(adxf_obj));
        memset(adxf_ptinfo, 0, sizeof(adxf_ptinfo));
        memset(adxf_cmd_hstry, 0xFF, sizeof(adxf_cmd_hstry));
        memset(adxf_cmd_ncall, 0, sizeof(adxf_cmd_ncall));
        adxf_hstry_no = 0;
        adxf_ocbi_fg = 0;
        adxf_flno = 0;
        adxf_ldptnw_hn = NULL;
        adxf_ldptnw_ptid = -1;
        adxf_ldptnw_last_stat = ADXF_STAT_STOP;
    }
    adxf_init_cnt++;
}

/* The last user's call closes all files. */
void ADXF_Finish(void) {
    if (--adxf_init_cnt == 0) {
        ADXF_CloseAll();
        adxf_ldptnw_last_stat = ADXF_STAT_STOP;
        adxf_ldptnw_ptid = -1;
        adxf_ldptnw_hn = NULL;
        adxf_flno = 0;
        adxf_ocbi_fg = 0;
        adxf_hstry_no = 0;
        memset(adxf_cmd_ncall, 0, sizeof(adxf_cmd_ncall));
        memset(adxf_cmd_hstry, 0xFF, sizeof(adxf_cmd_hstry));
        memset(adxf_ptinfo, 0, sizeof(adxf_ptinfo));
        memset(adxf_obj, 0, sizeof(adxf_obj));
    }
}
