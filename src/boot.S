.text
	.global _start
_start:
	li sp, 0x80004000
	la t0, main
	jalr t0
hlt:
	wfi
	j hlt
