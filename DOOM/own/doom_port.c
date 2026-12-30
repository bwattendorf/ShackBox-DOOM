/* SPDX-License-Identifier: GPL-2.0-only
 * Doom on an IC-705 with ShackBox: what the game asks of a computer, given
 * by the app kit. In place of doomgeneric's i_system.c, i_video.c,
 * w_file_stdc.c and doomgeneric.c. All of it on the game's own task. */
#include "doom_sys.h"
#include "d_event.h"
#include "doomgeneric.h"
#include "doomkeys.h"
#include "doomstat.h"
#include "doomtype.h"
#include "i_system.h"
#include "i_video.h"
#include "kit_file.h"
#include "kit_listen.h"
#include "kit_task.h"
#include "m_argv.h"
#include "own.h"
#include "w_file.h"
#include "z_zone.h"

#define ZONE_KB 3500                    /* the game's memory; the largest maps want 2600 */
#define HEAP    (176 * 1024)            /* malloc's: the WAD's list of lumps above all */

struct own own;

void D_DoomMain(void);
extern int key_nextweapon, key_prevweapon, messageToPrint;

/* ------------------------------------------------------------ the end */

static atexit_func_t at_exit[8];
static boolean at_error[8];
static int n_exit;

void I_AtExit(atexit_func_t f, boolean run_if_error)
{
    if (n_exit < 8) {
        at_exit[n_exit] = f;
        at_error[n_exit++] = run_if_error;
    }
}

void d_exit(int r)
{
    (void)r;
    kit_lock();
    if (own.state != G_ERROR && own.state != G_NO_WAD && own.state != G_NO_CARD)
        own.state = G_QUIT;
    kit_unlock();
    kit_task_end();
}

void I_Quit(void)
{
    while (n_exit)
        at_exit[--n_exit]();
    d_exit(0);
}

void I_Error(char *error, ...)
{
    char t[sizeof own.why];
    va_list a;

    va_start(a, error);
    d_vsnprintf(t, sizeof t, error, a);
    va_end(a);
    kit_lock();
    if (own.state != G_ERROR)
        memcpy(own.why, t, sizeof t);
    own.state = G_ERROR;
    kit_unlock();
    kit_task_end();
}

/* ------------------------------------------------- memory, the machine */

static uint32_t zone[ZONE_KB * 1024 / 4];

byte *I_ZoneBase(int *size)
{
    *size = sizeof zone;
    return (byte *)zone;
}

ticcmd_t *I_BaseTiccmd(void)
{
    static ticcmd_t none;

    return &none;
}

/* what a DOS PC had at its lowest addresses, for the game's slips that read there */
boolean I_GetMemoryValue(unsigned int offset, void *value, int size)
{
    (void)offset;
    memset(value, 0, size);
    return true;
}

void I_Init(void) { }
boolean I_ConsoleStdout(void) { return false; }
void I_Tactile(int on, int off, int total) { (void)on, (void)off, (void)total; }
void I_BindVariables(void) { }
void I_PrintStartupBanner(char *t) { (void)t; }
void I_PrintBanner(char *t) { (void)t; }
void I_PrintDivider(void) { }

/* malloc: a list of blocks, first fit */
struct block { uint32_t n, used; };     /* n: with this head, bytes, 8s */
static uint64_t heap[HEAP / 8];

static struct block *next(struct block *b)
{
    b = (struct block *)((uint8_t *)b + b->n);
    return (uint8_t *)b < (uint8_t *)heap + sizeof heap ? b : 0;
}

void *d_malloc(size_t n)
{
    struct block *b = (struct block *)heap, *c;
    uint32_t want = (uint32_t)(n + 15) & ~7u;

    if (!b->n)
        b->n = sizeof heap;
    for (; b; b = next(b)) {
        if (b->used)
            continue;
        while ((c = next(b)) && !c->used)
            b->n += c->n;
        if (b->n < want)
            continue;
        if (b->n >= want + 16) {
            c = (struct block *)((uint8_t *)b + want);
            c->n = b->n - want;
            c->used = 0;
            b->n = want;
        }
        b->used = 1;
        return b + 1;
    }
    I_Error("no memory for %u bytes", (unsigned)n);
    return 0;
}

void d_free(void *p)
{
    if (p)
        ((struct block *)p - 1)->used = 0;
}

void *d_calloc(size_t n, size_t size)
{
    void *p = d_malloc(n * size);

    memset(p, 0, n * size);
    return p;
}

void *d_realloc(void *p, size_t n)
{
    void *q = d_malloc(n);

    if (p) {
        size_t had = ((struct block *)p - 1)->n - sizeof(struct block);

        memcpy(q, p, had < n ? had : n);
        d_free(p);
    }
    return q;
}

