#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
#include <reent.h>
#include "trap.h"

static void uart_hex64(uint64_t v) {
    const char *hex = "0123456789ABCDEF";
    for (int i = 60; i >= 0; i -= 4) {
        kern_print(hex[(v >> i) & 0xFU]);
    }
}


/* ---- 1. Memory & string primitives ---- */
void *memset(void *dst, int val, size_t n) {
    uint8_t *p = (uint8_t *)dst;
    for (size_t i = 0; i < n; i++) p[i] = (uint8_t)val;
    return dst;
}

void *memcpy(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    for (size_t i = 0; i < n; i++) d[i] = s[i];
    return dst;
}

void *memmove(void *dst, const void *src, size_t n) {
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    if (d == s || n == 0) return dst;
    if (d < s) {
        for (size_t i = 0; i < n; i++) d[i] = s[i];
    } else {
        for (size_t i = n; i > 0; i--) d[i - 1] = s[i - 1];
    }
    return dst;
}

int memcmp(const void *a, const void *b, size_t n) {
    const uint8_t *p = (const uint8_t *)a;
    const uint8_t *q = (const uint8_t *)b;
    for (size_t i = 0; i < n; i++) {
        if (p[i] != q[i]) return (int)p[i] - (int)q[i];
    }
    return 0;
}

size_t strlen(const char *s) {
    size_t n = 0;
    while (s && s[n]) n++;
    return n;
}

int strcmp(const char *a, const char *b) {
    while (*a && (*a == *b)) { a++; b++; }
    return (uint8_t)*a - (uint8_t)*b;
}

int strncmp(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        if (a[i] != b[i] || !a[i]) return (uint8_t)a[i] - (uint8_t)b[i];
    }
    return 0;
}

int strcasecmp(const char *a, const char *b) {
    while (*a && *b) {
        char ca = (*a >= 'A' && *a <= 'Z') ? (*a + 32) : *a;
        char cb = (*b >= 'A' && *b <= 'Z') ? (*b + 32) : *b;
        if (ca != cb) return (uint8_t)ca - (uint8_t)cb;
        a++; b++;
    }
    return (uint8_t)*a - (uint8_t)*b;
}

int strncasecmp(const char *a, const char *b, size_t n) {
    for (size_t i = 0; i < n; i++) {
        char ca = (a[i] >= 'A' && a[i] <= 'Z') ? (a[i] + 32) : a[i];
        char cb = (b[i] >= 'A' && b[i] <= 'Z') ? (b[i] + 32) : b[i];
        if (ca != cb || !ca) return (uint8_t)ca - (uint8_t)cb;
    }
    return 0;
}

char *strcpy(char *dst, const char *src) {
    char *r = dst;
    while ((*dst++ = *src++)) {}
    return r;
}

char *strncpy(char *dst, const char *src, size_t n) {
    size_t i = 0;
    for (; i < n && src[i]; i++) dst[i] = src[i];
    for (; i < n; i++) dst[i] = '\0';
    return dst;
}

char *strcat(char *dst, const char *src) {
    char *r = dst;
    while (*dst) dst++;
    while ((*dst++ = *src++)) {}
    return r;
}

char *strchr(const char *s, int c) {
    for (; *s; s++) if (*s == (char)c) return (char *)s;
    return (c == '\0') ? (char *)s : NULL;
}

char *strrchr(const char *s, int c) {
    const char *last = NULL;
    for (; *s; s++) if (*s == (char)c) last = s;
    if (c == '\0') return (char *)s;
    return (char *)last;
}

char *strstr(const char *hay, const char *needle) {
    if (!*needle) return (char *)hay;
    size_t nlen = strlen(needle);
    for (; *hay; hay++) {
        if (*hay == *needle && strncmp(hay, needle, nlen) == 0) return (char *)hay;
    }
    return NULL;
}

int atoi(const char *s) {
    int sign = 1, val = 0;
    while (*s == ' ' || *s == '\t') s++;
    if (*s == '-') { sign = -1; s++; }
    else if (*s == '+') s++;
    while (*s >= '0' && *s <= '9') { val = val * 10 + (*s - '0'); s++; }
    return sign * val;
}

/* ---- 2. Minimal bump heap fallback (replace with your allocator if linked) ---- */
__attribute__((weak)) void *malloc(size_t size) {
    static uint8_t heap[8 * 1024 * 1024] __attribute__((aligned(16)));
    static size_t off = 0;
    size = (size + 15u) & ~15u;
    if (off + size > sizeof(heap)) return NULL;
    void *ptr = &heap[off];
    off += size;
    return ptr;
}

