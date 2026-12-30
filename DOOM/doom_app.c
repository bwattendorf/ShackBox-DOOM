/* SPDX-License-Identifier: GPL-2.0-only
 * DOOM.BIN: Doom on an IC-705 with ShackBox, a card app made with the
 * ShackBox SDK. The game runs on a task of its own (own/); this page shows
 * its pictures and hands it the dials and the keys. PTT does nothing in it:
 * an SDK app cannot transmit. */
#include "app_kit.h"
#include "kit_file.h"
#include "kit_listen.h"
#include "kit_page.h"
#include "kit_task.h"
#include "lib.h"
#include "own/own.h"
#include "own/doomkeys.h"
#include "popup.h"
#include "remote.h"
#include "theme.h"

#define SIDE_W 76
#define KEYS   8

enum { RUN, BACK, LEFT, RIGHT, FIRE, USE, GUN, MENU };

static const char *const in_game[KEYS] = { "RUN", "BACK", "< STEP", "STEP >", "FIRE", "OPEN", "WEAPON", "MENU" };
static const char *const in_menu[KEYS] = { "UP", "DOWN", "LESS", "MORE", "ENTER", "YES", "NO", "MENU" };
static const uint8_t game_key[KEYS] = { KEY_UPARROW, KEY_DOWNARROW, KEY_STRAFE_L, KEY_STRAFE_R, KEY_FIRE, KEY_USE, ']', KEY_ESCAPE };
static const uint8_t menu_key[KEYS] = { KEY_UPARROW, KEY_DOWNARROW, KEY_LEFTARROW, KEY_RIGHTARROW, KEY_ENTER, 'y', 'n', KEY_ESCAPE };

static struct {
    lv_obj_t *picture, *note, *key[KEYS], *label[KEYS];
    lv_image_dsc_t dsc;
    void (*exit)(void);
    int menu, shown, running;           /* running: RUN stays down until touched again, or BACK */
    int state;
    unsigned reads;
    uint8_t held[KEYS];                 /* the game's key that went down with this one; 0 up */
    int drawn;                          /* 1: the picture is with the screen */
} ui;

static void press(uint8_t k, int down)
{
    kit_lock();
    if (own.put - own.got < 32) {
        own.key[own.put % 32] = k;
        own.down[own.put % 32] = (uint8_t)down;
        own.put++;
    }
    kit_unlock();
}

static void run(int on)
{
    if (on == ui.running)
        return;
    ui.running = on;
    press(KEY_UPARROW, on);
    ui_tile_style(ui.key[RUN], on ? UI_TILE_CYAN : UI_TILE_NORMAL);
}

static void on_key(lv_event_t *e)
{
    int k = (int)(intptr_t)lv_event_get_user_data(e), down = lv_event_get_code(e) == LV_EVENT_PRESSED;

    if (ui.state != G_PLAYS)
        return;
    if (!down) {
        if (ui.held[k])
            press(ui.held[k], 0);
        ui.held[k] = 0;
        return;
    }
    if (!ui.menu && k == RUN) {
        run(!ui.running);
        return;
    }
    if (k == BACK || k == MENU)
        run(0);
    ui.held[k] = ui.menu ? menu_key[k] : game_key[k];
    press(ui.held[k], 1);
}

static void build(lv_obj_t *root, int top, void (*exit)(void))
{
    int h = (LV_VER_RES - KIT_PAGE_TOP - top) / 4;

    memset(&ui, 0, sizeof ui);
    ui.exit = exit;
    ui.state = -1;
    ui.dsc.header.magic = LV_IMAGE_HEADER_MAGIC;
    ui.dsc.header.cf = LV_COLOR_FORMAT_RGB565;
    ui.dsc.header.w = GAME_W;
    ui.dsc.header.h = GAME_H;
    ui.dsc.header.stride = GAME_W * 2;
    ui.dsc.data_size = sizeof own.frame;
    ui.dsc.data = (const uint8_t *)own.frame;
    ui.picture = lv_image_create(root);
    lv_image_set_src(ui.picture, &ui.dsc);
    lv_obj_set_pos(ui.picture, (LV_HOR_RES - GAME_W) / 2, top + (4 * h - GAME_H) / 2);
    ui.note = ui_text(root, &ui_font_semi_14, UI_FG, "Starting...");
    lv_obj_set_width(ui.note, GAME_W - 24);
    lv_obj_set_pos(ui.note, (LV_HOR_RES - GAME_W) / 2 + 12, top + 24);
    for (int i = 0; i < KEYS; i++) {
        lv_obj_t *k = ui_box(root, i < 4 ? 2 : LV_HOR_RES - SIDE_W - 2, top + i % 4 * h + 2, SIDE_W, h - 4);

        ui_tile_style(k, UI_TILE_NORMAL);
        lv_obj_add_flag(k, LV_OBJ_FLAG_CLICKABLE);
        lv_obj_add_event_cb(k, on_key, LV_EVENT_PRESSED, (void *)(intptr_t)i);
        lv_obj_add_event_cb(k, on_key, LV_EVENT_RELEASED, (void *)(intptr_t)i);
        lv_obj_add_event_cb(k, on_key, LV_EVENT_PRESS_LOST, (void *)(intptr_t)i);
        ui.key[i] = k;
        ui.label[i] = ui_text(k, &ui_font_semi_14, UI_FG, in_game[i]);
        lv_obj_center(ui.label[i]);
    }
    if (kit_task(own_main, 48))
        own.state = G_ERROR, format(own.why, sizeof own.why, "Not enough memory");
}

