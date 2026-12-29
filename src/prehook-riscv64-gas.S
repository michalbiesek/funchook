#if defined __APPLE__
#define funchook_hook_caller_asm _funchook_hook_caller_asm
#define funchook_hook_caller _funchook_hook_caller
#endif

	.arch riscv64
	.text
	.align 2
	.globl	funchook_hook_caller_asm
#if defined __linux__
	.type	funchook_hook_caller_asm, @function
#endif
funchook_hook_caller_asm:
	.cfi_startproc
	addi sp, sp, -0x78
	sd t0, 0x00(sp)
	sd t1, 0x08(sp)
	sd t2, 0x10(sp)
	sd t3, 0x18(sp)
	sd t4, 0x20(sp)
	sd t5, 0x28(sp)
	sd t6, 0x30(sp)
	sd a0, 0x38(sp)
	sd a1, 0x40(sp)
	sd a2, 0x48(sp)
	sd a3, 0x50(sp)
	sd a4, 0x58(sp)
	sd a5, 0x60(sp)
	sd a6, 0x68(sp)
	sd a7, 0x70(sp)

	// a0 = transit address (set by transit template via t0)
	// a1 = frame pointer (s0)
	mv a0, t0
	mv a1, s0
	call funchook_hook_caller

	ld t0, 0x00(sp)
	ld t1, 0x08(sp)
	ld t2, 0x10(sp)
	ld t3, 0x18(sp)
	ld t4, 0x20(sp)
	ld t5, 0x28(sp)
	ld t6, 0x30(sp)
	ld a0, 0x38(sp)
	ld a1, 0x40(sp)
	ld a2, 0x48(sp)
	ld a3, 0x50(sp)
	ld a4, 0x58(sp)
	ld a5, 0x60(sp)
	ld a6, 0x68(sp)
	ld a7, 0x70(sp)
	addi sp, sp, 0x78

	// jump to the address returned by funchook_hook_caller (in a0)
	jalr x0, 0(a0)
	.cfi_endproc