__attribute__((weak)) void free(void *ptr) { (void)ptr; }

__attribute__((weak)) void *calloc(size_t nmemb, size_t size) {
    size_t total = nmemb * size;
    void *p = malloc(total);
    if (p) memset(p, 0, total);
    return p;
}

__attribute__((weak)) void *realloc(void *ptr, size_t size) {
    if (!ptr) return malloc(size);
    if (size == 0) { free(ptr); return NULL; }
    void *p = malloc(size);
    if (p) memcpy(p, ptr, size);
    return p;
}

/* ---- 3. Minimal stdio / formatting stubs ---- */
typedef struct FREON_FILE {
    const uint8_t *data;
    size_t size;
    size_t pos;
    int is_wad;
} FILE;

static FILE g_stdin  = { NULL, 0, 0, 0 };
static FILE g_stdout = { NULL, 0, 0, 0 };
static FILE g_stderr = { NULL, 0, 0, 0 };
FILE *stdin  = &g_stdin;
FILE *stdout = &g_stdout;
FILE *stderr = &g_stderr;

/* Point freonos_set_wad() at your loaded WAD buffer in RAM before doomgeneric_Create */
static const uint8_t *g_wad_buf = NULL;
static size_t g_wad_size = 0;
static void wad_print_u32(const char *tag, uint32_t v) {
    for (const char *p = tag; *p; ++p) kern_print(*p);
    uart_hex64((uint64_t)v);
    kern_print('\r');
    kern_print('\n');
}
extern void freonos_set_wad(const void *buf, size_t size) {
	static int log = 0;
    g_wad_buf = (const uint8_t *)buf;
    g_wad_size = size;
    if (!log && g_wad_buf && size >= 12) {
        uint32_t magic = 0, numlumps = 0, info_ofs = 0;
        memcpy(&magic, g_wad_buf + 0, sizeof(magic));
        memcpy(&numlumps, g_wad_buf + 4, sizeof(numlumps));
        memcpy(&info_ofs, g_wad_buf + 8, sizeof(info_ofs));
        uint64_t dir_end = (uint64_t)info_ofs + (uint64_t)numlumps * 16ULL;

        log = 1;
        wad_print_u32("W_SZ:", (uint32_t)size);
        wad_print_u32("W_MG:", magic);
        wad_print_u32("W_NL:", numlumps);
        wad_print_u32("W_IO:", info_ofs);
        wad_print_u32("W_DE:", (uint32_t)dir_end);
	}
}

#ifndef SEEK_SET
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif

FILE *fopen(const char *path, const char *mode) {
    (void)mode;
    if (!path || !g_wad_buf || g_wad_size == 0) return NULL;
    static int logged_other = 0;
    if (!logged_other && !strstr(path, ".wad") && !strstr(path, ".WAD")) {
        logged_other = 1;
        const char *tag = "FOPEN:";
        for (const char *p = tag; *p; ++p) kern_print(*p);
        for (const char *p = path; *p; ++p) kern_print(*p);
        kern_print('\r');
        kern_print('\n');
    }
    FILE *f = (FILE *)malloc(sizeof(FILE));
    if (!f) return NULL;
    f->data = g_wad_buf;
    f->size = g_wad_size;
    f->pos = 0;
    f->is_wad = 1;
    return f;
}

int fclose(FILE *f) {
    if (f && f->is_wad) free(f);
    return 0;
}

size_t fread(void *ptr, size_t size, size_t nmemb, FILE *f) {
    if (!f || !f->data || size == 0 || nmemb == 0) return 0;
    size_t avail = (f->pos < f->size) ? (f->size - f->pos) : 0;
    size_t want = size * nmemb;
    if (want > avail) want = avail;
    size_t count = want / size;
    memcpy(ptr, f->data + f->pos, count * size);
    f->pos += count * size;
    return count;
}

size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *f) {
    (void)ptr; (void)f;
    return nmemb;
}

int fseek(FILE *f, long offset, int whence) {
    if (!f) return -1;
    long base = 0;
    if (whence == SEEK_SET) base = 0;
    else if (whence == SEEK_CUR) base = (long)f->pos;
    else if (whence == SEEK_END) base = (long)f->size;
    else return -1;
    long next = base + offset;
    if (next < 0 || (size_t)next > f->size) return -1;
    f->pos = (size_t)next;
    return 0;
}

long ftell(FILE *f) { return f ? (long)f->pos : -1; }
int fflush(FILE *f) { (void)f; return 0; }
int feof(FILE *f) { return (!f || f->pos >= f->size) ? 1 : 0; }
int ferror(FILE *f) { (void)f; return 0; }
int remove(const char *p) { (void)p; return -1; }
int rename(const char *a, const char *b) { (void)a; (void)b; return -1; }
int mkdir(const char *p, unsigned int m) { (void)p; (void)m; return -1; }
int access(const char *p, int m) { (void)p; (void)m; return (g_wad_buf && g_wad_size) ? 0 : -1; }
char *getenv(const char *k) { (void)k; return NULL; }

static void out_str(char *dst, size_t cap, size_t *idx, const char *s) {
    while (*s) {
        if (dst && *idx + 1 < cap) dst[*idx] = *s;
        (*idx)++;
        s++;
    }
}

static void out_uint(char *dst, size_t cap, size_t *idx, unsigned long long v, int base, int upper) {
    char buf[32];
    const char *digits = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    int i = 0;
    if (v == 0) buf[i++] = '0';
    while (v > 0 && i < (int)sizeof(buf)) {
        buf[i++] = digits[v % (unsigned)base];
        v /= (unsigned)base;
    }
    while (i > 0) out_str(dst, cap, idx, (char[]){ buf[--i], '\0' });
}

int vsnprintf(char *dst, size_t cap, const char *fmt, va_list ap) {
    size_t idx = 0;
    for (; *fmt; fmt++) {
        if (*fmt != '%') {
            if (dst && idx + 1 < cap) dst[idx] = *fmt;
            idx++;
            continue;
        }
        fmt++;
        while (*fmt == '0' || *fmt == '-' || *fmt == '+' || (*fmt >= '1' && *fmt <= '9')) fmt++;
        if (*fmt == '.') { fmt++; while (*fmt >= '0' && *fmt <= '9') fmt++; }
        int is_long = 0;
        if (*fmt == 'l') { is_long = 1; fmt++; if (*fmt == 'l') { is_long = 2; fmt++; } }
        else if (*fmt == 'z') { is_long = 2; fmt++; }
        char spec = *fmt ? *fmt : '\0';
        if (spec == 's') {
            const char *s = va_arg(ap, const char *);
            out_str(dst, cap, &idx, s ? s : "(null)");
        } else if (spec == 'c') {
            char c = (char)va_arg(ap, int);
            char tmp[2] = { c, '\0' };
            out_str(dst, cap, &idx, tmp);
        } else if (spec == 'd' || spec == 'i') {
            long long v = (is_long == 2) ? va_arg(ap, long long) : (is_long == 1) ? va_arg(ap, long) : va_arg(ap, int);
            if (v < 0) { out_str(dst, cap, &idx, "-"); v = -v; }
            out_uint(dst, cap, &idx, (unsigned long long)v, 10, 0);
        } else if (spec == 'u') {
            unsigned long long v = (is_long == 2) ? va_arg(ap, unsigned long long) : (is_long == 1) ? va_arg(ap, unsigned long) : va_arg(ap, unsigned int);
            out_uint(dst, cap, &idx, v, 10, 0);
        } else if (spec == 'x' || spec == 'X' || spec == 'p') {
            unsigned long long v = (spec == 'p') ? (uintptr_t)va_arg(ap, void *) : (is_long == 2) ? va_arg(ap, unsigned long long) : (is_long == 1) ? va_arg(ap, unsigned long) : va_arg(ap, unsigned int);
            if (spec == 'p') out_str(dst, cap, &idx, "0x");
            out_uint(dst, cap, &idx, v, 16, spec == 'X');
        } else if (spec == '%') {
            out_str(dst, cap, &idx, "%");
        }
    }
    if (dst && cap > 0) dst[(idx < cap) ? idx : (cap - 1)] = '\0';
    return (int)idx;
}

int snprintf(char *dst, size_t cap, const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); int r = vsnprintf(dst, cap, fmt, ap); va_end(ap); return r;
}
int sprintf(char *dst, const char *fmt, ...) {
    va_list ap; va_start(ap, fmt); int r = vsnprintf(dst, 4096, fmt, ap); va_end(ap); return r;
}
int vprintf(const char *fmt, va_list ap) { (void)fmt; (void)ap; return 0; }
int printf(const char *fmt, ...) { va_list ap; va_start(ap, fmt); int r = vprintf(fmt, ap); va_end(ap); return r; }
int fprintf(FILE *f, const char *fmt, ...) { (void)f; va_list ap; va_start(ap, fmt); int r = vprintf(fmt, ap); va_end(ap); return r; }
int puts(const char *s) { (void)s; return 0; }
int putchar(int c) { return c; }
int sscanf(const char *s, const char *fmt, ...) { (void)s; (void)fmt; return 0; }

