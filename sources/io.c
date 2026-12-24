extern char kern_print(unsigned char o) {
	volatile unsigned char *l = (volatile unsigned char *)0x10000000;
	while((l[5] & 0x20) == 0) {
	}
	*l = o;
	return o;
}
int kern_strmtch(const char *z , const char *asdf) {
	int count = 0;
	while(z[count] != '\0' && z[count] == asdf[count]) {
		count++;
	}
	if(z[count] == '\0' && asdf[count] == '\0') {
		return 0;
	}
	else {
		return (unsigned char)z[count] - (unsigned char)asdf[count];
	}
}
