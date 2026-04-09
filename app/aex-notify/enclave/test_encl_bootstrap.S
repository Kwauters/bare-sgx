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


.restore_ssa_0_state:
	# TODO: look at https://github.com/intel/confidential-computing.sgx/blob/5e5f6e6c7b8a410ebf730e2123377531d4a32efe/sdk/trts/linux/trts_pic.S#L660



	# Calculate SSA[0] frame adress
	# SSA frames start 1 frame after TCS so:
	# 		frame = TCS + 4096 + (CSSA-1)*4096 = TCS + CSSA*4096
	# sgx_gpr is last 184 bytes of ssa frame: 4096 - 184 = 3912
	mov 	%rbx, %rcx		# RCX = TCS
	add     $4096, %rcx		# RCX = SSA[0]
	add     $3912, %rcx		# RCX = sgx_gpr

	# Old version of code above
	# shl     $12, %rax		# RAX = CSSA * 4096
	# add		%rbx, %rax		# RAX = TCS + CSSA*4096
	# add     $3912, %rax     # RAX = &gpr
	# mov 	%rax, %rcx		# RCX = &gpr, we need RAX for other used

	# restore register state
	# Skip RAX and RCX for now they're our temp registers)
    mov     16(%rcx), %rdx        # rdx
    mov     24(%rcx), %rbx        # rbx
    mov     32(%rcx), %rsp        # rsp
    mov     40(%rcx), %rbp        # rbp
    mov     48(%rcx), %rsi        # rsi
    mov     56(%rcx), %rdi        # rdi
    mov     64(%rcx), %r8         # r8
    mov     72(%rcx), %r9         # r9
    mov     80(%rcx), %r10        # r10
    mov     88(%rcx), %r11        # r11
    mov     96(%rcx), %r12        # r12
    mov     104(%rcx), %r13       # r13
    mov     112(%rcx), %r14       # r14
    mov     120(%rcx), %r15       # r15

	# What to do about ursp and urbp???

	# Restore RFLAGS (offset 128 in sgx_gpr)
	mov     128(%rcx), %rax
	push    %rax
	popfq

	# EDECCSSA
	mov	$9, %rax
	enclu

	# Push saved RIP to stack as return address
	mov     136(%rcx), %rax       # RIP
	push    %rax

	# Restore RCX and RAX
	mov     0(%rcx), %rax         # rax
    mov     8(%rcx), %rcx         # rcx

	# resume at saved RIP
	ret

.illegal:
	ud2

	.section .data
	.balign 4096
	# Stack of TCS #1
	.space 4096
encl_stack:
	.balign 4096
	.space 4096
encl_exc_stack:
