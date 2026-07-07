/*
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
	.extern encl_exc_stack
encl_entry:

.determine_entry_type:
	/*
		Check if this is exception dispatching request
    	Return on the eenter if cssa greater than one,
        which should not occur since we defined nssa=2
	*/
    cmp $1, %rax
    je .exception_entry
    ja .return


.regular_entry:
	# Set up enclave stack
    lea     encl_stack(%rip), %r11
	xchg	%rsp, %r11
	push	%r11
	push 	%rbp

	# Push the return address (provided in RCX by EENTER)
	push	%rcx

    # restore calling convention
	# and pass TCS (in RBX) as 3th argument (RDX)
    mov     %rsi, %rdi
    mov     %rdx, %rsi
	mov		%rbx, %rdx


	# NOTE: as the selftest enclave is *not* intended for production,
	# simplify the code by not initializing ABI registers on entry or
	# cleansing caller-save registers on exit.
	call	encl_body

	# Prepare EEXIT target by popping the return address
	# (the instruction after EENTER) to RBX.
	pop		%rbx

	# Restore the caller stack.
	pop		%rbp
	pop		%r11
	mov		%r11, %rsp

.return:
	# EEXIT
	mov	$4, %rax
	enclu

.exception_entry:
	# Set up enclave stack
	lea     encl_exc_stack(%rip), %r11
	xchg	%rsp, %r11
	push	%r11

    push    %rax          # Save CSSA
    push    %rbx          # Save TCS

	# pass CSSA (in RAX) as 3rd argument (RDX) to the C handler
	# and TCS (in RBX) as 4th argument (RCX)
    mov     %rsi, %rdi
    mov     %rdx, %rsi
	mov		%rax, %rdx
	mov		%rbx, %rcx

	# call the C-level exception handler inside the enclave
	call	encl_exception_handler

    pop     %rbx          # TCS
    pop     %rax          # CSSA
	pop     %r11 		  # caller_rsp

.restore_ssa_0_state:
	/*
	* Calculate SSA[0] frame adress
	* frame = TCS + 4096 + (CSSA-1)*4096 = TCS + CSSA*4096
	* sgx_gpr is last 184 bytes of ssa frame: 4096 - 184 = 3912
	*/
	mov 	%rbx, %rcx		# RCX = TCS
	add     $4096, %rcx		# RCX = SSA[0]
	add     $3912, %rcx		# RCX = sgx_gpr

	/* restore other registers */
    mov     8*5(%rcx), %rbp
    mov     8*6(%rcx), %rsi
    mov     8*7(%rcx), %rdi
    mov     8*8(%rcx), %r8
    mov     8*9(%rcx), %r9
    mov     8*10(%rcx), %r10
    mov     8*11(%rcx), %r11
    mov     8*12(%rcx), %r12
    mov     8*13(%rcx), %r13
    mov     8*14(%rcx), %r14
    mov     8*15(%rcx), %r15
    //NOTE: we do this on SSA[1] stack _before_ restoring SSA[0] stack to avoid
    //clobbering the red zone or smashex vulnerabilities(!)
    // following instructions cannot modify flags
    push    8*16(%rcx) 			/*rflags*/
    popf
    mov     8*4(%rcx), %rsp

    .global atomic_start
atomic_start:
    movq	$9, %rax
    enclu 						# EDECCSSA

	lea	encl_stack(%rip), %rdx 	# stack base addres

	movq aex_rip(%rip), %rbx	# interrputed instruction
	movl    $12, %ecx
	shrx    %rcx, %rbx, %rbx
	shlx    %rcx, %rbx, %rbx	# Align rbx to a 4KB page boundary

	# Prefetch all cache lines in stack page and code page
	mov $4096, %ecx
.prefetch_loop:
	lea -0x40(%ecx), %ecx 		# ecx -= 64
	mov (%rdx, %rcx), %rax		# stack page tickle
	mov (%rbx, %rcx), %rax		# code page tickle
	jrcxz   .restore_last_regs  # if ecx == 0, exit loop
    jmp     .prefetch_loop 		# loop back (loops 64 times)

.restore_last_regs:
    # Restore RAX and jump to RIP
    movq   	aex_rax(%rip), %rax
    movq   	aex_rcx(%rip), %rcx
	movq   	aex_rdx(%rip), %rdx
	movq   	aex_rbx(%rip), %rbx
	jmp		*aex_rip(%rip)

    .global atomic_end
atomic_end:
.illegal:
	ud2

	/*
	 * Manual wrappers to ensure these are PIC-relative to enclave base
	 */
	.global get_atomic_start
get_atomic_start:
	lea atomic_start(%rip), %rax
	ret

	.global get_atomic_end
get_atomic_end:
	lea atomic_end(%rip), %rax
	ret

.data
# Global vars to hold register values during resumption flow.
	.balign 8
    .global aex_rip
aex_rip:
    .quad 0
    .global aex_rax
aex_rax:
    .quad 0
    .global aex_rcx
aex_rcx:
    .quad 0
    .global aex_rdx
aex_rdx:
    .quad 0
    .global aex_rbx
aex_rbx:
    .quad 0


# Stack of TCS #1
	.balign 4096
	.space 4096
encl_stack:
	.balign 4096
	.space 4096
encl_exc_stack:
