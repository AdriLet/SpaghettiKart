#ifndef _RUMBLE_H
#define _RUMBLE_H

#include <libultraship.h>
#include <common_structs.h>

/**
 * Controller rumble. The original game has no Rumble Pak support: this adds it on top of the
 * game events (items, crashes, boosts, mini-turbos, landings, kart contacts).
 *
 * Strength is a duty cycle applied frame by frame, like a real Rumble Pak driven by a game.
 */
#define RUMBLE_WEAK 1   // motor on 1 frame out of 2
#define RUMBLE_MEDIUM 2 // motor on 2 frames out of 3
#define RUMBLE_STRONG 3 // motor always on

#define RUMBLE_CVAR "gEnhancements.Rumble"

void rumble_update(void);
void rumble_start(Player* player, s32 frames, s32 level);
void rumble_triggers(Player* player);
void rumble_mini_turbo(Player* player);
void rumble_landing(Player* player, s32 effectsBefore, s32 airFrames);
void rumble_kart_contact(Player* playerOne, Player* playerTwo);

#endif // _RUMBLE_H