static void note(int state)
{
    static char t[300];

    ui.state = state;
    switch (state) {
    case G_NO_WAD:
        format(t, sizeof t, "Doom needs its data file, a WAD, in this\nfolder of the card:\n\\SHACKBOX\\APPDATA\\DOOM\\\n\n"
               "DOOM.WAD, DOOM2.WAD or DOOM1.WAD of\nyour own, or the free Freedoom\n(freedoom.github.io), its files renamed\n"
               "FREEDM1.WAD and FREEDM2.WAD.");
        break;
    case G_NO_CARD:
        format(t, sizeof t, "No card");
        break;
    case G_ERROR:
        format(t, sizeof t, "The game stopped:\n%s", own.why);
        break;
    default:
        format(t, sizeof t, "Starting...");
    }
    lv_label_set_text(ui.note, t);
    if (state == G_PLAYS) {
        lv_obj_add_flag(ui.note, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(ui.picture, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_remove_flag(ui.note, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(ui.picture, LV_OBJ_FLAG_HIDDEN);
    }
}

static void update(void)
{
    int state = own.state;
    static char t[60];

    if (kit_task_state() == KIT_TASK_NO_STACK && state != G_ERROR) {
        format(own.why, sizeof own.why, "its stack is full");
        state = own.state = G_ERROR;
    }
    if (state == G_QUIT) {
        ui.exit();
        return;
    }
    if (state != ui.state)
        note(state);
    if (state == G_LOADS && own.reads / 8 != ui.reads) {        /* a sign of life: some 15 s on the card */
        ui.reads = own.reads / 8;
        format(t, sizeof t, "Reading %s from the card... %u", own.wad, own.reads);
        lv_label_set_text(ui.note, t);
    }
    if (own.menu != ui.menu) {
        ui.menu = own.menu;
        if (ui.menu)
            run(0);
        for (int i = 0; i < KEYS; i++)
            lv_label_set_text(ui.label[i], ui.menu ? in_menu[i] : in_game[i]);
    }
    if (ui.drawn) {                     /* drawn since the last pass: the game may have it back */
        ui.drawn = 0;
        own.full = 0;
    } else if (own.full && state == G_PLAYS) {
        lv_obj_invalidate(ui.picture);
        lv_refr_now(0);
        ui.drawn = 1;
    }
}

static void main_dial(int steps)
{
    kit_lock();
    own.turn += steps;
    kit_unlock();
}

/* MULTI: a menu's lines, the weapons */
static void multi(int steps)
{
    uint8_t k = ui.menu ? (steps > 0 ? KEY_DOWNARROW : KEY_UPARROW) : (steps > 0 ? ']' : '[');

    press(k, 1);
    press(k, 0);
}

static void push(void)
{
    uint8_t k = ui.menu ? KEY_ENTER : KEY_USE;

    press(k, 1);
    press(k, 0);
}

static const struct kit_page page = {
    .build = build, .update = update, .main_dial = main_dial, .multi = multi, .push = push,
};

static int cmd_doom(int argc, char **argv)
{
    static unsigned last_n, last_ms;
    unsigned n = own.pictures, t = (unsigned)kit_ms();

    (void)argc;
    (void)argv;
    say("DOOM: %s, state %d, %u pictures, %u.%u a second since the last asking, %u bytes of its stack never used\n",
        own.wad[0] ? own.wad : "no WAD", own.state, n, (n - last_n) * 1000 / (t - last_ms + 1), (n - last_n) * 10000 / (t - last_ms + 1) % 10,
        (unsigned)kit_task_spare());
    say("  %u reads of the card, %u ms waited for them\n", own.reads, own.waited);
    if (own.state == G_ERROR)
        say("  %s\n", own.why);
    last_n = n;
    last_ms = t;
    return CMD_OK;
}

static const struct remote_command commands[] = {
    { "doom", "", 0, "the game: its WAD, pictures a second, stack", cmd_doom },
};

const struct app_def app_def = {
    .name = "DOOM",
    .commands = commands,
    .n_commands = 1,
    .card_poll = kit_file_poll,
    .card_busy = kit_file_busy,
    .shell = &kit_page_shell,
    .page = &page,
};
