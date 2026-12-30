/* SPDX-License-Identifier: GPL-2.0-only
 * What the page (../doom_app.c) and the game's task share: all of it
 * between kit_lock and kit_unlock, but where said. */
#ifndef OWN_H
#define OWN_H

#include <stdint.h>

#define GAME_W 320
#define GAME_H 200

enum { G_LOADS, G_PLAYS, G_NO_WAD, G_NO_CARD, G_ERROR, G_QUIT };

struct own {
    uint16_t frame[GAME_W * GAME_H];    /* RGB565: the game's while !full, the page's while full */
    volatile int full;                  /* 1: a new picture; the page puts it back to 0 once it is drawn */
    volatile int state;                 /* G_* */
    int menu;                           /* a menu or a question is up: the keys move in it */
    int turn;                           /* MAIN's steps, not used yet */
    uint8_t key[32];                    /* a ring: doomkeys.h's key, down with the top bit of down[] */
    uint8_t down[32];
    unsigned put, got;
    char wad[13];
    char why[100];                      /* G_ERROR: the game's own words */
    unsigned pictures, reads, waited;   /* waited: ms for the card */
};
extern struct own own;

void own_main(void);

#endif
