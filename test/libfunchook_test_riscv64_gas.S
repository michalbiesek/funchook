#ifdef __APPLE__
#define call_get_val_in_dll _call_get_val_in_dll
#define get_val_in_dll _get_val_in_dll
#define jump_get_val_in_dll _jump_get_val_in_dll
#endif
	.text
	.align 2
	.p2align 3,,7

	.globl	call_get_val_in_dll
#ifdef __linux__
	.type	call_get_val_in_dll, @function
#endif
call_get_val_in_dll:
	addi sp, sp, -16
	sd ra, 8(sp)
	call get_val_in_dll
	ld ra, 8(sp)
	addi sp, sp, 16
	ret

	.globl	jump_get_val_in_dll
#ifdef __linux__
	.type	jump_get_val_in_dll, @function
#endif
jump_get_val_in_dll:
	j get_val_in_dll
	ret

	.globl	riscv64_test_addi
#ifdef __linux__
	.type	riscv64_test_addi, @function
#endif
riscv64_test_addi:
	addi x0, x0, 1
	ret

	.globl	riscv64_test_add
#ifdef __linux__
	.type	riscv64_test_add, @function
#endif
riscv64_test_add:
	add x0, x0, x1
	ret

	.globl	riscv64_test_beq
#ifdef __linux__
	.type	riscv64_test_beq, @function
#endif
riscv64_test_beq:
	addi x0, x0, 1
	beq x0, zero, 1f
	addi x0, x0, -2
1:
	ret

	.globl	riscv64_test_bne
#ifdef __linux__
	.type	riscv64_test_bne, @function
#endif
riscv64_test_bne:
	addi x0, x0, 1
	bne x0, zero, 1f
	addi x0, x0, -2
1:
	ret

	.globl	riscv64_test_blt
#ifdef __linux__
	.type	riscv64_test_blt, @function
#endif
riscv64_test_blt:
	addi x0, x0, 1
	blt x0, zero, 1f
	addi x0, x0, -2
1:
	ret

	.globl	riscv64_test_bge
#ifdef __linux__
	.type	riscv64_test_bge, @function
#endif
riscv64_test_bge:
	addi x0, x0, 1
	bge x0, zero, 1f
	addi x0, x0, -2
1:
	ret

	.globl	riscv64_test_bltu
#ifdef __linux__
	.type	riscv64_test_bltu, @function
#endif
riscv64_test_bltu:
	addi x0, x0, 1
	bltu x0, zero, 1f
	addi x0, x0, -2
1:
	ret

	.globl	riscv64_test_bgeu
#ifdef __linux__
	.type	riscv64_test_bgeu, @function
#endif
riscv64_test_bgeu:
	addi x0, x0, 1
	bgeu x0, zero, 1f
	addi x0, x0, -2
1:
	ret

	.globl	riscv64_test_jal
#ifdef __linux__
	.type	riscv64_test_jal, @function
#endif
riscv64_test_jal:
	jal ra, 1f
	addi x0, x0, 100
1:
	ret

	.globl	riscv64_test_jalr
#ifdef __linux__
	.type	riscv64_test_jalr, @function
#endif
riscv64_test_jalr:
	auipc t0, 0
	addi t0, t0, 12
	jalr zero, 0(t0)
	addi x0, x0, 200
	ret

	.globl	riscv64_test_ld
#ifdef __linux__
	.type	riscv64_test_ld, @function
#endif
riscv64_test_ld:
	la t0, test_data
	ld t0, 0(t0)
	add x0, x0, t0
	ret

	.globl	riscv64_test_sd
#ifdef __linux__
	.type	riscv64_test_sd, @function
#endif
riscv64_test_sd:
	la t0, test_data
	sd x0, 0(t0)
	ret

	.globl	riscv64_test_lui
#ifdef __linux__
	.type	riscv64_test_lui, @function
#endif
riscv64_test_lui:
	lui x0, 0x10000
	addi x0, x0, 1
	ret

	.globl	riscv64_test_auipc
#ifdef __linux__
	.type	riscv64_test_auipc, @function
#endif
riscv64_test_auipc:
	auipc x0, 0
	addi x0, x0, 1
	ret

	.data
	.align 3
test_data:
	.dword 0x1234567890ABCDEF, 0xFEDCBA0987654321
