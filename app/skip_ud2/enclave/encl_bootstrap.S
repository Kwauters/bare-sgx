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

.exception_entry:
 	/* Set up enclave stack using the buffer defined in C-wrapper */
    lea     encl_exc_stack(%rip), %r11
	/*Add the size of the stack to point to the top*/
	add     $4096, %r11
	xchg	%rsp, %r11
	push	%r11

	/* Push the return address (provided in RCX by EENTER) */
	push	%rcx

    /*save it to be sure, don't know is this is needed*/
    push	%rdx

    /* pass CSSA (in RAX) as 3rd argument (RDX) to the C handler */
    mov     %rsi, %rdi
    mov     %rdx, %rsi
    mov     %rax, %rdx

    /* call the C-level exception handler inside the enclave */
    call	encl_exception_handler

    pop %rdx
	# Prepare EEXIT target by popping the address of the instruction after
	# EENTER to RBX.
	pop	%rbx

	# Restore the caller stack.
	pop	%r11
	mov	%r11, %rsp
    jmp .return