/* ---- 4. Weak doomgeneric hooks so you can link first, then wire ramfb ---- */
__attribute__((weak)) void DG_Init(void) {}
__attribute__((weak)) void DG_DrawFrame(void) {}
__attribute__((weak)) void DG_SleepMs(uint32_t ms) { (void)ms; }
__attribute__((weak)) uint32_t DG_GetTicksMs(void) {
    static uint32_t t = 0;
    return ++t;
}
__attribute__((weak)) int DG_GetKey(int *pressed, unsigned char *key) {
    (void)pressed; (void)key;
    return 0;
}
__attribute__((weak)) void DG_SetWindowTitle(const char *title) { (void)title; }
/* ---- 5. Exit / abort trap ---- */
__attribute__((weak , noreturn)) void _exit(int code) {
	uintptr_t ra = (uintptr_t)__builtin_return_address(0);
    kern_print('R');
    kern_print(':');
    uart_hex64((uint64_t)ra);
    kern_print('\r');
    kern_print('\n');
    
	kern_print('X');
    kern_print(':');
    uart_hex64((uint64_t)(uint32_t)code);
    kern_print('\r');
    kern_print('\n');
	 (void)code; for (;;) {} 
	 }
__attribute__((weak , noreturn)) void exit(int code) {
	kern_print('E');
	_exit(code); 
	}
__attribute__((weak , noreturn)) void abort(void) {
	kern_print('A');
	_exit(1); 
	}
/* ---- Remaining Newlib / libc shims for freonos_stubs.c ---- */
static struct _reent g_freon_reent;
struct _reent *_impure_ptr = &g_freon_reent;
static int g_freon_errno = 0;
int *__errno(void) { return &g_freon_errno; }

/* Newlib ctype lookup table (covers ASCII + upper/lower/space/digit flags) */
const unsigned char _ctype_[257] = {
    0,
    0x20,0x20,0x20,0x20,0x20,0x20,0x20,0x20, 0x20,0x28,0x28,0x28,0x28,0x28,0x20,0x20,
    0x20,0x20,0x20,0x20,0x20,0x20,0x20,0x20, 0x20,0x20,0x20,0x20,0x20,0x20,0x20,0x20,
    0x18,0x10,0x10,0x10,0x10,0x10,0x10,0x10, 0x10,0x10,0x10,0x10,0x10,0x10,0x10,0x10,
    0x04,0x04,0x04,0x04,0x04,0x04,0x04,0x04, 0x04,0x04,0x10,0x10,0x10,0x10,0x10,0x10,
    0x10,0x01,0x01,0x01,0x01,0x01,0x01,0x01, 0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01,
    0x01,0x01,0x01,0x01,0x01,0x01,0x01,0x01, 0x01,0x01,0x01,0x10,0x10,0x10,0x10,0x10,
    0x10,0x02,0x02,0x02,0x02,0x02,0x02,0x02, 0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02,
    0x02,0x02,0x02,0x02,0x02,0x02,0x02,0x02, 0x02,0x02,0x02,0x10,0x10,0x10,0x10,0x20
};

int abs(int x) { return x < 0 ? -x : x; }
double fabs(double x) { return x < 0.0 ? -x : x; }

char *strdup(const char *s) {
    if (!s) return NULL;
    size_t n = strlen(s) + 1;
    char *p = (char *)malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}

double atof(const char *s) {
    double sign = 1.0, val = 0.0, frac = 0.1;
    int seen_dot = 0;
    if (!s) return 0.0;
    while (*s == ' ' || *s == '\t') s++;
    if (*s == '-') { sign = -1.0; s++; }
    else if (*s == '+') s++;
    for (; *s; s++) {
        if (*s >= '0' && *s <= '9') {
            if (!seen_dot) val = val * 10.0 + (*s - '0');
            else { val += (*s - '0') * frac; frac *= 0.1; }
        } else if (*s == '.' && !seen_dot) {
            seen_dot = 1;
        } else {
            break;
        }
    }
    return sign * val;
}

int vfprintf(void *stream, const char *fmt, va_list ap) {
    (void)stream; (void)fmt; (void)ap;
    return 0;
}

int system(const char *cmd) {
    (void)cmd;
    return -1;
}
