#include "trap.h"
uint8_t heap[64 * 1024 * 1024];
typedef struct stdlib {
	uint64_t size;
	int q_free;
	struct stdlib *nxt;
} sdlb;
sdlb *head;
void kern_heapinit(void) {
	head = (sdlb *)heap;
	head->size = sizeof(heap) - sizeof(sdlb);
	head->q_free = 1;
	head->nxt = 0;
}
void * kern_alloc(uint64_t req_bytes) {
	sdlb *gray = head;
	while(gray != 0) {
		if(gray->q_free != 0 && gray->size >= req_bytes) {
			if(gray->size >= req_bytes + sizeof(sdlb) + 16) {
				sdlb *rm = (sdlb *)((uint8_t *)(gray + 1) + req_bytes);
				rm->size = gray->size - req_bytes - sizeof(sdlb);
				rm->q_free = 1;
				rm->nxt = gray->nxt;
				gray->size = req_bytes;
				gray->q_free = 0;
				gray->nxt = rm;
				return (void *)(gray + 1);
			}
			else {
			gray->q_free = 0;
			sdlb *inc = gray + 1;
			return inc;
		}
		}
		else {
			gray = gray->nxt;
		}
	}
	return (void *)0; 
}
int kern_free(void *inc) {
	if(inc == 0) {
		return 0;
	}
	else {
		sdlb *dec = (sdlb *)inc - 1;
		dec->q_free = 1;
		sdlb *hd = head;
		while(hd != 0) {
			if(hd->nxt != 0 && hd->q_free == 1 && hd->nxt->q_free == 1) {
				hd->size = hd->nxt->size + sizeof(sdlb) + hd->size;
				hd->nxt = hd->nxt->nxt;
			}
			else {
				hd = hd->nxt;
			}
		}	
		return 0;
	}
}
