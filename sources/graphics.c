#include "trap.h"
#define data 0x00
#define selectr 0x08
#define dma_design 0x10
#define FW_CFG_DMA_ERROR (1U << 0)
#define FW_CFG_DMA_READ (1U << 1)
#define FW_CFG_DMA_SKIP (1U << 2)
#define FW_CFG_DMA_SELECT (1U << 3)
#define FW_CFG_DMA_WRITE (1U << 4)
#define FW_CFG_DMA_BASE (FW_CFG_BASE + dma_design)
static inline uint16_t bswap16(uint16_t v) {
	return ((v & 0x00FFU) << 8) | ((v & 0xFF00U) >> 8);
}
static inline uint32_t bswap32(uint32_t x) {
	return ((x & 0x000000FFU) << 24) | ((x & 0x0000FF00U) << 8) | ((x & 0x00FF0000U) >> 8) | ((x & 0xFF000000U) >> 24);
}
static inline uint64_t bswap64(uint64_t y) {
	return ((y & 0x00000000000000FFULL) << 56) | ((y & 0x000000000000FF00ULL) << 40) | ((y & 0x0000000000FF0000ULL) << 24) | ((y & 0x00000000FF000000ULL) << 8) | ((y & 0x000000FF00000000ULL) >> 8) | ((y & 0x0000FF0000000000ULL) >> 24) | ((y & 0x00FF000000000000ULL) >> 40) | ((y & 0xFF00000000000000ULL) >> 56);
}
struct fw_cfg_dma_address {
	uint32_t ctrl;
	uint32_t lgth;
	uint64_t addy;
} __attribute__((packed));
struct ramfb_cfg {
	uint64_t addr;
	uint32_t fourcc;
	uint32_t flags;
	uint32_t width;
	uint32_t height;
	uint32_t stride;
} __attribute__((packed));
static uint32_t fbuf[640 * 480] __attribute__((aligned(4096)));
int gfx_innit(void) {
	(*(volatile uint16_t *)(FW_CFG_BASE + selectr)) = 0x0000;
	asm volatile("fence iorw, iorw" ::: "memory");
	char sign[4];
	int i = 0;
	int x = 0;
	while(i != 4) {
		sign[i] = (*(volatile uint8_t *)(FW_CFG_BASE + data));
		i++;
	}
		if(sign[0] == 'Q' && sign[1] == 'E' && sign[2] == 'M' && sign[3] == 'U' ) {
			 while("graphics ok\r\n"[x] != '\0') {
				 kern_print("graphics ok\r\n"[x]);
				 x++;
			 }
			 (*(volatile uint16_t *)(FW_CFG_BASE + selectr)) = bswap16(0x0019);
			 asm volatile("fence iorw, iorw" ::: "memory");
			 uint32_t cnt;
			 uint8_t cntbutbetter[4];
			 int goyim = 0;
			 while(goyim != 4) {
				 cntbutbetter[goyim] = (*(volatile uint8_t *)(FW_CFG_BASE + data));
				 goyim++;
			 }
			 cnt = ((uint32_t)cntbutbetter[0] << 24) | ((uint32_t)cntbutbetter[1] << 16) | ((uint32_t)cntbutbetter[2] << 8) | ((uint32_t)cntbutbetter[3]);
			 if(cnt == 0 || cnt > 4096) {
				 kern_print('0');
				 return 1;
			 }
			 uint32_t ntri = 0;
			 uint16_t rambuf_sl = 0;
			 uint32_t rambuf_sze = 0;
			 int fnd = 0;
			 while(ntri < cnt) {
				 uint8_t raw_sze[4];
				 char nme[56];
				 int s = 0;
				 int n = 0;
				 int ambatukam = 0;
				 while(ambatukam != 4) {
					 raw_sze[ambatukam] = (*(volatile uint8_t *)(FW_CFG_BASE + data));
					 ambatukam++;
				 }
				 uint32_t ntri_sze = ((uint32_t)raw_sze[0] << 24) | ((uint32_t)raw_sze[1] << 16) | ((uint32_t)raw_sze[2] << 8) | ((uint32_t)raw_sze[3]);
				 uint8_t raw_cl[2];
				 while(s != 2) {
					 raw_cl[s] = (*(volatile uint8_t *)(FW_CFG_BASE + data));
					 s++; 
				}
				 uint16_t ntri_cl = ((uint16_t)raw_cl[0] << 8) | (uint16_t)raw_cl[1];
				 (void)(*(volatile uint8_t *)(FW_CFG_BASE + data));
				 (void)(*(volatile uint8_t *)(FW_CFG_BASE + data));
				 while(n != 56) {
					 nme[n] = (*(volatile uint8_t *)(FW_CFG_BASE + data));
					 n++;
				 }
				 if(nme[0] == 'e' && nme[1] == 't' && nme[2] == 'c' && nme[3] == '/' && nme[4] == 'r' && nme[5] == 'a' && nme[6] == 'm' && nme[7] == 'f' && nme[8] == 'b' && nme[9] == '\0') {
					 rambuf_sl = ntri_cl;
					 rambuf_sze = ntri_sze;
					 fnd = 1;
					 break;
				 }
				 ntri++;
			 }
			 if(!fnd) {
				 return 1;
			 }
			struct ramfb_cfg cfg = {
			.addr = bswap64((uint64_t)(uint64_t)fbuf),
			.fourcc = bswap32(0x34325258U),
			.flags = 0,
			.width = bswap32(640),
			.height = bswap32(480),
			.stride = bswap32(640 * 4),
			};
			volatile struct fw_cfg_dma_address dma = {
			.ctrl = bswap32(((uint32_t)rambuf_sl << 16) | FW_CFG_DMA_SELECT | FW_CFG_DMA_WRITE),
			.lgth = bswap32(sizeof(cfg)),
			.addy = bswap64((uint64_t)(uint64_t)&cfg),
			};
			asm volatile("fence iorw, iorw" ::: "memory");
			uint64_t dma_addr = (uint64_t)&dma;
			(*(volatile uint32_t *)(FW_CFG_DMA_BASE + 0)) = bswap32((uint32_t)(dma_addr >> 32));
			(*(volatile uint32_t *)(FW_CFG_DMA_BASE + 4)) = bswap32((uint32_t)dma_addr);
			while((bswap32(dma.ctrl) & ~FW_CFG_DMA_ERROR) != 0) {
				asm volatile("fence rw, rw" ::: "memory");
			}
			asm volatile("fence iorw, iorw" ::: "memory");
			if(bswap32(dma.ctrl) & FW_CFG_DMA_ERROR) {
				return 1;
			}
		 }
		 else {
			 while("graphics not ok\r\n"[x] != '\0') {
				 kern_print("graphics not ok\r\n"[x]);
				 x++;
			 } 
			 return 1;
		 }
		 return 0;
	 }
int gfx_run(const uint32_t *src, int w, int h) {
	if(!src || w <= 0 || h <= 0) {
		kern_print('0');
		return 1;
	}
		int x_map[640];
		for (int x = 0; x < 640; x++) {
			x_map[x] = (x * w) / 640;
		}
		for (int y = 0; y < 480; y++) {
			const uint32_t *src_row = src + ((y * h) / 480) * w;
			uint32_t *dst_row = fbuf + y * 640;
			for (int x = 0; x < 640; x++) {
				dst_row[x] = src_row[x_map[x]];
			}
		}
	asm volatile("fence rw, rw" ::: "memory");
	return 0;
} 
