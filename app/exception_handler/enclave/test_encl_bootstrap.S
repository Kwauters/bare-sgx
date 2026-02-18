/* SPDX-License-Identifier: GPL-2.0 */
/*
 * Copyright(c) 2016-20 Intel Corporation.
 */

 /*
 	// Recplaced by C-struct in encl_tcs.c
	.section ".tcs", "aw"
	.balign	4096

	.fill	1, 8, 0			# STATE (set by CPU)
	.fill	1, 8, 0			# FLAGS
	.quad	encl_ssa_tcs1		# OSSA
	.fill	1, 4, 0			# CSSA (set by CPU)
	.fill	1, 4, 1			# NSSA
	.quad	encl_entry		# OENTRY
	.fill	1, 8, 0			# AEP (set by EENTER and ERESUME)
	.fill	1, 8, 0			# OFSBASE
	.fill	1, 8, 0			# OGSBASE
	.fill	1, 4, 0xFFFFFFFF 	# FSLIMIT
	.fill	1, 4, 0xFFFFFFFF	# GSLIMIT
	.fill	4024, 1, 0		# Reserved
*/

/*
based upon openenclave
https://github.com/openenclave/openenclave/blob/master/enclave/core/sgx/enter.S

Registers from EENTER:
    RAX - index of current SSA (CSSA)
    RBX - address of TCS (TCS)
    RCX - address of instruction following EENTER (RETADDR)
Registers from host caller of EENTER:
    RDI - ARG1
    RSI - ARG2
    RDX - HOST ECALL CONTEXT
*/
	.text
	.global encl_entry
	.extern encl_stack
    .extern encl_ssa_tcs1
encl_entry:

.determine_entry_type:
	/*
		Check if this is exception dispatching request
    	Return on the eenter if cssa greater than one, which
    	should not occur because OE assumes the enclave with nssa=2
	*/
    cmp $1, %rax
    je .exception_entry
    ja .illegal


.regular_entry:
 	/* Set up enclave stack using the buffer defined in C-wrapper */
    lea     encl_stack(%rip), %r11
	/*Add the size of the stack to point to the top*/
	add     $4096, %r11
	xchg	%rsp, %r11
	push	%r11

	/* Push the return address (provided in RCX by EENTER) */
	push	%rcx

    /* restore calling convention*/
    mov     %rsi, %rdi
    mov     %rdx, %rsi

	# NOTE: as the selftest enclave is *not* intended for production,
	# simplify the code by not initializing ABI registers on entry or
	# cleansing caller-save registers on exit.
	call	encl_body

	# Prepare EEXIT target by popping the address of the instruction after
	# EENTER to RBX.
	pop	%rbx

	# Restore the caller stack.
	pop	%r11
	mov	%r11, %rsp

.return:
	# EEXIT
	mov	$4, %rax
	enclu


.exception_entry:
	lea     encl_stack(%rip), %r11
	add     $4096, %r11
	xchg	%rsp, %r11
	push	%r11
	push	%rcx
    mov     %rsi, %rdi
    mov     %rdx, %rsi
	call	encl_exception_handler
	pop	%rbx
	pop	%r11
	mov	%r11, %rsp
	jmp .return
		/*jmp encl_exception_handler
	jmp .return
	*/

.illegal:
	ud2

/*
// Recplaced by C-equivalent in encl_tcs.c
	.section ".data", "aw"
	.global encl_ssa_tcs1
	.balign 4096
encl_ssa_tcs1:
	.space 4096

	.balign 4096
	# Stack of TCS #1
	.space 4096
encl_stack:
*/
