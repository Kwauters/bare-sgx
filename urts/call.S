/* SPDX-License-Identifier: GPL-2.0 */
/**
* Copyright(c) 2016-20 Intel Corporation.
*/

/*
    see https://github.com/jovanbulck/sgx-step/blob/master/libsgxstep/aep_trampoline.S
    https://github.com/jovanbulck/sgx-step/blob/master/sdk/intel-sdk/0001-reconfigure-AEP-TCS-ebase.patch

    https://github.com/intel/confidential-computing.sgx/blob/main/psw/urts/linux/enter_enclave.S
*/

    .text
    .global baresgx_enter_enclave
baresgx_enter_enclave:
    mov $2, %rax                            # ENCLU_EENTER = 2
    mov %rdi, %rbx                          # `void* tcs` argument placed in %rbx for EENTER functionality, 2nd agument in $rsi passed to encl implicitly
    mov baresgx_aep_pointer(%rip), %rcx     # async exit pointer placed in rcx for EENTER functionality
    enclu
    mov %rsi, %rax                          # return value = 2nd argument in rsi, the struct passed in.
    ret

    .global baresgx_default_aep
baresgx_default_aep:
    /*store rbx and rcx, then restore them after the exception handler*/
    push %rbx # RBX holding TCS
    push %rcx # RCX holding aep
    call c_aep_handler
    pop %rcx
    pop %rbx
    .global baresgx_aep_resume_assembly
baresgx_aep_resume_assembly:
    mov $3, %rax # ENCLU_ERESUME = 3
    enclu
    ud2 # should never be reached.