/* --------------------------------------------------------------- text */

int d_errno;

int d_toupper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
int d_tolower(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
int d_isspace(int c) { return c == ' ' || (c >= 9 && c <= 13); }
int d_isprint(int c) { return c >= ' ' && c < 127; }

int d_strncmp(const char *a, const char *b, size_t n)
{
    for (; n && *a && *a == *b; a++, b++, n--)
        ;
    return n ? (unsigned char)*a - (unsigned char)*b : 0;
}

int d_strcmp(const char *a, const char *b)
{
    return d_strncmp(a, b, (size_t)-1);
}

int d_strncasecmp(const char *a, const char *b, size_t n)
{
    for (; n && *a && d_tolower(*a) == d_tolower(*b); a++, b++, n--)
        ;
    return n ? d_tolower((unsigned char)*a) - d_tolower((unsigned char)*b) : 0;
}

int d_strcasecmp(const char *a, const char *b)
{
    return d_strncasecmp(a, b, (size_t)-1);
}

char *d_strncpy(char *to, const char *from, size_t n)
{
    size_t i = 0;

    for (; i < n && from[i]; i++)
        to[i] = from[i];
    for (; i < n; i++)
        to[i] = 0;
    return to;
}

char *d_strchr(const char *t, int c)
{
    for (; *t != (char)c; t++)
        if (!*t)
            return 0;
    return (char *)t;
}

char *d_strrchr(const char *t, int c)
{
    const char *at = 0;

    for (;; t++) {
        if (*t == (char)c)
            at = t;
        if (!*t)
            return (char *)at;
    }
}

char *d_strstr(const char *t, const char *what)
{
    size_t n = strlen(what);

    for (;; t++) {
        if (!d_strncmp(t, what, n))
            return (char *)t;
        if (!*t)
            return 0;
    }
}

char *d_strdup(const char *t)
{
    size_t n = strlen(t) + 1;

    return memcpy(d_malloc(n), t, n);
}

int d_atoi(const char *t)
{
    int v = 0, neg;

    while (d_isspace(*t))
        t++;
    neg = *t == '-';
    t += *t == '-' || *t == '+';
    for (; *t >= '0' && *t <= '9'; t++)
        v = v * 10 + *t - '0';
    return neg ? -v : v;
}

double d_atof(const char *t) { return d_atoi(t); }      /* the settings file's only: there is none */
int d_sscanf(const char *from, const char *t, ...) { (void)from, (void)t; return 0; }

/* %[0][width][.precision] d i u x X p c s %, and l: what the game uses */
int d_vsnprintf(char *to, size_t room, const char *t, va_list a)
{
    size_t n = 0;
#define PUT(c) do { char c_ = (c); if (n + 1 < room) to[n] = c_; n++; } while (0)

    for (; *t; t++) {
        char num[24];
        const char *s = num;
        int zero = 0, left = 0, width = 0, prec = -1, len = 0, neg = 0;
        unsigned long v;

        if (*t != '%') {
            PUT(*t);
            continue;
        }
        for (t++; *t == '0' || *t == '-'; t++)
            zero |= *t == '0', left |= *t == '-';
        for (; *t >= '0' && *t <= '9'; t++)
            width = width * 10 + *t - '0';
        if (*t == '.')
            for (t++, prec = 0; *t >= '0' && *t <= '9'; t++)
                prec = prec * 10 + *t - '0';
        int l = 0;
        for (; *t == 'l'; t++)
            l = 1;
        switch (*t) {
        case 0:
            t--;
            continue;
        case 'c':
            num[0] = (char)va_arg(a, int);
            len = 1;
            break;
        case 's':
            s = va_arg(a, const char *);
            s = s ? s : "(null)";
            while (s[len] && (prec < 0 || len < prec))
                len++;
            zero = 0;
            break;
        case 'd': case 'i': case 'u': case 'x': case 'X': case 'p': {
            unsigned base = *t == 'd' || *t == 'i' || *t == 'u' ? 10 : 16;
            char *e = num + sizeof num;

            if (*t == 'p')
                v = (unsigned long)(uintptr_t)va_arg(a, void *);
            else if (*t == 'd' || *t == 'i') {
                long d = l ? va_arg(a, long) : va_arg(a, int);

                neg = d < 0;
                v = neg ? 0ul - (unsigned long)d : (unsigned long)d;
            } else
                v = l ? va_arg(a, unsigned long) : va_arg(a, unsigned);
            do {
                *--e = "0123456789abcdef"[v % base];
                v /= base;
                len++;
            } while (v);
            while (prec > len && len < 20)
                *--e = '0', len++;
            s = e;
            break;
        }
        default:
            num[0] = *t;
            len = 1;
        }
        width -= len + neg;
        if (neg && zero)
            PUT('-');
        for (; !left && width > 0; width--)
            PUT(zero && prec < 0 ? '0' : ' ');
        if (neg && !zero)
            PUT('-');
        for (int i = 0; i < len; i++)
            PUT(s[i]);
        for (; left && width > 0; width--)
            PUT(' ');
    }
    if (room)
        to[n < room ? n : room - 1] = 0;
    return (int)n;
}

int d_snprintf(char *to, size_t room, const char *t, ...)
{
    va_list a;
    int n;

    va_start(a, t);
    n = d_vsnprintf(to, room, t, a);
    va_end(a);
    return n;
}

int d_printf(const char *t, ...) { (void)t; return 0; }         /* the start's chatter */
int d_fprintf(DFILE *f, const char *t, ...) { (void)f, (void)t; return 0; }
int d_vfprintf(DFILE *f, const char *t, va_list a) { (void)f, (void)t, (void)a; return 0; }
int d_puts(const char *t) { (void)t; return 0; }
int d_putchar(int c) { return c; }
int d_mkdir(const char *name, int mode) { (void)name, (void)mode; return 0; }
int d_system(const char *t) { (void)t; return -1; }
int d_remove(const char *name) { (void)name; return 0; }        /* only before a rename onto it */

/* --------------------------------------------------- the card, waited for */

/* 0 and *@n bytes, or KIT_FILE_* */
static int card(int asked, uint32_t *n)
{
    uint32_t t = kit_ms();
    int s;

    if (asked)
        return KIT_FILE_FAILED;
    while ((s = kit_file_state()) == KIT_FILE_BUSY)
        kit_task_sleep(1);
    own.reads++;
    own.waited += kit_ms() - t;
    if (n)
        *n = kit_file_len();
    return s == KIT_FILE_DONE ? 0 : s;
}

/* The WAD: read in blocks, the last one kept, as the game asks for one small
 * lump after the other when it starts: long ones then, shorter in play. */
#define BLOCK 65536u

static wad_file_t wad;
static uint8_t block[BLOCK];
static uint32_t block_at, block_n;      /* the bytes kept; 0: none */
static uint32_t step = BLOCK;

static size_t wad_read(wad_file_t *w, unsigned int at, void *to, size_t n)
{
    uint8_t *p = to;
    size_t done = 0;

    while (done < n && at < w->length) {
        uint32_t from = at / step * step, got, part;
        int r;

        if (from == at && n - done >= step) {   /* a whole one: straight there */
            r = card(kit_file_read_at(own.wad, at, p, step), &got);
            part = got;
        } else {
            r = 0;
            if (at < block_at || at - block_at >= block_n) {
                block_n = 0;
                r = card(kit_file_read_at(own.wad, from, block, step), &got);
                if (!r)
                    block_at = from, block_n = got;
            }
            part = r || block_n <= at - block_at ? 0 : block_n - (at - block_at);
            part = part < n - done ? part : (uint32_t)(n - done);
            if (part)
                memcpy(p, block + (at - block_at), part);
        }
        if (r)
            I_Error(r == KIT_FILE_NO_CARD ? "The card is gone" : "%s: the card gave an error", own.wad);
        if (!part)
            break;
        p += part;
        at += part;
        done += part;
    }
    return done;
}

static wad_file_t *wad_open(char *path)
{
    (void)path;                         /* the one own_main found */
    return &wad;
}

static void wad_close(wad_file_t *w) { (void)w; }

wad_file_class_t stdc_wad_file = { wad_open, wad_close, wad_read };

/* which it is, in own.wad; -1 none, -2 no card */
static int find_wad(void)
{
    static const char *const names[] = { "DOOM.WAD", "DOOM2.WAD", "DOOM1.WAD", "FREEDM1.WAD", "FREEDM2.WAD" };
    uint32_t n;

    for (int i = 0; i < 5; i++) {
        int r;

        memcpy(own.wad, names[i], strlen(names[i]) + 1);
        r = card(kit_file_read_at(own.wad, 0, block, 12), &n);
        if (r == KIT_FILE_NO_CARD)
            return -2;
        if (!r && n == 12 && !memcmp(block, "IWAD", 4)) {
            wad.file_class = &stdc_wad_file;
            wad.length = kit_file_size();
            return i;
        }
    }
    own.wad[0] = 0;
    return -1;
}

/* The files the game opens: its saved games, and nothing else is there. One
 * at a time, whole in memory from the zone; on the card in parts of PART
 * bytes, SAVEgn.000 and up (g: which WAD, n: the place), the first with
 * the length in front. */
#define SAVE_MAX 0x2c000                /* the game's own limit */
#define PART     16384u

struct dfile { uint8_t *p; uint32_t n, at; int writes; };
static struct dfile the;
static uint32_t part_len;
static char game;                       /* 'A' and up: the WAD */

static void part_name(char *to, char place, int part)
{
    d_snprintf(to, 13, "SAVE%c%c.%03d", game, place, part);
}

static char place_of(const char *name)
{
    const char *s = d_strstr(name, "doomsav");

    return s && s[7] >= '0' && s[7] <= '9' && !d_strcmp(s + 8, ".dsg") ? s[7] : 0;
}

DFILE *d_fopen(const char *name, const char *how)
{
    char place = place_of(name), file[13];
    uint32_t n;

    if (the.p)
        return 0;
    if (how[0] == 'w') {
        if (!d_strstr(name, ".dsg"))
            return 0;
        the = (struct dfile){ Z_Malloc(SAVE_MAX + 4, PU_STATIC, 0), 0, 0, 1 };
        return &the;
    }
    if (own.wad[0] && !d_strcasecmp(name, own.wad)) {   /* only whether it is there */
        the = (struct dfile){ block, 0, 0, 0 };
        block_n = 0;
        return &the;
    }
    if (!place)
        return 0;
    part_name(file, place, 0);
    if (card(kit_file_read(file, block, BLOCK), &n) || n < 4)
        n = 0;
    block_n = 0;
    if (!n)
        return 0;
    memcpy(&part_len, block, 4);
    if (part_len > SAVE_MAX)
        return 0;
    the = (struct dfile){ Z_Malloc(SAVE_MAX + 4, PU_STATIC, 0), 0, 0, 0 };
    memcpy(the.p, block, n);
    for (int i = 1; n == i * PART && n < part_len + 4; i++) {
        uint32_t m;

        part_name(file, place, i);
        if (card(kit_file_read(file, the.p + n, PART), &m))
            break;
        n += m;
    }
    if (n != part_len + 4) {            /* a part is missing or another save's */
        Z_Free(the.p);
        the.p = 0;
        return 0;
    }
    the.n = part_len;
    return &the;
}

int d_fclose(DFILE *f)
{
    if (f->writes)
        return 0;                       /* kept: d_rename saves it */
    if (f->p != block)
        Z_Free(f->p);
    f->p = 0;
    return 0;
}

int d_rename(const char *from, const char *to)
{
    char place = place_of(to), file[13];
    int r = -1;

    (void)from;
    if (!the.p || !the.writes)
        return -1;
    if (place && the.n <= SAVE_MAX) {
        memcpy(the.p, &the.n, 4);
        r = 0;
        for (uint32_t at = 0; !r && at < the.n + 4; at += PART) {
            uint32_t left = the.n + 4 - at;

            part_name(file, place, (int)(at / PART));
            r = card(kit_file_write(file, the.p + at, left < PART ? left : PART), 0);
        }
    }
    Z_Free(the.p);
    the.p = 0;
    if (r)
        players[consoleplayer].message = "NOT SAVED: THE CARD";
    return r;
}

size_t d_fread(void *p, size_t size, size_t n, DFILE *f)
{
    size_t want = size * n, have = f->n - f->at;

    want = want < have ? want : have;
    memcpy(p, f->p + 4 + f->at, want);
    f->at += want;
    return size ? want / size : 0;
}

size_t d_fwrite(const void *p, size_t size, size_t n, DFILE *f)
{
    size_t want = size * n;

    if (!f || !f->writes || f->at + want > SAVE_MAX)
        return 0;
    memcpy(f->p + 4 + f->at, p, want);
    f->at += want;
    f->n = f->at > f->n ? f->at : f->n;
    return n;
}

int d_fseek(DFILE *f, long at, int from)
{
    long to = (from == SEEK_END ? (long)f->n : from == SEEK_SET ? 0 : (long)f->at) + at;

    if (to < 0 || to > (long)f->n)
        return -1;
    f->at = (uint32_t)to;
    return 0;
}

long d_ftell(DFILE *f) { return (long)f->at; }
int d_fputc(int c, DFILE *f)
{
    uint8_t b = (uint8_t)c;

    return d_fwrite(&b, 1, 1, f) ? c : -1;
}

/* -------------------------------------------------------- the picture */

static byte screen[GAME_W * GAME_H];
static uint16_t colour[256];
static byte gamma_of[256];
static byte palette_now[768];

byte *I_VideoBuffer = screen;
char *video_driver = "";
boolean screenvisible = true, screensaver_mode, palette_changed;
float mouse_acceleration = 1;
int mouse_threshold, vanilla_keyboard_mapping = 1, usegamma, usemouse = 1;
int screen_width = GAME_W, screen_height = GAME_H, screen_bpp = 8, fullscreen, aspect_ratio_correct, show_diskicon, diskicon_readbytes;
struct color colors[256];

void I_SetPalette(byte *p)
{
    memcpy(palette_now, p, sizeof palette_now);
    memcpy(gamma_of, gammatable[usegamma], sizeof gamma_of);
    for (int i = 0; i < 256; i++) {
        int r = gamma_of[p[i * 3]], g = gamma_of[p[i * 3 + 1]], b = gamma_of[p[i * 3 + 2]];

        colour[i] = (uint16_t)((r >> 3) << 11 | (g >> 2) << 5 | b >> 3);
    }
}

int I_GetPaletteIndex(int r, int g, int b)
{
    int best = 0, least = 1 << 30;

    for (int i = 0; i < 256; i++) {
        int dr = r - palette_now[i * 3], dg = g - palette_now[i * 3 + 1], db = b - palette_now[i * 3 + 2];
        int d = dr * dr + dg * dg + db * db;

        if (d < least)
            least = d, best = i;
    }
    return best;
}

void I_FinishUpdate(void)
{
    if (!own.full) {                    /* the page has drawn the last one; if not, this one is left out */
        for (int i = 0; i < GAME_W * GAME_H; i++)
            own.frame[i] = colour[screen[i]];
        kit_lock();
        own.state = G_PLAYS;
        step = 16384;
        own.menu = menuactive || messageToPrint || gamestate != GS_LEVEL || demoplayback;
        own.pictures++;
        own.full = 1;
        kit_unlock();
    }
    kit_task_sleep(1);                  /* the card and the console have their turn, however slow this is */
}

void I_ReadScreen(byte *to) { memcpy(to, screen, sizeof screen); }
void I_InitGraphics(void) { }
void I_ShutdownGraphics(void) { }
void I_GraphicsCheckCommandLine(void) { }
void I_UpdateNoBlit(void) { }
void I_BeginRead(void) { }
void I_EndRead(void) { }
void I_SetWindowTitle(char *t) { (void)t; }
void I_CheckIsScreensaver(void) { }
void I_SetGrabMouseCallback(grabmouse_callback_t f) { (void)f; }
void I_DisplayFPSDots(boolean on) { (void)on; }
void I_BindVideoVariables(void) { }
void I_InitWindowTitle(void) { }
void I_InitWindowIcon(void) { }
void I_StartFrame(void) { }
void I_EnableLoadingDisk(void) { }

/* ----------------------------------------------- the clock and the keys */

void DG_SleepMs(uint32_t ms) { kit_task_sleep(ms); }
uint32_t DG_GetTicksMs(void) { return kit_ms(); }
void I_Endoom(byte *text) { (void)text; }

void I_StartTic(void)
{
    event_t e;
    int turn;

    kit_lock();
    turn = own.turn;
    own.turn = 0;
    kit_unlock();
    if (turn) {                         /* a step 2.8 degrees */
        memset(&e, 0, sizeof e);
        e.type = ev_mouse;
        e.data2 = turn * 64;
        D_PostEvent(&e);
    }
    for (;;) {
        int k = -1, down = 0;

        kit_lock();
        if (own.got != own.put) {
            k = own.key[own.got % 32];
            down = own.down[own.got % 32];
            own.got++;
        }
        kit_unlock();
        if (k < 0)
            return;
        memset(&e, 0, sizeof e);
        e.type = down ? ev_keydown : ev_keyup;
        e.data1 = k;
        e.data2 = down && k < 127 ? k : 0;
        D_PostEvent(&e);
    }
}

/* -------------------------------------------------------------- the task */

void own_main(void)
{
    static char *argv[] = { "doom", "-iwad", own.wad, 0 };
    int w = find_wad();

    if (w < 0 || !own.wad[0] || !wad.length) {
        own.state = w == -2 ? G_NO_CARD : G_NO_WAD;
        return;
    }
    game = (char)('A' + w);
    key_nextweapon = ']';
    key_prevweapon = '[';
    myargc = 3;
    myargv = argv;
    D_DoomMain();
    for (;;)
        doomgeneric_Tick();
}
