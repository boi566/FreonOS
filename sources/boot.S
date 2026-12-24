.text
	.global _start
	.global trap
_start:
	la sp, _stack_top
	la t3, trap
	csrw mtvec, t3
	li t2, 0x0200bff8
	li t6, 100000
	ld t4, 0(t2)
	li t5, 0x02004000
	add t4, t4, t6
	sd t4, 0(t5)
	li t0, (1 << 7)
	csrs mie, t0
	csrsi mstatus, 8
	la t0, main
	li t1, 0x10000000
	wait_key:
	lbu t2, 5(t1)
	andi t2, t2, 1
	beqz t2, wait_key
	lbu a0, 0(t1)
	jalr t0
hlt:
	j wait_key
.balign 4
trap:
	addi sp, sp, -160
	sd ra, 0(sp)
	sd t0, 8(sp)
	sd t1, 16(sp)
	sd t2, 24(sp)
	sd t3, 32(sp)
	sd t4, 40(sp)
	sd t5, 48(sp)
	sd t6, 56(sp)
	sd a0, 64(sp)
	sd a1, 72(sp)
	sd a2, 80(sp)
	sd a3, 88(sp)
	sd a4, 96(sp)
	sd a5, 104(sp)
	sd a6, 112(sp)
	sd a7, 120(sp)
	csrr t0, mcause
	csrr t1, mepc
	sd t0, 128(sp)
	sd t1, 136(sp)
	mv a0, sp
	jal handle_trap
	ld t0, 136(sp)
	csrw mepc, t0
	ld ra, 0(sp)
	ld t0, 8(sp)
	ld t1, 16(sp)
	ld t2, 24(sp)
	ld t3, 32(sp)
	ld t4, 40(sp)
	ld t5, 48(sp)
	ld t6, 56(sp)
	ld a0, 64(sp)
	ld a1, 72(sp)
	ld a2, 80(sp)
	ld a3, 88(sp)
	ld a4, 96(sp)
	ld a5, 104(sp)
	ld a6, 112(sp)
	ld a7, 120(sp)
	addi sp, sp, 160
	mret
