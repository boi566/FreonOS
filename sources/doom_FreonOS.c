#include "trap.h"
#include <stdint.h>

#define KEY_RIGHTARROW  0xae
#define KEY_LEFTARROW   0xac
#define KEY_UPARROW     0xad
#define KEY_DOWNARROW   0xaf
#define KEY_FIRE        0xa3
#define KEY_USE         0xa2
#define KEY_ENTER       13
#define KEY_ESCAPE      27
#define HELD_SLOTS 8
typedef struct {
    unsigned char key;
    unsigned int release_at_ms;
    int active;
    int pending_press;
} held_key_t;
static held_key_t held_keys[HELD_SLOTS];
static unsigned int esc_started_at = 0;
static int esc_state = 0;

static unsigned int hold_duration_ms(unsigned char k) {
    if (k == KEY_LEFTARROW || k == KEY_RIGHTARROW) return 100U;
    if (k == KEY_UPARROW || k == KEY_DOWNARROW)     return 500U;
    if (k == KEY_FIRE || k == KEY_USE)              return 80U;
    return 70U;
}
static int freon_uart_try_getc(void) {
	volatile uint8_t *uart = (volatile uint8_t *)0x10000000UL;
    if ((uart[5] & 0x01U) == 0)
        return -1;
    return (int)uart[0];
}
static unsigned char map_ascii(unsigned char c) {
    switch (c) {
        case 'w': case 'W': return KEY_UPARROW;
        case 's': case 'S': return KEY_DOWNARROW;
        case 'a': case 'A': return KEY_LEFTARROW;
        case 'd': case 'D': return KEY_RIGHTARROW;
        case ' ':           return KEY_USE;
        case 'f': case 'F': return KEY_FIRE;
        case '\r': case '\n': return KEY_ENTER;
        default:            return c;
    }
}

static int hold_key_press(unsigned int now, unsigned char k, int *pressed, unsigned char *doomKey) {
    unsigned int dur = hold_duration_ms(k);
    int free_slot = -1;

    for (int i = 0; i < HELD_SLOTS; i++) {
        if (held_keys[i].active && held_keys[i].key == k) {
            held_keys[i].release_at_ms = now + dur;
            return 0;
        }
        if (!held_keys[i].active && free_slot < 0) {
            free_slot = i;
        }
    }

    if (free_slot < 0) {
        free_slot = 0;
        *pressed = 0;
        *doomKey = held_keys[free_slot].key;
        held_keys[free_slot].key = k;
        held_keys[free_slot].release_at_ms = now + dur;
        held_keys[free_slot].active = 1;
        held_keys[free_slot].pending_press = 1;
        return 1;
    }

    held_keys[free_slot].key = k;
    held_keys[free_slot].release_at_ms = now + dur;
    held_keys[free_slot].active = 1;
    held_keys[free_slot].pending_press = 1;
    *pressed = 1;
    *doomKey = k;
    return 1;
}
static void freon_uart_drain_burst(unsigned int now) {
    for (int n = 0; n < 32; n++) {
        int ch = freon_uart_try_getc();
        if (ch < 0) break;

        unsigned char b = (unsigned char)ch;
        if (esc_state == 0 && b == 0x1b) {
            esc_state = 1;
            esc_started_at = now;
            continue;
        }
        if (esc_state == 1) {
            esc_state = (b == '[') ? 2 : 0;
            if (esc_state == 0) {
                int dummy_p = 0;
                unsigned char dummy_k = 0;
                (void)hold_key_press(now, KEY_ESCAPE, &dummy_p, &dummy_k);
            }
            continue;
        }
        if (esc_state == 2) {
            esc_state = 0;
            unsigned char k = 0;
            if (b == 'A') k = KEY_UPARROW;
            else if (b == 'B') k = KEY_DOWNARROW;
            else if (b == 'C') k = KEY_RIGHTARROW;
            else if (b == 'D') k = KEY_LEFTARROW;
            if (k) {
                int dummy_p = 0;
                unsigned char dummy_k = 0;
                (void)hold_key_press(now, k, &dummy_p, &dummy_k);
            }
            continue;
        }

        int dummy_p = 0;
        unsigned char dummy_k = 0;
        (void)hold_key_press(now, map_ascii(b), &dummy_p, &dummy_k);
    }
}


extern unsigned int DG_GetTicksMs(void);


void DG_Init(void) {
	gfx_innit();
}
int DG_GetKey(int *pressed, unsigned char *doomKey) {
    unsigned int now = DG_GetTicksMs();

    if (esc_state != 0 && (now - esc_started_at) > 60U) {
        esc_state = 0;
    }

    freon_uart_drain_burst(now);

    for (int i = 0; i < HELD_SLOTS; i++) {
        if (held_keys[i].active && held_keys[i].pending_press) {
            held_keys[i].pending_press = 0;
            *pressed = 1;
            *doomKey = held_keys[i].key;
            return 1;
        }
    }

    for (int i = 0; i < HELD_SLOTS; i++) {
        if (held_keys[i].active && (int)(now - held_keys[i].release_at_ms) >= 0) {
            held_keys[i].active = 0;
            *pressed = 0;
            *doomKey = held_keys[i].key;
            return 1;
        }
    }

    return 0;
    }
    
void DG_DrawFrame(void) {
	if (!DG_ScreenBuffer) {
        kern_print('N');
        return;
    }
	gfx_run(DG_ScreenBuffer , DOOMGENERIC_RESX , DOOMGENERIC_RESY);
	asm volatile("fence iorw, iorw" ::: "memory");
}
uint32_t DG_GetTicksMs(void) {
	return (uint32_t)(ticks * 10ULL);
}
void DG_SleepMs(uint32_t ms) {
	uint32_t start = DG_GetTicksMs();
	while((DG_GetTicksMs() - start) < ms) {
		
}	
}
void __wrap_S_StartMusic(int music_id) {
    (void)music_id;
}

void __wrap_S_ChangeMusic(int musicnum, int looping) {
    (void)musicnum;
    (void)looping;
}
static void freon_print_u32(uint32_t v) {
    char buf[10];
    int i = 0;
    if (v == 0) {
        kern_print('0');
        return;
    }
    while (v > 0 && i < 10) {
        buf[i++] = (char)('0' + (v % 10));
        v /= 10;
    }
    while (i > 0) {
        kern_print(buf[--i]);
    }
}
void doom_freon_start(void) {
	freonos_set_wad((void *)0x86000000, 4196020u);
	doomgeneric_Create(0, NULL);
	uint32_t frames = 0;
    uint32_t t0 = DG_GetTicksMs();
	for(;;) {
    if (!DG_ScreenBuffer) {
        return;
    }
		doomgeneric_Tick();
		frames++;
		if (frames == 20) {
            uint32_t dt = DG_GetTicksMs() - t0;
            kern_print('F');
            kern_print('=');
            freon_print_u32(frames);
            kern_print(' ');
            kern_print('T');
            kern_print('=');
            freon_print_u32(dt);
            kern_print('\r');
            kern_print('\n');
            frames = 0;
            t0 = DG_GetTicksMs();
        }
		
}
}
