#include <stdint.h>

#include "internal/sgx-defs.h"

// Externs for addresses defined in your assembly
extern void encl_entry(void);

/*
Notes
    NSSA needs to be >1 to support exception handling
        possible exception handling depth = NSSA - 1
*/
#define NSSA 2

__attribute__((section(".data, \"aw\""), aligned(4096), used))
uint8_t encl_ssa_tcs1[4096 * NSSA];

__attribute__((section(".data"), aligned(4096), used))
uint8_t encl_stack[4096];

__attribute__((section(".tcs, \"aw\""), aligned(4096), used)) struct sgx_tcs tcs1 = {
    .state = 0,                            /*STATE (set by CPU)*/
    .flags = 0,                            /*FLAGS (cleared by EADD)*/
    .ssa_offset = (uint64_t)encl_ssa_tcs1, /*OSSA*/
    .ssa_index = 0,                        /*CSSA (set by CPU)*/
    .nr_ssa_frames = NSSA,                 /*NSSA*/
    .entry_offset = (uint64_t)encl_entry,  /*OENTRY*/
    .exit_addr = 0,                        /*AEP (set by EENTER and ERESUME)*/
    .fs_offset = 0,                        /*OFSBASE*/
    .gs_offset = 0,                        /*OGSBASE*/
    .fs_limit = 0xFFFFFFFF,                /*FSLIMIT*/
    .gs_limit = 0xFFFFFFFF,                /*GSLIMIT*/
    .reserved = {0}                        /*Reserved*/
};
