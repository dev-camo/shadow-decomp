/* CRI SFA (adx_sfa.c): counts how often it is started for the sound of movies (sfd_adxt.c). */
#include "CRI/adx_t.h"

Sint32 sfa_init_cnt = 0;

void SFA_Init(void) {
    sfa_init_cnt++;
}

void SFA_Finish(void) {
    sfa_init_cnt--;
}
