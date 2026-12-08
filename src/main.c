char putchar(unsigned char k) {
	volatile unsigned char *i = (volatile unsigned char *)0x10000000;
	*i = k;
	return k;
}
int main() {
	char bh[10] = "hello\n";
	unsigned int c = 0;
	while(bh[c] != '\0') {
		putchar(bh[c]);
		c++; // haha c++ refrence lol
		}
	return 0;
}
