#include "trap.h"
int i = 0;
int flg = 0;
int idx = 0;
int argh[512];
int linelen[512];
char char_array[512];
int len_cmd = 0;
char greeting[128] = "Welcome to the FreonOS Proto-Kernel Version 8, type something below:\r\n";
void main(char k) {
	int rdx = 0;
	int temp;
	while(flg == 0) {
		kern_heapinit();
		while(greeting[rdx] != '\0') {
			kern_print(greeting[rdx]);
			rdx++;
		}
		flg++;
	}
	volatile unsigned char *urt = (volatile unsigned char *)0x10000000;
	while((urt[5] & 0x20) == 0) {
	}
	if(k == 0x0d) {
		while((urt[5] & 0x20) == 0) {
	}
		urt[0] = 0x0d;
			while((urt[5] & 0x20) == 0) {
	}
		urt[0] = 0x0a;
		char_array[len_cmd] = '\0';
		if(kern_strmtch(char_array , "allocation") == 0) {
			char *a = kern_alloc(12);
			char *b = kern_alloc(12);
			if(a == 0 || b == 0) {
				rdx = 0;
				while("malloc failed\r\n"[rdx] != '\0') {
					kern_print("malloc failed\r\n"[rdx]);
					rdx++;
				}
			}
			else {
				a[0] = 'm';
				a[1] = 'a';
				a[2] = 'l';
				a[3] = 'l';
				a[4] = 'o';
				a[5] = 'c';
				a[6] = '1';
				a[7] = '!';
				a[8] = '\r';
				a[9] = '\n';
				a[10] = '\0';
				b[0] = 'm';
				b[1] = 'a';
				b[2] = 'l';
				b[3] = 'l';
				b[4] = 'o';
				b[5] = 'c';
				b[6] = '2';
				b[7] = '!';
				b[8] = '\r';
				b[9] = '\n';
				b[10] = '\0';
				rdx = 0;
				while(a[rdx] != '\0') {
					kern_print(a[rdx]);
					rdx++;
				}
				rdx = 0;
				while(b[rdx] != '\0') {
					kern_print(b[rdx]);
					rdx++;
				} 
				kern_free(a);
				kern_free(b);
				}
			}
		else if(kern_strmtch(char_array , "clr") == 0) {
			rdx = 0;
			while("\x1b[2J\x1b[H"[rdx] != '\0') {
				kern_print("\x1b[2J\x1b[H"[rdx]);
				rdx++;
			}
		}
		else if(kern_strmtch(char_array , "ticks") == 0) {
			rdx = 0;
			char *divot = kern_alloc(21);
			uint64_t trans = ticks;
			if(trans == 0) {
				while("0\r\n"[rdx] != '\0') {
					kern_print("0\r\n"[rdx]);
					rdx++;
				}
				kern_free(divot);
			}
			else {
				int plkj = 0;
				while(trans > 0) {
					divot[plkj++] = (char)('0' + (trans % 10));
					trans /= 10;
				}
				while(plkj-- != 0) {
					kern_print(divot[plkj]);
				}
				rdx = 0;
				while("\r\n"[rdx] != '\0') {
					kern_print("\r\n"[rdx]);
					rdx++;
				}
				kern_free(divot);
			}
		}
		else if(kern_strmtch(char_array , "graphics") == 0) {
			gfx_innit();
		}
		else if(kern_strmtch(char_array , "doom") == 0) {
			doom_freon_start();
		}
		rdx = 0;
		len_cmd = 0;
		char_array[0] = '\0';
		idx = 0;
		i++;
	}
	else if(k == 0x08 || k == 0x7f) {
		if(argh[i] > 0) {
			while((urt[5] & 0x20) == 0) {
		}
			urt[0] = 0x08;
			while((urt[5] & 0x20) == 0) {
		}
			urt[0] = 0x20;
			while((urt[5] & 0x20) == 0) {
		}
			urt[0] = 0x08;
			argh[i]--;
			if(len_cmd > 0) {
			len_cmd--;
		}
		}
		else {
		}
}
	else {
		if(len_cmd < 511) {
			char_array[len_cmd] = k;
			len_cmd++;
		}
		urt[0] = k;
		argh[i]++;
}
}
