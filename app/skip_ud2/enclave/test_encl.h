#ifndef ENCL_H_INC
#define ENCL_H_INC

#include <stddef.h>
#include <stdint.h>
#include "internal/sgx-defs.h"

/* NSSA used for SSA frame allocation
    NSSA needs to be >1 to support exception handling
        possible exception handling depth = NSSA - 1
*/
#define NSSA 2

/* externs assembly entry procedure in encl_bootstrap.S*/
extern void encl_entry(void);

/* externs for objects defined in encl_tcs.c */
extern uint8_t encl_ssa_tcs1[4096 * NSSA];
extern uint8_t encl_stack[4096];
extern uint8_t encl_exc_stack[4096];

extern struct sgx_tcs tcs1;

/* enclave API */
void encl_body(void *rdi, void *rsi);
void encl_exception_handler(void *rdi, void *rsi, void *rdx);

#endif
