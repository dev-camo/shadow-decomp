#ifndef GAME_FN_801DDDD4_H
#define GAME_FN_801DDDD4_H

extern "C" {
/* Builds an 18 by 18 table from the one in Game/fn_801DDDD4.cpp (a nonzero byte sets the bit),
 * gives the CharaColliManager 18 groups with SetGroupCount and copies the table into its
 * m_groupTable (behaviour from its body; called at USA 0x800C915C). */
void fn_801DDDD4(void);
}

#endif
