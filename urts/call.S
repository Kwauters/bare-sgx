/* SPDX-License-Identifier: GPL-2.0 */
/**
* Copyright(c) 2016-20 Intel Corporation.
*/

    .text
    .global baresgx_enter_enclave
baresgx_enter_enclave:
    mov $2, %rax # ENCLU_EENTER = 2
    mov %rdi, %rbx
    mov baresgx_aep_pointer(%rip), %rcx
    enclu
    mov %rsi, %rax
    ret

    .global baresgx_default_aep
baresgx_default_aep:
    call c_aep_handler


    .global baresgx_aep_resume_assembly
baresgx_aep_resume_assembly:
    mov $3, %rax # ENCLU_ERESUME = 3
    enclu
