#ifndef GAME_EVENT_EVENTMOVIEKIND_H
#define GAME_EVENT_EVENTMOVIEKIND_H

/* Timing category stored in EventMovieEntry::kind and passed to EventMovieManager::GetNext and
 * StageTriggerEvent::StartEvent as a filter (names inferred from StageSequencePlayStory and
 * StageActionGoalAction; confirmed to be an enumeration by the PS2 release SLUS-21261, which masks
 * the filter to one byte at 0x526090 and 0x5267F8 and loads and stores EventMovieEntry::kind as one
 * byte at 0x52680C, 0x526838, and 0x52683C). */
enum EventMovieKind { EVENT_MOVIE_PRE_STAGE = 0, EVENT_MOVIE_POST_STAGE = 1, EVENT_MOVIE_ANY = 2 };

#endif
