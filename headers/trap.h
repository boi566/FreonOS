#include "doomgeneric.h"
#ifndef TRAP_H
#define TRAP_H
#ifndef FW_CFG_BASE
#define FW_CFG_BASE 0x10100000ULL
#endif
#define CLINT_MTIMECMP0 0x02004000ULL
#define CLINT_MTIME 0x0200bff8ULL
#define TIMER_INTERVAL 100000ULL
extern volatile uint64_t ticks;
void handle_trap(uint64_t *hi);
void kern_heapinit(void);
void * kern_alloc(uint64_t req_bytes);
int kern_free(void *inc);
extern char kern_print(unsigned char o);
int kern_strmtch(const char *z , const char *asdf);
int gfx_innit(void);
int gfx_run(const uint32_t *src, int w, int h);
void doom_freon_start(void);
extern void freonos_set_wad(const void *buf, size_t size);
extern unsigned int DG_GetTicksMs(void);
#endif
