#include "trap.h"
volatile uint64_t ticks = 0;
void handle_trap(uint64_t *hi) {
	uint64_t hold = hi[16];
	if((hold & (1ULL << 63)) == 0) {
		uint64_t cse = hold & ~(1ULL << 63);
		if(cse == 11) {
			hi[8] = 11;
			hi[17] += 4;
		}
		else {
			while(1) {
				__asm__ volatile ("wfi" ::: "memory");
			}
		}
	}
	else {
		uint64_t im_gay = hold & ~(1ULL << 63);
		if(im_gay == 7) {
			ticks++;
			volatile uint64_t *mtime = (volatile uint64_t *)CLINT_MTIME;
			volatile uint64_t *homosexuality = (volatile uint64_t *)CLINT_MTIMECMP0;
			*homosexuality = *mtime + TIMER_INTERVAL;
		}
		else {
		while(1) {
		__asm__ volatile ("wfi" ::: "memory");
		}
	}
	}
}
