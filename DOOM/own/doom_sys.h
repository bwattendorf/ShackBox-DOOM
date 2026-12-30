/* SPDX-License-Identifier: GPL-2.0-only
 * In front of every file of the game's: the C library it is written for is
 * not in the radio, so what it uses of it is doom_port.c's, under names of
 * its own (on the PC the real ones are there too). */
#ifndef DOOM_SYS_H
#define DOOM_SYS_H

#pragma GCC diagnostic ignored "-Wsign-compare"
#pragma GCC diagnostic ignored "-Wunused-variable"
#pragma GCC diagnostic ignored "-Wunused-but-set-variable"
#pragma GCC diagnostic ignored "-Wunused-const-variable"
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wunused-value"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#pragma GCC diagnostic ignored "-Wmissing-braces"
#pragma GCC diagnostic ignored "-Wparentheses"
#pragma GCC diagnostic ignored "-Wempty-body"
#pragma GCC diagnostic ignored "-Wtype-limits"
#pragma GCC diagnostic ignored "-Wformat"
#pragma GCC diagnostic ignored "-Wold-style-declaration"
#pragma GCC diagnostic ignored "-Wold-style-definition"
#pragma GCC diagnostic ignored "-Wpointer-sign"
#pragma GCC diagnostic ignored "-Wunknown-pragmas"
#pragma GCC diagnostic ignored "-Wpointer-to-int-cast"
#pragma GCC diagnostic ignored "-Wint-to-pointer-cast"
#pragma GCC diagnostic ignored "-Wenum-compare"
#pragma GCC diagnostic ignored "-Wcast-function-type"
#pragma GCC diagnostic ignored "-Wmisleading-indentation"
#pragma GCC diagnostic ignored "-Wabsolute-value"
#pragma GCC diagnostic ignored "-Wunused-label"
#pragma GCC diagnostic ignored "-Wimplicit-fallthrough"
#pragma GCC diagnostic ignored "-Wunused-but-set-parameter"
#pragma GCC diagnostic ignored "-Wmaybe-uninitialized"

#include <ctype.h>
#include <errno.h>
#include <math.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <sys/types.h>

typedef struct dfile DFILE;
#undef FILE
#undef stdin
#undef stdout
#undef stderr
#undef errno
#undef SEEK_SET
#undef SEEK_END
#undef abs
#undef toupper
#undef tolower
#undef isspace
#undef isprint
#undef putchar
#define FILE      DFILE
#define stdin     ((DFILE *)0)
#define stdout    ((DFILE *)0)
#define stderr    ((DFILE *)0)
#define errno     d_errno
#define SEEK_SET  0
#define SEEK_END  2

#define fopen     d_fopen
#define fclose    d_fclose
#define fread     d_fread
#define fwrite    d_fwrite
#define fseek     d_fseek
#define ftell     d_ftell
#define fflush(f) ((void)0)
#define fputc     d_fputc
#define fprintf   d_fprintf
#define vfprintf  d_vfprintf
#define printf    d_printf
#define puts      d_puts
#define putchar   d_putchar
#define snprintf  d_snprintf
#define vsnprintf d_vsnprintf
#define sscanf    d_sscanf
#define remove    d_remove
#define rename    d_rename
#define mkdir     d_mkdir
#define system    d_system
#define exit      d_exit
#define malloc    d_malloc
#define calloc    d_calloc
#define realloc   d_realloc
#define free      d_free
#define abs       d_abs
#define atoi      d_atoi
#define atof      d_atof
#define toupper   d_toupper
#define tolower   d_tolower
#define isspace   d_isspace
#define isprint   d_isprint
#define strcmp    d_strcmp
#define strncmp   d_strncmp
#define strcasecmp  d_strcasecmp
#define strncasecmp d_strncasecmp
#define strncpy   d_strncpy
#define strchr    d_strchr
#define strrchr   d_strrchr
#define strstr    d_strstr
#define strdup    d_strdup

extern int d_errno;
DFILE *d_fopen(const char *name, const char *how);
int d_fclose(DFILE *f);
size_t d_fread(void *p, size_t size, size_t n, DFILE *f);
size_t d_fwrite(const void *p, size_t size, size_t n, DFILE *f);
int d_fseek(DFILE *f, long at, int from);
long d_ftell(DFILE *f);
int d_fputc(int c, DFILE *f);
int d_fprintf(DFILE *f, const char *t, ...);
int d_vfprintf(DFILE *f, const char *t, va_list a);
int d_printf(const char *t, ...);
int d_puts(const char *t);
int d_putchar(int c);
int d_snprintf(char *to, size_t room, const char *t, ...);
int d_vsnprintf(char *to, size_t room, const char *t, va_list a);
int d_sscanf(const char *from, const char *t, ...);
int d_remove(const char *name);
int d_rename(const char *from, const char *to);
int d_mkdir(const char *name, int mode);
int d_system(const char *t);
void d_exit(int r) __attribute__((noreturn));
void *d_malloc(size_t n);
void *d_calloc(size_t n, size_t size);
void *d_realloc(void *p, size_t n);
void d_free(void *p);
static inline int d_abs(int v) { return v < 0 ? -v : v; }
int d_atoi(const char *t);
double d_atof(const char *t);
int d_toupper(int c);
int d_tolower(int c);
int d_isspace(int c);
int d_isprint(int c);
int d_strcmp(const char *a, const char *b);
int d_strncmp(const char *a, const char *b, size_t n);
int d_strcasecmp(const char *a, const char *b);
int d_strncasecmp(const char *a, const char *b, size_t n);
char *d_strncpy(char *to, const char *from, size_t n);
char *d_strchr(const char *t, int c);
char *d_strrchr(const char *t, int c);
char *d_strstr(const char *t, const char *what);
char *d_strdup(const char *t);

#endif
