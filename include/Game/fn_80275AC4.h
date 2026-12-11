#ifndef GAME_FN_80275AC4_H
#define GAME_FN_80275AC4_H

/* The load and unload hooks of the six special weapons and the two functions that call them all
 * (placeholder names). Each weapon's file defines its pair; that they are load and unload hooks is
 * inferred from the calls they make, which match Weapon::HeavyShot's Initialize and Finalize. */
extern "C" {
/* Calls the six unload hooks (behaviour from its body); fn_8005E26C calls it. */
void fn_80275AC4(void);
/* Calls the six load hooks (behaviour from its body); fn_8005E300 calls it. */
void fn_80275AF8(void);

void fn_80275984(void); /* heal cannon, unload (does nothing) */
void fn_80275988(void); /* heal cannon, load */
void fn_80275D14(void); /* katana, unload */
void fn_80275D40(void); /* katana, load */
void fn_802763AC(void); /* Omochao gun, unload (does nothing) */
void fn_802763B0(void); /* Omochao gun, load */
void fn_80276B34(void); /* satellite laser, unload */
void fn_80276B60(void); /* satellite laser, load */
void fn_80276EBC(void); /* shadow rifle, unload */
void fn_80276EE0(void); /* shadow rifle, load */
void fn_8027734C(void); /* vacuum egg, unload (does nothing) */
void fn_80277350(void); /* vacuum egg, load */
}

#endif
