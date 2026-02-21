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
    .extern encl_ssa_tcs1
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


regular_entry:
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

/*
    This is just the bare minimum needed to skip the ud2,
    not a full exception handler
    to be expanded later
*/
.exception_entry:
    /* Compute address of previous SSA frame: (CSSA - 1) * 4096 + &encl_ssa_tcs1 */
    mov     %rax, %r12
    sub     $1, %r12
    shl     $12, %r12
    lea     encl_ssa_tcs1(%rip), %r13
    add     %r12, %r13

    /* Load RIP from previous SSA frame (offset 4048) into %r14 */
    movq    4048(%r13), %r14

    /* Increment RIP to skip the faulting instruction (UD2 is 2 bytes) */
    add     $2, %r14

    /* Write updated RIP back into previous SSA frame */
    movq    %r14, 4048(%r13)

    /* Ensure RBX holds the return address for EEXIT */
    mov     %rcx, %rbx
    jmp .return
